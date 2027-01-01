"""Query one Lich over USB MIDI. Only --install writes patch flash."""

import argparse
import hashlib
import re
import time
import zlib

from owl import MOTION, PATCH, decode, number, ram_messages, upload, validate_patch, word

BASS_FIRMWARE = ("Lich v22.5.0", "Lich v23.0.0")
MOTION_FIRMWARE = ("Lich v22.5.rc4", *BASS_FIRMWARE)


def port(names):
    matches = [i for i, name in enumerate(names)
               if re.search(r"\bOWL[- ]LICH\b", name, re.I)]
    if len(matches) != 1:
        raise ValueError(f"Expected one OWL-LICH MIDI port, found {len(matches)}. "
                         "Check rack power and the USB-B data cable.")
    return matches[0]


def replies(midi_in, timeout=1.5):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        received = midi_in.get_message()
        if not received:
            time.sleep(0.005)
            continue
        data = bytes(received[0])
        if len(data) == 2 and data[0] & 0xF0 == 0xC0:
            yield None, data[1]  # Program Change ends the patch list.
            continue
        if (len(data) < 5 or data[:2] != b"\xf0\x7d" or data[-1] != 0xF7
                or not 0x20 <= data[2] <= 0x2F):
            continue
        if data[3] == 0x30:
            raise ValueError(data[4:-1].decode("ascii", "replace"))
        yield data[3], data[4:-1]


def request(midi_in, midi_out, command, channel):
    # OpenWare Source/MidiHandler.cpp, REQUEST_SETTINGS (CC 67).
    midi_out.send_message([0xB0 | (channel - 1), 67, command])
    for kind, payload in replies(midi_in):
        if kind != command:
            continue
        if command == 0x01:  # Entry zero is the active patch.
            if not payload.startswith(b"\0"):
                continue
            payload = payload[1:]
        return payload.split(b"\0")[0].decode("ascii", "replace")
    raise TimeoutError(f"No reply for 0x{command:02x}. Check MIDI access and --channel.")


def slots(midi_in, midi_out, channel):
    """Entry 0 describes the active patch, entries 1 and up describe saved patches."""
    midi_out.send_message([0xB0 | (channel - 1), 67, 1])
    records = {}
    for kind, payload in replies(midi_in):
        if kind is None and 0 in records:
            return records, payload
        if kind != 1:
            continue
        name, _, info = payload[1:].partition(b"\0")
        if len(info) != 10 or payload[0] in records:
            raise ValueError("Malformed patch list")
        records[payload[0]] = (name, number(info[:5]), number(info[5:]))
    raise TimeoutError("Incomplete patch list. Flash slot occupancy is unknown.")


def check_audio(midi_in, midi_out, channel):
    # The compact bank expects 48 kHz, stereo 24-bit samples and at most
    # 128 frames. Refuse an incompatible setup before replacing a good bank.
    midi_out.send_message([0xB0 | (channel - 1), 67, 3])
    settings = {}
    for kind, payload in replies(midi_in):
        if kind != 3 or payload[:2] not in (b"FS", b"BD", b"BS"):
            continue
        settings[payload[:2]] = int(payload[2:].rstrip(b"\0"), 16)
        if len(settings) == 3:
            if settings[b"FS"] != 48000 or settings[b"BD"] != 24 or not 1 <= settings[b"BS"] <= 128:
                raise ValueError("Check Lich audio settings: expected 48 kHz, 24-bit, 1-128 frames.")
            return
    raise TimeoutError("Could not confirm Lich audio settings.")


def read_slot(midi_in, midi_out, slot, record):
    """OpenWare SEND returns actual bytes as numbered upload packets."""
    name, size, crc = record
    if not 1 <= slot <= 39 or not name or not 52 <= size <= 144 * 1024:
        raise ValueError("Expected an occupied user patch slot.")
    midi_out.send_message(list(b"\xf0\x7d\x52\x18" + word(slot) + b"\xf7"))
    raw = bytearray()
    index = 0
    for kind, payload in replies(midi_in, timeout=8):
        if kind != 0x10:
            continue
        if number(payload[:5]) != index:
            raise ValueError("Out-of-order flash readback")
        block = payload[5:]
        if index == 0:
            if number(block) != size:
                raise ValueError("Wrong length in flash readback")
        elif len(raw) < size:
            raw.extend(decode(block))
            if not block or len(raw) > size:
                raise ValueError("Invalid flash readback block")
        else:
            if number(block) != crc or zlib.crc32(raw) != crc:
                raise ValueError("Flash readback checksum mismatch")
            if raw[:4] != b"\xde\xc0\xda\xda" or raw[28:43].split(b"\0", 1)[0] != name[:15]:
                raise ValueError("Flash patch header mismatch")
            return bytes(raw)
        index += 1
    raise TimeoutError("Incomplete flash readback")


def read_slot_one(midi_in, midi_out, record):
    if record[0] != b"Licher":
        raise ValueError("Slot 1 is not a recognized Licher patch. Leaving it unchanged.")
    data = read_slot(midi_in, midi_out, 1, record)
    validate_patch(data)
    return data


def backup_patch(saved):
    digest = hashlib.sha256(saved).hexdigest()
    backup = PATCH.parent.parent / "backups" / (digest + ".bin")
    backup.parent.mkdir(parents=True, exist_ok=True)
    if not backup.exists():
        backup.write_bytes(saved)
    if backup.read_bytes() != saved:
        raise ValueError("Could not verify previous bank backup")
    print("Previous bank backed up to", backup)
    return digest


def check_motion(read):
    # Motion allocates no heap. Require a live report from its audio loop.
    report = read(0x22)
    if re.fullmatch(r"Sending \d{1,3}", report):
        # SEND progress shares the message field with the 250 ms heartbeat.
        # Wait for the next processing report without repeating the transfer.
        time.sleep(0.30)
        report = read(0x22)
    if not re.fullmatch(r"Motion M[47] preset [0-9] boot [0-9]{2}", report):
        raise ValueError(f"Motion did not confirm processing: {report}")
    print(report)
    return int(report[-2:])


def meters(midi_in, midi_out, channel):
    """Read the compact bass patch's last complete second without changing slots."""
    def read(command):
        return request(midi_in, midi_out, command, channel)

    if read(0x01) != "Licher":
        raise ValueError("Select the compact Licher bass bank to read meters.")
    read(0x24)
    # Reading a status message consumes it. Wait for a complete new interval.
    time.sleep(1.05)
    report = read(0x22)
    if not re.fullmatch(r"Licher BASS M[47] preset [0-9]" +
                        "".join(rf" {label}\d{{3}}-\d{{3}}" for label in "CDFV"), report):
        raise ValueError(f"No meter report from the current patch: {report}")
    print(report)
    print("One-second min-max in % of nominal 10 V. C/D include knob offsets, "
          "F/V are filter/VCA commands.")


def persistent(midi_in, midi_out, channel, install, motion=False, slot=1, replace=None):
    def read(command):
        return request(midi_in, midi_out, command, channel)

    if not 1 <= slot <= 39 or (not motion and (slot != 1 or replace is not None)):
        raise ValueError("Custom user slots and explicit replacements require Motion.")
    name = b"LicherMotion" if motion else b"Licher"
    data = (MOTION if motion else PATCH).read_bytes()
    validate_patch(data, name)
    version = read(0x20)
    if version not in (MOTION_FIRMWARE if motion else BASS_FIRMWARE):
        raise ValueError(f"Unsupported firmware for {name.decode()}: {version}")
    read(0x24)
    check_audio(midi_in, midi_out, channel)
    records, active = slots(midi_in, midi_out, channel)
    saved = None
    if slot in records:
        if motion:
            saved = read_slot(midi_in, midi_out, slot, records[slot])
            if records[slot][0] != name and replace != hashlib.sha256(saved).hexdigest():
                raise ValueError(f"Slot {slot} contains another patch. Use --backup before replacing it.")
        else:
            saved = read_slot_one(midi_in, midi_out, records[1])
    if saved != data:
        if not install:
            raise ValueError(f"Slot {slot} is empty or differs from the local bank.")
        if saved is None:
            # A missing MIDI reply must never be treated as permission to overwrite.
            if replace is not None or len(records) != 1 or read(0x23) != "Storage 0/8388608":
                raise ValueError("Cannot confirm empty storage. No patch written.")
        else:
            backup_patch(saved)
        print(f"Uploading {name.decode()}. Keep rack power and USB connected.", flush=True)
        for message in upload(data, chunk=196):
            midi_out.send_message(list(message))
            time.sleep(0.008)
        read(0x24)  # No STORE if the transfer failed.
        # STORE a user patch only. Never send FLASH, ERASE or a settings write.
        midi_out.send_message(list(b"\xf0\x7d\x52\x11" + word(slot) + b"\xf7"))
        time.sleep(1.3)
        read(0x24)
        records, active = slots(midi_in, midi_out, channel)
        if slot not in records or read_slot(midi_in, midi_out, slot, records[slot]) != data:
            raise ValueError("Stored patch does not match local bank. Check before use.")
    elif install and active != slot:
        # The right file is saved, but another program (possibly RAM) is running.
        midi_out.send_message([0xC0 | (channel - 1), slot])
        time.sleep(0.5)
        records, active = slots(midi_in, midi_out, channel)
    status = read(0x24)
    if (active != slot or records[0][:2] != (name, len(data)) or
            (not motion and not re.search(r"Memory: [1-9]\d*", status))):
        raise ValueError(f"Flash matches, but slot {slot} is not confirmed running.")
    if motion and check_motion(read) != slot:
        raise ValueError(f"Slot {slot} runs but does not match the saved startup selection.")
    print(f"Verified flash slot {slot}: {name.decode()}, {len(data)} bytes, SHA-256 {hashlib.sha256(data).hexdigest()}")
    print(f"Active slot {slot}:", status)
    if install:
        print("Check startup with a power cycle without USB before performing.")


def interact(midi_in, midi_out, channel, load_ram, motion=False):
    def read(command):
        return request(midi_in, midi_out, command, channel)

    version = read(0x20)
    print("Firmware:", version)
    if not version.startswith("Lich "):
        raise ValueError("Unexpected device. Stopping.")
    try:
        print("Program status:", read(0x24))  # Bootloader cannot answer this.
    except ValueError as error:
        # A failed transfer leaves this error latched until the next
        # upload begins. Only an explicit RAM load can recover from it.
        if not load_ram or str(error) not in (
                "Error 0x60 Invalid SysEx checksum", "Error 0x60 Invalid checksum"):
            raise
        print("Starting a fresh RAM transfer after", error)
    expected = "LicherMotion" if motion else "Licher"
    if load_ram:
        if motion:
            if version not in MOTION_FIRMWARE:
                raise ValueError("Unsupported Lich version for Motion")
            check_audio(midi_in, midi_out, channel)
        messages = list(ram_messages((MOTION if motion else PATCH).read_bytes(), expected.encode()))
        for message in messages[:-1]:
            midi_out.send_message(list(message))
            time.sleep(0.008)
        # OpenWare checks the SysEx transfer first, then checks the copy
        # into program memory after RUN. Stop on either error.
        read(0x24)
        print("RAM transfer accepted")
        midi_out.send_message(list(messages[-1]))
        time.sleep(0.25)
        print("After RUN:", read(0x24))
    name = read(0x01)
    print("Active patch:", name)
    if load_ram and name != expected:
        raise ValueError(f"Device did not confirm {expected} as the running patch.")
    if motion and name == expected:
        check_motion(read)


def main():
    import rtmidi

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--channel", type=int, choices=range(1, 17), default=1)
    parser.add_argument("--motion", action="store_true", help="use the separate Motion CV patch")
    parser.add_argument("--slot", type=int, choices=range(1, 40), default=1, metavar="N",
                        help="Motion user slot, normally the stored startup slot")
    parser.add_argument("--replace", metavar="SHA256",
                        help="replace only this exact previous patch with Motion")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--meters", action="store_true", help="read bass C/D and filter/VCA ranges")
    mode.add_argument("--backup", action="store_true", help="read and back up the selected user slot")
    mode.add_argument("--load-ram", action="store_true", help="temporary test only")
    mode.add_argument("--install", action="store_true",
                      help="store and verify a patch in flash")
    mode.add_argument("--verify", action="store_true",
                      help="read back flash and check the selected patch is running")
    args = parser.parse_args()
    if args.meters and args.motion:
        parser.error("--meters requires the compact bass bank on the first Lich")
    if args.replace and not (args.motion and args.install):
        parser.error("--replace requires --motion --install")
    midi_in, midi_out = rtmidi.MidiIn(), rtmidi.MidiOut()
    try:
        source = port(midi_in.get_ports())
        destination = port(midi_out.get_ports())
        midi_in.ignore_types(sysex=False)
        midi_in.open_port(source)
        midi_out.open_port(destination)
        if args.meters:
            meters(midi_in, midi_out, args.channel)
        elif args.backup:
            records, active = slots(midi_in, midi_out, args.channel)
            if args.slot not in records:
                raise ValueError("Slot is empty or unknown")
            print("Active slot:", active, "Selected:", args.slot, records[args.slot][0])
            print("SHA-256:", backup_patch(read_slot(midi_in, midi_out, args.slot, records[args.slot])))
        elif args.install or args.verify:
            persistent(midi_in, midi_out, args.channel, args.install, args.motion,
                       args.slot, args.replace)
        else:
            interact(midi_in, midi_out, args.channel, args.load_ram, args.motion)
    except (OSError, ValueError, rtmidi.RtMidiError) as error:
        raise SystemExit(str(error)) from error
    finally:
        midi_in.close_port()
        midi_out.close_port()


if __name__ == "__main__":
    main()
