# Licher

Custom firmware and a first audio test for the [Befaco Lich](https://www.befaco.org/lich/).
The current build targets the original **Lich / OWL2 / STM32F427**. Hardware testing is pending.

| What to change | Where to start | What runs on the module |
| --- | --- | --- |
| Sound, MIDI, knobs, CV or gates | [LicherPatch.hpp](patch/LicherPatch.hpp) | A temporary C++ patch. Knob A and its summed CV control stereo level. |
| USB host behavior or system controls | [firmware](firmware/) | OpenWare v22.5.0 with a Licher version label. All other behavior is stock. |

## First connection

1. Power the module normally from the Eurorack case. Turn monitoring down.
2. Connect the square **USB-B** port to the computer with a data cable. Leave the Lich in normal operating mode. Close any DAW or browser using the same MIDI ports.
3. Run the status check below. It asks for the firmware version, program status and active patch. It sends no program changes or flash commands.

```powershell
.\.venv\Scripts\python.exe tools/lich.py
```

**USB-A** hosts USB MIDI devices such as a keyboard or controller. Stock Lich firmware stores patches and resources in onboard flash. A USB stick adds no storage. Supporting one would require USB mass storage and filesystem support in the firmware, with file access kept off the audio processing path. See the [Befaco manual, pages 3 and 8–9](https://befaco.org/docs/Lich/Lich_v1_User_Manual.pdf) and [OpenWare USB host initialization](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Source/usb_host.c).

## Set up a fresh Windows checkout

Use Git for Windows and 64-bit Python 3.12. Run these commands from the repository root in PowerShell. A short checkout path without spaces works best with the upstream makefiles.

```powershell
python -m venv .venv
.\.venv\Scripts\python.exe -m pip install -r requirements.txt
python tools/build.py
python -m unittest discover -s tests -v
```

The first build downloads pinned source revisions and checksum-verified [xPack](https://github.com/xpack-dev-tools) Arm GCC and Make archives to `.local/`. Later builds can run offline. Build tools stay local to this project. The Python MIDI dependency is only needed for `tools/lich.py`.

## Try the patch in RAM

With the audio level down and a source connected to the left and right inputs, start knob A fully counterclockwise and leave its CV input unpatched.

```powershell
python tools/build.py patch
.\.venv\Scripts\python.exe tools/lich.py --load-ram
```

This interrupts the current sound and replaces any unsaved RAM patch. The tool checks the patch header, sends the local `build/patch/Licher.bin` over MIDI, then queries the running patch name. Raise A slowly to hear both channels. Select a saved patch or power-cycle to leave the test. Stored slots are untouched.

The tool expects one OWL-LICH input/output pair. Use `--channel 2` for a device set to MIDI channel 2, for example. The [OWL patch library](https://www.rebeltech.org/patch-library/) also offers a device view in a Web MIDI browser. **Load** runs a patch in RAM. **Store** writes the selected slot.

## System firmware

`python tools/build.py firmware` packages `build/firmware/Licher-Lich-OWL2.syx` for the MIDI bootloader. The build does not communicate with hardware. The MIDI utility has no firmware-flash command.

**Verify the digital board before flashing.** The [Lich](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Lich/Inc/hardware.h) and [Lich3](https://github.com/RebelTechnology/OpenWare/blob/v22.5.0/Lich3/Core/Inc/hardware.h) builds both identify as OWL-LICH. Check the board marking or confirm the revision with Befaco. This image is only for the original OWL2 board. Preserve patches, resources and calibration settings and obtain the matching [stock recovery image](https://github.com/RebelTechnology/OpenWare/releases/tag/v22.5.0) before any firmware upgrade. See [OpenWareLab's Lich resources](https://www.openwarelab.org/Lich/) for the official upgrade tool.

The build uses [OpenWare v22.5.0](https://github.com/RebelTechnology/OpenWare/tree/v22.5.0) for the application and [OwlProgram](https://github.com/RebelTechnology/OwlProgram/tree/a4cd0e858a1b5eb9d8b2338984caaab84f1ae60a) for the patch. Edit the tracked files here. Upstream checkouts, generated binaries and local environments are excluded from Git.
