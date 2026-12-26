# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Signs the sketch for MCUboot, and joins the two:

    fuota.py pack -elf SKETCH.elf -boot mcuboot.hex -key dev|own|show -devkey FILE -sketch DIR
                  -hex OUT.hex -name SKETCH.ino

-hex gets MCUboot and the sketch, for USB. SKETCH.ino.VERSION.update.bin is the signed sketch,
for FUOTA, and SKETCH.ino.VERSION.elf a copy for looking up crashes. With "show" the key is as
with "own", and its public half is printed.
"""
import hashlib
import os
import re
import struct
from pathlib import Path

from fuota_common import FLASH, HEADER, SLOT0, SLOT_SIZE, USABLE, Elf, fail, notice, options, read_hex, sketch_sources, write_hex
from fuota_key import PUBLIC_START, load_key


def pack(args):
    o = options("pack", args, "elf", "boot", "key", "devkey", "sketch", "hex", "name")
    code = load_sketch(o.elf)
    key = load_key("own" if o.key == "show" else o.key or "dev", o.devkey, o.sketch)
    version = find_version(o.sketch)
    image = signed(code, version, key)
    boot = with_key(read_hex(o.boot), key)
    write_versioned(o.name, version, o.elf, image)
    write_hex(o.hex, [(FLASH, boot), (SLOT0, image)])
    notice("version %d.%d.%d" % version)
    if o.key in ("dev", ""):
        notice("signed with the DEVELOPMENT key, which is public: for automatic tests only, not for a product.")
    if o.key == "show":
        notice("your PUBLIC key, to register in the Tracegale web app. Copy all 4 lines. It is no secret:\n" + key.public_pem().rstrip())


def load_sketch(path):
    """The sketch as it is in flash, after checking that MCUboot can start it."""
    elf = Elf(path)
    if "fuota_reset" not in elf.symbols:
        fail("add this line to the top of the sketch:  #include <FUOTA.h>")
    code = bytearray()
    for name, kind, flags, address, offset, size in elf.sections:
        if kind == Elf.NOBITS or not flags & Elf.ALLOC or not size or name == ".eeprom":
            continue  # takes no flash
        to = elf.in_flash(address, offset, size)
        if to < SLOT0 + HEADER or to + size > SLOT0 + USABLE:
            if SLOT0 + HEADER <= to < SLOT0 + SLOT_SIZE:
                fail(f"the sketch is too large: at most {USABLE - HEADER} bytes fit")
            fail(f"{name} is outside the sketch's flash, at {to:#x}")
        start = to - SLOT0 - HEADER
        code.extend(b"\xff" * (start + size - len(code)))
        code[start:start + size] = elf.data[offset:offset + size]
    if len(code) < 8:
        fail("the sketch is empty")
    stack, reset = struct.unpack_from("<2I", code)
    if stack != 0x20280000 or reset != elf.symbols["fuota_reset"] | 1:
        fail(f"the sketch does not begin as MCUboot needs it: {stack:#x} {reset:#x}")
    # RAM is still empty when MCUboot jumps.
    for name in ("fuota_reset", "fuota_guard", "ResetHandler"):
        at = elf.symbols.get(name, 0)
        if not SLOT0 + HEADER <= at < SLOT0 + USABLE:
            fail(f"{name} is not in flash: {at:#x}")
    return code


def signed(code, version, key):
    """What `imgtool sign` makes: header, code, then its hash, the key's hash and the signature."""
    image = bytearray(struct.pack("<2I2H2I2BH", 0x96F3B83D, 0, HEADER, 0, len(code), 0, *version).ljust(HEADER, b"\0"))
    image += code
    digest = hashlib.sha256(image).digest()
    entries = b""
    for kind, data in ((0x10, digest), (0x01, hashlib.sha256(key.public_der()).digest()), (0x22, key.sign(digest))):
        entries += struct.pack("<2H", kind, len(data)) + data
    image += struct.pack("<2H", 0x6907, 4 + len(entries)) + entries
    if len(image) > USABLE:
        fail(f"the sketch is too large: {len(image)} bytes; at most {USABLE} fit")
    return image


def with_key(boot, key):
    """MCUboot with this public key, in place of the one it was built with."""
    if boot.count(PUBLIC_START) != 1:
        fail("cannot find the key in MCUboot")
    at, public = boot.index(PUBLIC_START), key.public_der()
    boot[at:at + len(public)] = public
    return boot


# --- the version ---

VERSION_LINE = re.compile(rb'^[ \t]*#[ \t]*define[ \t]+FUOTA_VERSION[ \t]+"?([^"\s]*)"?', re.M)


def find_version(folder):
    """From  #define FUOTA_VERSION "1.2"  in the sketch's own files, and builds are counted for
    the third number. With "1.2.3" it is that version."""
    for name, text in sketch_sources(folder):
        found = VERSION_LINE.search(text)
        if not found:
            continue
        written = found[1].decode("utf-8", "replace")
        if not re.fullmatch(r"[0-9]+(\.[0-9]+){1,2}", written):
            wrong = True
        else:
            numbers = [int(n) for n in written.split(".")]
            wrong = max(numbers[:2]) > 255 or numbers[-1] > 65535
        if wrong:
            fail(f'{name}: FUOTA_VERSION must be like "1.0" or "1.0.0", not "{written}"')
        return next_version(folder, *numbers) if len(numbers) == 2 else tuple(numbers)
    notice('no version in the sketch, so it is 1.0.0. To set it:  #define FUOTA_VERSION "1.0.1"')
    return 1, 0, 0


# In the sketch's folder, so that it goes where the sketch goes.
COUNT_FILE = "fuota_version.txt"
COUNT_HEADER = "# The last build of each FUOTA_VERSION. FUOTA counts here: keep this file with the sketch.\n"


def next_version(folder, major, minor):
    """major.minor.0 for the first build, then one more for each."""
    path, series, build, lines = Path(folder, COUNT_FILE), f"{major}.{minor}.", 0, []
    text = path.read_text("utf-8", "replace") if path.exists() else ""
    for line in map(str.strip, text.splitlines()):
        if not line or line.startswith("#"):
            continue
        if not line.startswith(series):
            lines.append(line)
            continue
        last = line[len(series):]
        if not re.fullmatch("[0-9]{1,5}", last):
            fail(f'{COUNT_FILE}: "{line}" is no version')
        build = max(build, int(last) + 1)
    # An automatic build starts from the same file each time, so its own number is added.
    run = os.environ.get("GITHUB_RUN_NUMBER", "")
    if os.environ.get("CI") and re.fullmatch("[0-9]{1,5}", run):
        build += int(run)
    if build > 65535:
        fail(f"{series}{build} is too high: raise the second number of FUOTA_VERSION")
    lines.append(f"{series}{build}")
    try:
        path.write_bytes((COUNT_HEADER + "\n".join(lines) + "\n").encode())
    except OSError as problem:
        fail(f"cannot count this build, so the next one would get the same version: {problem}")
    return major, minor, build


# --- the two files for a server ---

def versioned_files(name):
    """SKETCH.ino.1.2.3.update.bin and SKETCH.ino.1.2.3.elf, which a build left. The IDE exports
    only what starts with SKETCH.ino."""
    name = Path(name)
    pattern = re.compile(re.escape(name.name) + r"\.[0-9]+\.[0-9]+\.[0-9]+\.(elf|update\.bin)")
    return [name.with_name(f) for f in sorted(os.listdir(name.parent)) if pattern.fullmatch(f)]


def write_versioned(name, version, elf_path, image):
    """In place of the files of the build before, or the IDE would export those again."""
    for old in [*versioned_files(name), Path(f"{name}.update.bin")]:
        old.unlink(missing_ok=True)
    start = "%s.%d.%d.%d" % (name, *version)
    Path(start + ".elf").write_bytes(Path(elf_path).read_bytes())
    Path(start + ".update.bin").write_bytes(image)
