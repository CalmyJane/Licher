"""Build locally with pinned sources. Does not open any MIDI ports."""

import argparse
import hashlib
import os
import shutil
import subprocess
import sys
import urllib.request
import zipfile

from owl import FIRMWARE, MOTION, PATCH, ROOT, firmware_file, validate_patch

LOCAL = ROOT / ".local"
BUNDLED_SDK = ROOT / "vendor/OwlProgram"
OPENWARE = "62a0187797d81f01b5895e69814b7368f99cf69b"  # v22.5.0
OWLPROGRAM = "a4cd0e858a1b5eb9d8b2338984caaab84f1ae60a"
TOOLS = [
    ("arm-none-eabi-gcc", "12.2.1-1.2",
     "5662a2d95bd5b28d24797709864fa8e1379a3bd103112f3c96a6c16db1e2e44a"),
    ("windows-build-tools", "4.4.1-3",
     "113d4dfdbbc56dc9b865c9f75d38cd0da82f0d7094187e6f7a803fe6eef1d218"),
]


def windows_tools():
    bins = []
    for package, version, checksum in TOOLS:
        folder = LOCAL / f"xpack-{package}-{version}"
        archive = LOCAL / f"{folder.name}-win32-x64.zip"
        if not (folder / ".verified").exists():
            if not archive.exists():
                url = (f"https://github.com/xpack-dev-tools/{package}-xpack/"
                       f"releases/download/v{version}/{archive.name}")
                print("Downloading", archive.name, flush=True)
                partial = archive.with_suffix(".part")
                urllib.request.urlretrieve(url, partial)
                partial.replace(archive)
            with archive.open("rb") as f:
                if hashlib.file_digest(f, "sha256").hexdigest() != checksum:
                    sys.exit(f"Checksum failed. Remove {archive} and retry.")
            with zipfile.ZipFile(archive) as z:
                z.extractall(LOCAL)
            (folder / ".verified").write_text(checksum)
        bins.append(str(folder / "bin"))
    os.environ["PATH"] = os.pathsep.join([*bins, os.environ["PATH"]])


def checkout(name, revision, submodule):
    path = LOCAL / name
    git = ["git", "-c", "core.autocrlf=false", "-C", str(path)]
    if not (path / ".git").exists():
        path.mkdir(exist_ok=True)
        subprocess.run([*git, "init", "-q"], check=True)
        subprocess.run([*git, "remote", "add", "origin",
                        f"https://github.com/RebelTechnology/{name}.git"], check=True)
    if subprocess.run([*git, "rev-parse", "--verify", "--quiet", "HEAD"],
                      stdout=subprocess.DEVNULL).returncode:
        subprocess.run([*git, "fetch", "--depth=1", "origin", revision], check=True)
        subprocess.run([*git, "checkout", "--detach", revision], check=True)
    if subprocess.check_output([*git, "rev-parse", "HEAD"], text=True).strip() != revision:
        sys.exit(f"Unexpected revision in {path}. Move that checkout aside and retry.")

    # OpenWare's .gitmodules uses an old SSH URL. Public HTTPS needs no keys.
    if name == "OpenWare":
        git += ["-c", "submodule.Libraries.url=https://github.com/RebelTechnology/OpenWareLibraries.git"]
    expected = subprocess.check_output([*git, "rev-parse", f"HEAD:{submodule}"], text=True)
    dep = path / submodule
    if not (dep / ".git").exists():
        subprocess.run([*git, "submodule", "update", "--init", "--depth=1",
                        "--", submodule], check=True)
    if subprocess.check_output(["git", "-C", str(dep), "rev-parse", "HEAD"], text=True) != expected:
        sys.exit(f"Unexpected revision in {dep}. Check the submodule before rebuilding.")
    return path


def make(path, *args):
    subprocess.run(["make", "-j8", *args], cwd=path, check=True)


def sdk_patch(sdk):
    # This SDK writes PatchProgram.d but arm.mk still includes dependency
    # files via the old SOLO_OBJS name. Track edits to all patch headers.
    # Keep the RAM image small. Set the SDK's default CPPFLAGS through
    # the environment so its architecture flags and include paths append.
    subprocess.run(["make", "-j8", "PATCHNAME=Licher", "PATCHSOURCE=../../patch",
                    "LIBS=owl-dsp", "OWLMATH=no", "SOLO_OBJS=$(PATCH_OBJS)",
                    "LIBDIR=Libraries/lib/owl2-small", "owl2"], cwd=sdk, check=True,
                   env={**os.environ, "CPPFLAGS": "-Os -ffast-math -DNDEBUG"})
    return (sdk / "Build/owl2/patch.bin").read_bytes()


def compact_patch(sdk, motion=False):
    """48 kHz OpenWare V13 patch, independent of the system firmware."""
    src = sdk / "Source"
    name = MOTION.stem if motion else PATCH.stem
    source = "Motion.cpp" if motion else "Bank.cpp"
    folder = ROOT / ("build/motion" if motion else "build/compact")
    folder.mkdir(parents=True, exist_ok=True)
    (folder / "progname.s").write_text(f'.string "{name}"\n')
    subprocess.run([
        "arm-none-eabi-g++", "-std=c++17", "-Oz", "-ffast-math", "-fno-exceptions",
        "-fno-rtti", "-fno-unwind-tables", "-fno-asynchronous-unwind-tables",
        "-fdata-sections", "-ffunction-sections", "-mcpu=cortex-m4", "-mthumb",
        "-mfloat-abi=hard", "-mfpu=fpv4-sp-d16", "-nostartfiles", "--specs=nano.specs",
        "--specs=nosys.specs", "-Wl,--gc-sections", f"-I{src}", f"-I{ROOT / 'patch'}",
        str(ROOT / "compact" / source), str(src / "startup.s"), f"-T{src / 'owl2.ld'}",
        "-o", "bank.elf"
    ], cwd=folder, check=True)
    subprocess.run(["arm-none-eabi-objcopy", "-O", "binary", "bank.elf", f"{name}.bin"],
                   cwd=folder, check=True)
    return (folder / f"{name}.bin").read_bytes()


def patch(compact=False, motion=False):
    # Licher.zip ships the exact SDK sources used by the compact binary.
    # The full SDK build still needs the complete upstream checkout.
    sdk = (BUNDLED_SDK if compact and BUNDLED_SDK.is_dir()
           else checkout("OwlProgram", OWLPROGRAM, "Libraries/owl-dsp"))
    target = MOTION if motion else PATCH
    data = compact_patch(sdk, motion) if compact else sdk_patch(sdk)
    validate_patch(data, target.stem.encode())
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(data)
    print(f"{target.relative_to(ROOT)} ({len(data)} bytes, RAM patch)", flush=True)


def firmware():
    project = checkout("OpenWare", OPENWARE, "Libraries") / "Lich"
    (project / "Build").mkdir(exist_ok=True)
    # Binutils 2.39+ marks the entire flash segment RWX unless the two
    # constructor tables in flash are explicitly read-only in the ELF.
    script = (project.parent / "Hardware/owl2.ld").read_text()
    for section in (".init_array", ".fini_array"):
        script = script.replace(f"{section} :", f"{section} (READONLY) :")
    linker = project / "Build/licher.ld"
    if not linker.exists() or linker.read_text() != script:
        linker.write_text(script)
    make(project, "-f", "Makefile", "-f", "../../../firmware/licher.mk",
         "LDSCRIPT=Build/licher.ld", f"GIT_REVISION={OPENWARE[:7]}", "all")
    data = (project / "Build/Lich.bin").read_bytes()
    package = firmware_file(data)
    FIRMWARE.parent.mkdir(parents=True, exist_ok=True)
    FIRMWARE.write_bytes(package)
    print(f"{FIRMWARE.relative_to(ROOT)} ({len(data)} bytes before SysEx, OWL2 only)")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("target", choices=["all", "patch", "compact", "motion", "firmware"], nargs="?", default="patch")
    args = parser.parse_args()
    LOCAL.mkdir(exist_ok=True)
    if sys.platform == "win32":
        windows_tools()
    tools = ["arm-none-eabi-g++", "arm-none-eabi-objcopy"]
    compact = args.target in ("compact", "motion")
    if not compact or not BUNDLED_SDK.is_dir():
        tools.append("git")
    if not compact:
        tools.append("make")
    for tool in tools:
        if not shutil.which(tool):
            sys.exit(f"Missing build tool: {tool}")
    if compact or args.target in ("all", "patch"):
        patch(compact=compact, motion=args.target == "motion")
    if args.target in ("all", "firmware"):
        firmware()
