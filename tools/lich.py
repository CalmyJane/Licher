"""Query one Lich over USB MIDI. Only --load-ram replaces the running patch."""

import argparse
import re
import time

from owl import PATCH, ram_messages


def port(names):
    matches = [i for i, name in enumerate(names)
               if re.search(r"\bOWL[- ]LICH\b", name, re.I)]
    if len(matches) != 1:
        raise ValueError(f"Expected one OWL-LICH MIDI port, found {len(matches)}. "
                         "Check rack power and the USB-B data cable.")
    return matches[0]


def request(midi_in, midi_out, command, channel):
    # OpenWare Source/MidiHandler.cpp, REQUEST_SETTINGS (CC 67).
    midi_out.send_message([0xB0 | (channel - 1), 67, command])
    deadline = time.monotonic() + 1.5
    while time.monotonic() < deadline:
        received = midi_in.get_message()
        if not received:
            time.sleep(0.005)
            continue
        data = bytes(received[0])
        if (len(data) < 5 or data[:2] != b"\xf0\x7d" or data[-1] != 0xF7
                or not 0x20 <= data[2] <= 0x2F):
            continue
        if data[3] == 0x30:
            raise ValueError(data[4:-1].decode("ascii", "replace"))
        if data[3] != command:
            continue
        payload = data[4:-1]
        if command == 0x01:  # Entry zero is the active patch.
            if not payload.startswith(b"\0"):
                continue
            payload = payload[1:]
        return payload.split(b"\0")[0].decode("ascii", "replace")
    raise TimeoutError(f"No reply for 0x{command:02x}. Check MIDI access and --channel.")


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
    parser.add_argument("--load-ram", action="store_true",
                        help="run the local OWL2 patch until a patch change or power cycle")
    args = parser.parse_args()
    midi_in, midi_out = rtmidi.MidiIn(), rtmidi.MidiOut()
    try:
        source = port(midi_in.get_ports())
        destination = port(midi_out.get_ports())
        midi_in.ignore_types(sysex=False)
        midi_in.open_port(source)
        midi_out.open_port(destination)
        interact(midi_in, midi_out, args.channel, args.load_ram)
    except (OSError, ValueError, rtmidi.RtMidiError) as error:
        raise SystemExit(str(error)) from error
    finally:
        midi_in.close_port()
        midi_out.close_port()


if __name__ == "__main__":
    main()
