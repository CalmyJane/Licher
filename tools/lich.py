"""Query one Lich over USB MIDI. Only --install writes patch flash."""

import argparse
import hashlib
import re
import time
import zlib

from owl import PATCH, decode, number, ram_messages, upload, validate_patch, word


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


def read_slot_one(midi_in, midi_out, record):
    """OpenWare v22.5.0 SEND returns the actual bytes as numbered upload packets."""
    name, size, crc = record
    if name != b"Licher" or not 52 <= size <= 144 * 1024:
        raise ValueError("Slot 1 is not a recognized Licher patch. Leaving it unchanged.")
    midi_out.send_message(list(b"\xf0\x7d\x52\x18" + word(1) + b"\xf7"))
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
            validate_patch(raw)
            return bytes(raw)
        index += 1
    raise TimeoutError("Incomplete flash readback")


def persistent(midi_in, midi_out, channel, install):
    def read(command):
        return request(midi_in, midi_out, command, channel)

    data = PATCH.read_bytes()
    validate_patch(data)
    if read(0x20) != "Lich v22.5.0":
        raise ValueError("Slot installation and verification require Lich v22.5.0.")
    read(0x24)
    check_audio(midi_in, midi_out, channel)
    records, active = slots(midi_in, midi_out, channel)
    saved = read_slot_one(midi_in, midi_out, records[1]) if 1 in records else None
    if saved != data:
        if not install:
            raise ValueError("Slot 1 is empty or differs from the local bank.")
        if saved is None:
            # A missing MIDI reply must never be treated as permission to overwrite.
            if len(records) != 1 or read(0x23) != "Storage 0/8388608":
                raise ValueError("Cannot confirm empty storage. No patch written.")
        else:
            backup = PATCH.parent.parent / "backups" / (hashlib.sha256(saved).hexdigest() + ".bin")
            backup.parent.mkdir(parents=True, exist_ok=True)
            backup.write_bytes(saved)
            if backup.read_bytes() != saved:
                raise ValueError("Could not verify previous bank backup")
            print("Previous bank backed up to", backup)
        print("Uploading Licher. Keep rack power and USB connected.", flush=True)
        for message in upload(data, chunk=196):
            midi_out.send_message(list(message))
            time.sleep(0.008)
        read(0x24)  # No STORE if the transfer failed.
        # STORE user patch 1. Never send FLASH, ERASE or a settings write.
        midi_out.send_message(list(b"\xf0\x7d\x52\x11" + word(1) + b"\xf7"))
        time.sleep(1.3)
        read(0x24)
        records, active = slots(midi_in, midi_out, channel)
        if 1 not in records or read_slot_one(midi_in, midi_out, records[1]) != data:
            raise ValueError("Stored patch does not match local bank. Check before use.")
    elif install and active != 1:
        # The right file is saved, but another program (possibly RAM) is running.
        midi_out.send_message([0xC0 | (channel - 1), 1])
        time.sleep(0.5)
        records, active = slots(midi_in, midi_out, channel)
    status = read(0x24)
    if active != 1 or records[0][:2] != (b"Licher", len(data)) or not re.search(
            r"Memory: [1-9]\d*", status):
        raise ValueError("Flash matches, but slot 1 is not confirmed running.")
    print(f"Verified flash slot 1: Licher, {len(data)} bytes, SHA-256 {hashlib.sha256(data).hexdigest()}")
    print("Active slot 1:", status)
    if install:
        print("Check startup with a power cycle without USB before performing.")


def interact(midi_in, midi_out, channel, load_ram):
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
    if load_ram:
        messages = list(ram_messages(PATCH.read_bytes()))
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
    if load_ram and name != "Licher":
        raise ValueError("Device did not confirm Licher as the running patch.")


def main():
    import rtmidi

    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--channel", type=int, choices=range(1, 17), default=1)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--load-ram", action="store_true", help="temporary test only")
    mode.add_argument("--install", action="store_true",
                      help="store and verify Licher in flash slot 1 (empty device or Licher update)")
    mode.add_argument("--verify", action="store_true",
                      help="read back flash slot 1 and check it is running, without writing")
    args = parser.parse_args()
    midi_in, midi_out = rtmidi.MidiIn(), rtmidi.MidiOut()
    try:
        source = port(midi_in.get_ports())
        destination = port(midi_out.get_ports())
        midi_in.ignore_types(sysex=False)
        midi_in.open_port(source)
        midi_out.open_port(destination)
        if args.install or args.verify:
            persistent(midi_in, midi_out, args.channel, args.install)
        else:
            interact(midi_in, midi_out, args.channel, args.load_ram)
    except (OSError, ValueError, rtmidi.RtMidiError) as error:
        raise SystemExit(str(error)) from error
    finally:
        midi_in.close_port()
        midi_out.close_port()


if __name__ == "__main__":
    main()
