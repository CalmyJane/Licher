"""OpenWare v22.5.0 binary checks and USB MIDI SysEx framing."""

import struct
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATCH = ROOT / "build/patch/Licher.bin"
MOTION = ROOT / "build/patch/LicherMotion.bin"
FIRMWARE = ROOT / "build/firmware/Licher-Lich-OWL2.syx"


def validate_patch(data, name=b"Licher"):
    if not 52 <= len(data) <= 144 * 1024:
        raise ValueError("Invalid OWL2 patch size")
    magic, start, end, entry = struct.unpack_from("<4I", data)
    if (magic != 0xDADAC0DE or start != 0x2000C000 or end - start != len(data)
            or not start < entry < end or not entry & 1
            or data[28:52].split(b"\0", 1)[0] != name):
        raise ValueError(f"Expected the {name.decode()} OWL2 RAM patch")


def validate_firmware(data):
    if not 8 <= len(data) <= 320 * 1024:
        raise ValueError("Invalid Lich application size")
    stack, reset = struct.unpack_from("<II", data)
    if (stack != 0x2000C000 or not 0x08010000 < reset < 0x08010000 + len(data)
            or not reset & 1 or b"Lich v22.5.0-Licher." not in data):
        raise ValueError("Expected a Licher application linked after the OWL2 bootloader")


def encode(data):
    # Source/sysex.c packs the high bits before each group, low bit first.
    result = bytearray()
    for offset in range(0, len(data), 7):
        block = data[offset:offset + 7]
        result.append(sum((b >> 7) << i for i, b in enumerate(block)))
        result.extend(b & 0x7F for b in block)
    return bytes(result)


def word(number):
    return encode(struct.pack(">I", number))


def decode(data):
    """Unpack an OpenWare SysEx payload, rejecting malformed groups."""
    raw = bytearray()
    for offset in range(0, len(data), 8):
        mask = data[offset]
        for bit, value in enumerate(data[offset+1:offset+8]):
            raw.append(value | (((mask >> bit) & 1) << 7))
    if encode(raw) != data:
        raise ValueError("Invalid SysEx encoding")
    return bytes(raw)


def number(data):
    if len(data) != 5:
        raise ValueError("Expected a packed 32-bit word")
    return int.from_bytes(decode(data), "big")


def upload(data, chunk=210):
    # Source/FirmwareLoader.hpp expects a length, numbered chunks and CRC32.
    prefix = bytes.fromhex("F0 7D 52 10")
    yield prefix + word(0) + word(len(data)) + b"\xf7"
    index = 1
    for offset in range(0, len(data), chunk):
        yield prefix + word(index) + encode(data[offset:offset + chunk]) + b"\xf7"
        index += 1
    yield prefix + word(index) + word(zlib.crc32(data)) + b"\xf7"


def ram_messages(data, name=b"Licher"):
    validate_patch(data, name)
    # 196 bytes aligns each RAM packet to both a 7-byte SysEx group and
    # a 32-bit word. Leave offline system-firmware packaging unchanged.
    yield from upload(data, chunk=196)
    yield bytes.fromhex("F0 7D 52 12 F7")  # RUN, no slot or flash write


def firmware_file(data):
    """Offline packaging only. The MIDI tool never sends this file."""
    validate_firmware(data)
    command = bytes.fromhex("F0 7D 52 13") + word(zlib.crc32(data)) + b"\xf7"
    return b"".join(upload(data)) + command
