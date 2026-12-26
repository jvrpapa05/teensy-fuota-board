# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""What several of the commands need: the flash layout, messages, and the two file formats."""
import argparse
import os
import re
import struct
import sys
from pathlib import Path

FLASH = 0x60000000
SLOT0 = 0x60040000
SLOT_SIZE = 0x200000
HEADER = 0x400
USABLE = SLOT_SIZE - 0x10000  # the rest is MCUboot's
SLOT1 = SLOT0 + SLOT_SIZE
STORAGE = SLOT1 + SLOT_SIZE
EEPROM = 0x607C0000
EEPROM_SIZE = 252 * 1024


def fail(text):
    print(f"FUOTA error: {text}", file=sys.stderr)
    sys.exit(1)


def notice(text):
    """The IDE shows this even without "verbose output"; standard output it does not."""
    print(f"FUOTA: {text}", file=sys.stderr)


def options(command, args, *names):
    """-name VALUE for each of the names; "" for one that is not given."""
    parser = argparse.ArgumentParser(prog=f"fuota.py {command}", allow_abbrev=False)
    for name in names:
        parser.add_argument(f"-{name}", default="")
    return parser.parse_args(args)


def sketch_sources(folder):
    """(name, contents) of the sketch's own files."""
    for name in sorted(os.listdir(folder)):
        if os.path.splitext(name)[1].lower() in (".ino", ".h", ".cpp"):
            yield name, Path(folder, name).read_bytes()


def teensy_version(core):
    """The folder that Boards Manager installed it into: .../hardware/avr/1.62.0/cores/teensy4.
    Teensy's platform.txt does not have it."""
    name = Path(os.path.normpath(core)).parent.parent.name
    return name if re.match(r"\d+\.\d+\.\d+", name) else "an unknown version"


class Elf:
    """The compiled sketch: sections, symbols, and where in flash each section goes."""
    NOBITS, ALLOC, LOAD, SYMTAB = 8, 2, 1, 2

    def __init__(self, path):
        self.data = data = Path(path).read_bytes()
        if data[:6] != b"\x7fELF\x01\x01":  # 32 bits, little-endian
            fail(f"{path} is not a compiled sketch")
        segments_at, sections_at = struct.unpack_from("<2I", data, 28)
        segment_size, segment_count, section_size, section_count, names = struct.unpack_from("<5H", data, 42)
        self.segments = [struct.unpack_from("<5I", data, segments_at + i * segment_size) for i in range(segment_count)]
        headers = [struct.unpack_from("<10I", data, sections_at + i * section_size) for i in range(section_count)]
        self.sections = []  # (name, type, flags, address, offset, size)
        for h in headers:
            self.sections.append((self.text(headers[names][4] + h[0]), *h[1:6]))
        self.symbols = {}
        for h in headers:
            if h[1] == self.SYMTAB:
                for at in range(h[4], h[4] + h[5], 16):
                    name, value = struct.unpack_from("<2I", data, at)
                    self.symbols[self.text(headers[h[6]][4] + name)] = value

    def text(self, at):
        return self.data[at:self.data.index(0, at)].decode("utf-8", "replace")

    def in_flash(self, address, offset, size):
        """Where a section is loaded from, or 0."""
        for kind, file_at, virtual, physical, file_size in self.segments:
            if kind == self.LOAD and virtual <= address and address + size <= virtual + file_size and offset >= file_at:
                return physical + address - virtual
        return 0


def read_hex(path):
    """The contents of mcuboot.hex, from the start of flash."""
    out, base = bytearray(), 0
    for number, line in enumerate(Path(path).read_text("ascii", "replace").split(), 1):
        try:
            record = bytes.fromhex(line[1:])
        except ValueError:
            record = b""
        if line[0] != ":" or len(record) < 5 or len(record) != 5 + record[0] or sum(record) % 256:
            fail(f"{path}, line {number}: not valid")
        kind, data = record[3], record[4:-1]
        if kind == 0:
            at = base + int.from_bytes(record[1:3], "big") - FLASH
            if at < 0 or at + len(data) > SLOT0 - FLASH:
                fail(f"{path} is not inside MCUboot's 256 KB")
            out.extend(b"\xff" * (at + len(data) - len(out)))
            out[at:at + len(data)] = data
        elif kind == 2:
            base = int.from_bytes(data, "big") << 4
        elif kind == 4:
            base = int.from_bytes(data, "big") << 16
    return out


def write_hex(path, parts):
    """parts: (address, contents) of each."""
    lines = []

    def record(kind, at, data):
        body = bytes([len(data), at >> 8 & 255, at & 255, kind]) + data
        lines.append(f":{body.hex().upper()}{-sum(body) & 255:02X}\n")

    for start, data in parts:
        for i in range(0, len(data), 16):
            if i == 0 or (start + i) % 0x10000 == 0:
                record(4, 0, (start + i >> 16).to_bytes(2, "big"))
            record(0, start + i, bytes(data[i:i + 16]))
    record(1, 0, b"")
    Path(path).write_bytes("".join(lines).encode())
