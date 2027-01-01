"""Simulate the OpenWare v22.5.0 patch list, STORE and SEND protocol."""

import hashlib
import sys
import tempfile
import unittest
import zlib
from pathlib import Path
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
import lich
import owl


class Device:
    def __init__(self, saved=None):
        self.saved = saved
        self.active = int(saved is not None)
        self.name = b"Licher"
        self.slot = 1
        self.report = b"Motion M4 preset 0 boot 01"
        self.storage = b"Storage 0/8388608"
        self.version = b"Lich v22.5.0"
        self.status = b"CPU: 13% Memory: 429440"
        self.rate = b"FSbb80"
        self.bad_upload = self.bad_store = False
        self.pending = bytearray()
        self.size = 0
        self.queue = []
        self.commands = []

    def reply(self, cmd, payload):
        self.queue.append(b"\xf0\x7d\x20" + bytes([cmd]) + payload + b"\xf7")

    def get_message(self):
        return (self.queue.pop(0), 0) if self.queue else None

    def send_message(self, message):
        packet = bytes(message)
        if packet[0] == 0xC0:
            self.active = packet[1]
            return
        if packet[0] == 0xB0:
            cmd = packet[2]
            if cmd == 1:
                if self.saved is None:
                    self.reply(1, bytes(12))
                else:
                    entry = self.name + b"\0" + owl.word(len(self.saved))
                    self.reply(1, b"\0" + entry + owl.word(0))
                    self.reply(1, bytes([self.slot]) + entry + owl.word(zlib.crc32(self.saved)))
                self.queue.append(bytes([0xC0, self.active]))
            elif cmd == 3:
                for setting in (self.rate, b"BD18", b"BS20"):
                    self.reply(3, setting)
            elif cmd == 0x24 and self.pending and self.bad_upload:
                self.reply(0x30, b"Error 0x60 Invalid SysEx checksum")
            else:
                self.reply(cmd, {0x20: self.version, 0x22: self.report,
                                 0x23: self.storage, 0x24: self.status}[cmd])
            return
        if packet[:3] != b"\xf0\x7d\x52" or packet[-1] != 0xF7:
            raise AssertionError("Unexpected MIDI command")
        cmd = packet[3]
        self.commands.append(cmd)
        if cmd == 0x10:
            if owl.number(packet[4:9]) == 0:
                self.size = owl.number(packet[9:-1])
            elif len(self.pending) < self.size:
                self.pending.extend(owl.decode(packet[9:-1]))
            elif packet[9:-1] != owl.word(zlib.crc32(self.pending)):
                raise AssertionError("Bad transfer CRC")
        elif packet[4:-1] != owl.word(self.slot):
            raise AssertionError("Unexpected patch slot")
        elif cmd == 0x11:
            if self.bad_store:
                self.pending[-1] ^= 1
            self.saved = bytes(self.pending)
            self.name = self.saved[28:43].split(b"\0")[0]
            self.active = self.slot
        elif cmd == 0x18:
            for msg in owl.upload(self.saved, chunk=203):
                self.reply(0x10, msg[4:-1])
        else:
            raise AssertionError("Unexpected flash or firmware command")


class InstallTests(unittest.TestCase):
    def setUp(self):
        self.data = owl.PATCH.read_bytes()
        folder = tempfile.TemporaryDirectory()
        self.addCleanup(folder.cleanup)
        self.local = Path(folder.name) / "patch/Licher.bin"
        self.local.parent.mkdir()
        self.local.write_bytes(self.data)
        for change in (patch.object(lich, "PATCH", self.local), patch("lich.time.sleep"),
                       patch("builtins.print")):
            change.start()
            self.addCleanup(change.stop)

    def test_install_then_verify_without_rewriting(self):
        board = Device()
        lich.persistent(board, board, 1, True)
        self.assertEqual(self.data, board.saved)
        self.assertEqual(board.commands[-2:], [0x11, 0x18])
        board.commands.clear()
        lich.persistent(board, board, 1, False)
        lich.persistent(board, board, 1, True)
        self.assertEqual(board.commands, [0x18, 0x18])

    def test_preserve_old_bank_before_replace(self):
        old = self.data[:-1] + bytes([self.data[-1] ^ 1])
        board = Device(old)
        lich.persistent(board, board, 1, True)
        name = hashlib.sha256(old).hexdigest() + ".bin"
        self.assertEqual((self.local.parent.parent / "backups" / name).read_bytes(), old)
        self.assertEqual(board.saved, self.data)
        self.assertEqual(board.commands[0], 0x18)

    def test_occupied_or_unknown_device(self):
        board = Device(self.data)
        board.name = b"Other patch"
        unknown = Device()
        unknown.storage = b"Storage 8960/8388608"
        wrong = Device()
        wrong.version = b"OWL Bootloader"
        incompatible = Device()
        incompatible.rate = b"FSac44"
        for dev in (board, unknown, wrong, incompatible):
            with self.assertRaises(ValueError):
                lich.persistent(dev, dev, 1, True)
            self.assertEqual(dev.commands, [])

    def test_transfer_failure_stops_before_store(self):
        board = Device()
        board.bad_upload = True
        with self.assertRaisesRegex(ValueError, "Invalid SysEx checksum"):
            lich.persistent(board, board, 1, True)
        self.assertEqual(set(board.commands), {0x10})
        self.assertIsNone(board.saved)

    def test_bad_flash_content_fails_even_with_matching_metadata(self):
        board = Device()
        board.bad_store = True
        with self.assertRaisesRegex(ValueError, "does not match"):
            lich.persistent(board, board, 1, True)

    def test_read_only_verification_rejects_empty_slot_ram_and_idle(self):
        ram = Device(self.data)
        ram.active = 0
        idle = Device(self.data)
        idle.status = b"CPU: 0% Memory: 0"
        for board in (Device(), ram, idle):
            with self.assertRaises(ValueError):
                lich.persistent(board, board, 1, False)
            self.assertFalse(set(board.commands) - {0x18})
        self.assertEqual(ram.active, 0)

    def test_motion_requires_exact_backup_and_live_report(self):
        # A foreign factory patch may have a longer name than the MIDI listing.
        old = bytearray(self.data)
        old[28:48] = b"Example factory FX".ljust(20, b"\0")
        board = Device(bytes(old))
        board.name = bytes(old[28:43])
        board.active = board.slot = 3
        board.version = b"Lich v22.5.rc4"
        board.status = b"CPU: 5% Memory: 0"
        board.report = b"Motion M4 preset 0 boot 03"
        motion = self.local.with_name("LicherMotion.bin")
        data = bytearray(self.data)
        data[28:41] = b"LicherMotion\0"
        motion.write_bytes(data)
        digest = hashlib.sha256(old).hexdigest()
        with patch.object(lich, "MOTION", motion):
            for wrong in (None, "0" * 64):
                with self.assertRaises(ValueError):
                    lich.persistent(board, board, 1, True, True, 3, wrong)
            for slot in (0, 40, 254, 255):
                with self.assertRaises(ValueError):
                    lich.persistent(board, board, 1, True, True, slot, digest)
            self.assertEqual(board.commands, [0x18, 0x18])
            lich.persistent(board, board, 1, True, True, 3, digest)
            self.assertEqual((self.local.parent.parent / "backups" / (digest + ".bin")).read_bytes(), old)
            self.assertEqual(board.saved, data)
            board.commands.clear()
            lich.persistent(board, board, 1, True, True, 3)
            lich.persistent(board, board, 1, False, True, 3)
            for bad in (b"unrelated", b"Motion M4 preset 0 boot 01"):
                board.report = bad
                with self.assertRaises(ValueError):
                    lich.persistent(board, board, 1, False, True, 3)
            self.assertEqual(board.commands, [0x18] * 4)

    def test_bass_v23_install_verify_and_guard(self):
        board = Device()
        board.version = b"Lich v23.0.0"
        board.status = b"CPU: 13% Memory: 429440 Overruns: 1"
        lich.persistent(board, board, 1, True)
        self.assertEqual(board.saved, self.data)
        board.commands.clear()
        lich.persistent(board, board, 1, False)
        self.assertEqual(board.commands, [0x18])
        for unsupported in (b"Lich v22.5.rc4", b"Lich v23.1.0", b"OWL Lich3 Boot v22.5.0"):
            board.version = unsupported
            with self.assertRaises(ValueError):
                lich.persistent(board, board, 1, True)
            self.assertEqual(board.commands, [0x18])

    def test_motion_v23(self):
        board = Device()
        board.version = b"Lich v23.0.0"
        motion = self.local.with_name("LicherMotion.bin")
        image = bytearray(self.data)
        image[28:41] = b"LicherMotion\0"
        motion.write_bytes(image)
        with patch.object(lich, "MOTION", motion):
            lich.persistent(board, board, 1, True, motion=True)
            self.assertEqual(board.saved, image)
            board.commands.clear()
            lich.persistent(board, board, 1, False, motion=True)
            self.assertEqual(board.commands, [0x18])
            board.version = b"Lich v23.1.0"
            with self.assertRaises(ValueError):
                lich.persistent(board, board, 1, True, motion=True)
            self.assertEqual(board.commands, [0x18])

    def test_motion_waits_for_processing_after_send(self):
        messages = iter(["Sending 100", "Motion M4 preset 5 boot 01"])
        self.assertEqual(lich.check_motion(lambda cmd: next(messages)), 1)
        with self.assertRaises(ValueError):
            lich.check_motion(lambda cmd: "Sending 100")

    @unittest.skipUnless(owl.MOTION.exists(), "build Motion with python tools/build.py motion")
    def test_motion_image_is_separate(self):
        image = owl.MOTION.read_bytes()
        owl.validate_patch(image, b"LicherMotion")
        for label in (b"L Control 1", b"L Control 2", b"R Control 1", b"R Control 2", b"Pitch>", b"Volume>"):
            self.assertIn(label + b"\0", image)
        with self.assertRaises(ValueError):
            owl.validate_patch(image)
        with self.assertRaises(ValueError):
            owl.validate_patch(self.data, b"LicherMotion")

    def test_reject_out_of_sequence_and_malformed_replies(self):
        board = Device(self.data)
        board.reply(0x10, owl.word(1) + owl.word(len(self.data)))
        with self.assertRaisesRegex(ValueError, "Out-of-order"):
            lich.read_slot_one(board, board, (b"Licher", len(self.data), zlib.crc32(self.data)))
        for packet in (b"\x00", b"\x02\x00", b"\x00\x80"):
            with self.assertRaises(ValueError):
                owl.decode(packet)
