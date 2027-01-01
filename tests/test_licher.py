"""Offline tests. Build the patch first. Building all also tests firmware packaging."""

import sys
import unittest
import zlib
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import lich
import owl


def decode(data):
    out = bytearray()
    for i, b in enumerate(data):
        if i % 8 == 0:
            mask = b
        else:
            out.append(b | ((mask & 1) << 7))
            mask >>= 1
    return bytes(out)


def number(data):
    return int.from_bytes(decode(data), "big")


class LicherTests(unittest.TestCase):
    def check_upload(self, packets, raw):
        for i, msg in enumerate(packets):
            self.assertEqual(msg[:4], bytes.fromhex("F0 7D 52 10"))
            self.assertEqual(msg[-1], 0xF7)
            self.assertLessEqual(len(msg), 256)
            self.assertLess(max(msg[1:-1]), 128)
            self.assertEqual(number(msg[4:9]), i)
        self.assertEqual(number(packets[0][9:-1]), len(raw))
        self.assertEqual(b"".join(decode(m[9:-1]) for m in packets[1:-1]), raw)
        self.assertEqual(number(packets[-1][9:-1]), zlib.crc32(raw))

    def test_packing_boundaries(self):
        self.assertEqual(owl.encode(b"\x80\x01\xff"), b"\x05\x00\x01\x7f")
        for length in (1, 6, 7, 8, 209, 210, 211, 420, 512):
            raw = (bytes(range(256)) * 2)[:length]
            self.check_upload(list(owl.upload(raw)), raw)

    def test_performance_patch(self):
        data = owl.PATCH.read_bytes()
        owl.validate_patch(data)
        # Catch a stale build of the original level-only patch.
        for label in (b"Energy", b"Amount", b"Groove", b"Duck", b"Filter>", b"Envelope>"):
            self.assertIn(label + b"\0", data)
        for wrong in (data[:-1], b""):
            with self.assertRaises(ValueError):
                list(owl.ram_messages(wrong))
        with self.assertRaises(ValueError):
            owl.firmware_file(data)

    @unittest.skipUnless(owl.FIRMWARE.exists(), "optional OWL2 firmware was not built")
    def test_firmware_stays_separate(self):
        raw = (owl.ROOT / ".local/OpenWare/Lich/Build/Lich.bin").read_bytes()
        syx = owl.FIRMWARE.read_bytes()
        packets = [p + b"\xf7" for p in syx.split(b"\xf7")[:-1]]
        self.check_upload(packets[:-1], raw)
        self.assertEqual(packets[-1][:4], bytes.fromhex("F0 7D 52 13"))
        self.assertEqual(number(packets[-1][4:-1]), zlib.crc32(raw))
        for wrong in (raw, syx):
            with self.assertRaises(ValueError):
                list(owl.ram_messages(wrong))

    def test_midi_selection(self):
        self.assertEqual(lich.port(["Other", "OWL-LICH 1"]), 1)
        for names in ([], ["Other"], ["OWL-LICH 1", "OWL-LICH 2"]):
            with self.assertRaises(ValueError):
                lich.port(names)

    @patch("builtins.print")
    @patch("lich.time.sleep")
    @patch("lich.request")
    def test_read_only_bass_meters(self, request, sleep, output):
        status = "Licher BASS M7 preset 1 C000-045 D000-050 F005-046 V000-080"
        request.side_effect = ["Licher", "CPU: 10%", status]
        lich.meters(None, None, 1)
        self.assertEqual([call.args[2] for call in request.call_args_list], [1, 0x24, 0x22])
        output.assert_any_call(status)
        sleep.assert_called_once_with(1.05)
        request.side_effect = ["LicherMotion"]
        with self.assertRaisesRegex(ValueError, "bass bank"):
            lich.meters(None, None, 1)
        request.side_effect = ["Licher", "CPU: 10%", "Licher BASS 1"]
        with self.assertRaisesRegex(ValueError, "No meter report"):
            lich.meters(None, None, 1)

    @patch("builtins.print")
    @patch("lich.time.sleep")
    @patch("lich.request")
    def test_bad_checksum_stops_before_run(self, request, _sleep, _print):
        error = ValueError("Error 0x60 Invalid SysEx checksum")
        request.side_effect = ["Lich v22.5.0", "OK", error]
        messages = []
        class Output:
            def send_message(self, data):
                messages.append(bytes(data))
        with self.assertRaisesRegex(ValueError, "Invalid SysEx checksum"):
            lich.interact(None, Output(), 1, True)
        self.assertTrue(messages)
        self.assertTrue(all(m[3] == 0x10 for m in messages))
        request.side_effect = ["Lich v22.5.0", error]
        with self.assertRaises(ValueError):
            lich.interact(None, Output(), 1, False)
        request.side_effect = ["Lich v22.5.0", ValueError("Error 0x60 Invalid checksum"),
                               "OK", "CPU: 6%", "Licher"]
        lich.interact(None, Output(), 1, True)
        self.assertEqual(messages[-1], bytes.fromhex("F0 7D 52 12 F7"))

    @patch("builtins.print")
    @patch("lich.time.sleep")
    def test_query_and_ram_only(self, _sleep, _print):
        class FakeMidi:
            def __init__(self):
                self.sent = []
                self.reply = None

            def send_message(self, message):
                self.sent.append(bytes(message))
                if message[0] == 0xB0:
                    value = {0x20: b"Lich v22.5.0", 0x24: b"OK", 0x01: b"\0Licher\0"}[message[2]]
                    self.reply = bytes([0xF0, 0x7D, 0x20, message[2]]) + value + b"\xf7"

            def get_message(self):
                return self.reply, 0

        midi = FakeMidi()
        lich.interact(midi, midi, 1, False)
        self.assertEqual(midi.sent, [bytes([0xB0, 67, c]) for c in (0x20, 0x24, 1)])
        midi = FakeMidi()
        lich.interact(midi, midi, 1, True)
        packets = [m for m in midi.sent if m[0] == 0xF0]
        self.check_upload(packets[:-1], owl.PATCH.read_bytes())
        self.assertEqual(packets[-1], bytes.fromhex("F0 7D 52 12 F7"))


if __name__ == "__main__":
    unittest.main()
