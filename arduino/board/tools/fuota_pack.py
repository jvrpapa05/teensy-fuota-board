# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Signs the sketch for MCUboot, and joins the two:

    fuota.py pack -elf SKETCH.elf -boot mcuboot.hex -key dev|own|show -devkey FILE -sketch DIR
                  -hex OUT.hex -name SKETCH.ino [-updates signed|encrypted]
                  [-encryptionkey use|create]

-hex gets MCUboot and the sketch, for USB. SKETCH.ino.VERSION.update.bin is the signed sketch,
for FUOTA, and SKETCH.ino.VERSION.elf a copy for looking up crashes. With "show" the key is as
with "own", and its public half is printed. With "encrypted", only boards that have your encryption
key can open the update. -hex always has that key, if there is one, and is never encrypted.
"""
import hashlib
import os
import re
import struct
from pathlib import Path

from fuota_common import (FLASH, HEADER, LAYOUT_AT, LAYOUT_IN_HEADER, SLOT0, Elf, Layout, fail, notice, options, read_hex,
                          sketch_sources, write_hex)
from fuota_encrypt import PLACEHOLDER, encrypt
from fuota_folder import move_old_exports
from fuota_key import PUBLIC_START, load_encryption_key, load_key
from fuota_send import SKETCH_FOLDER, refuse_token_in


def pack(args):
    o = options("pack", args, "elf", "boot", "key", "devkey", "sketch", "hex", "name", "updates", "encryptionkey", "layout")
    layout = Layout(o.layout)
    code = load_sketch(o.elf, layout)
    refuse_token_in(o.elf, o.sketch)
    key = load_key("own" if o.key == "show" else o.key or "dev", o.devkey, o.sketch)
    encryption_key = load_encryption_key("dev" if o.key in ("dev", "") else "own", o.devkey, o.sketch, o.updates,
                                         o.encryptionkey == "create")
    version = find_version(o.sketch)
    image = signed(code, version, key, layout)
    boot = with_encryption_key(with_key(read_hex(o.boot), key), encryption_key)
    encrypted = o.updates == "encrypted"
    write_versioned(o.name, version, o.elf, signed(code, version, key, layout, encryption_key) if encrypted else image)
    write_hex(o.hex, [(FLASH, boot), *([(LAYOUT_AT, layout.record())] if layout.record() else []), (SLOT0, image)])
    move_old_exports(o.sketch)
    os.makedirs(Path(o.name).with_name("fuota"), exist_ok=True)
    Path(o.name).with_name("fuota").joinpath(SKETCH_FOLDER).write_text(o.sketch, "utf-8")
    how = "signed with the public DEVELOPMENT key, only for tests" if o.key in ("dev", "") else "signed"
    notice("firmware %d.%d.%d, " % version + how + (" and ENCRYPTED" if encrypted else ""))
    if o.key == "show":
        notice("public key for the Tracegale web app, all 4 lines:\n" + key.public_pem().rstrip())


def load_sketch(path, layout):
    """The sketch as it is in flash, after checking that MCUboot can start it."""
    elf = Elf(path)
    if "fuota_reset" not in elf.symbols:
        fail("add this line to the top of the sketch:  #include <FUOTA.h>")
    if layout.for_files <= 0 and any("LittleFS_Program5begin" in name for name in elf.symbols):
        fail("the sketch uses LittleFS_Program, and this flash layout has no room for files.\n"
             "             Choose another one under Tools > Flash layout, or use an SD card")
    code = bytearray()
    for name, kind, flags, address, offset, size in elf.sections:
        if kind == Elf.NOBITS or not flags & Elf.ALLOC or not size or name == ".eeprom":
            continue  # takes no flash
        to = elf.in_flash(address, offset, size)
        if to < SLOT0 + HEADER or to + size > SLOT0 + layout.usable:
            if SLOT0 + HEADER <= to < SLOT0 + layout.slot_size:
                too_large(to + size - SLOT0, layout)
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
        if not SLOT0 + HEADER <= at < SLOT0 + layout.usable:
            fail(f"{name} is not in flash: {at:#x}")
    return code


ENCRYPTED_AES128 = 4  # a flag in the header


def too_large(size, layout):
    text = f"the sketch is too large: {size} bytes; at most {layout.usable} fit"
    if layout.usable < size <= Layout("sketch").usable:
        text += ".\n             Tools > Flash layout > Largest sketch has more room"
    fail(text)


def signed(code, version, key, layout, encryption_key=None):
    """What `imgtool sign` makes: header, code, then its hash, the key's hash and the signature. With an
    encryption key as `imgtool sign -E`: the hash and the signature are of the code before that."""
    flags = ENCRYPTED_AES128 if encryption_key else 0
    image = bytearray(struct.pack("<2I2H2I2BH", 0x96F3B83D, 0, HEADER, 0, len(code), flags, *version).ljust(LAYOUT_IN_HEADER, b"\0"))
    image = (image + layout.record()).ljust(HEADER, b"\0")
    image += code
    digest = hashlib.sha256(image).digest()
    parts = [(0x10, digest), (0x01, hashlib.sha256(key.public_der()).digest()), (0x22, key.sign(digest))]
    if encryption_key:
        image[HEADER:], locked_key = encrypt(bytes(code), encryption_key.public)
        parts.append((0x32, locked_key))
    entries = b"".join(struct.pack("<2H", kind, len(data)) + data for kind, data in parts)
    image += struct.pack("<2H", 0x6907, 4 + len(entries)) + entries
    if len(image) > layout.usable:
        too_large(len(image), layout)
    return image


def with_key(boot, key):
    """MCUboot with this public key, in place of the one it was built with."""
    if boot.count(PUBLIC_START) != 1:
        fail("cannot find the key in MCUboot")
    at, public = boot.index(PUBLIC_START), key.public_der()
    boot[at:at + len(public)] = public
    return boot


def with_encryption_key(boot, key):
    """MCUboot with this private key in place of the placeholder. Without a key that one stays, and
    the library knows by it that the board opens no encrypted updates."""
    if boot.count(PLACEHOLDER) != 1:
        fail("cannot find the encryption key in MCUboot")
    if key:
        at = boot.index(PLACEHOLDER)
        boot[at:at + 32] = key.secret.to_bytes(32, "big")
    return boot


# --- the version ---

VERSION_LINE = re.compile(rb'^[ \t]*#[ \t]*define[ \t]+FIRMWARE_VERSION[ \t]+"?([^"\s]*)"?', re.M)


def find_version(folder):
    """From  #define FIRMWARE_VERSION "1.2"  in the sketch's own files, and builds are counted for
    the third number. With "1.2.3" it is that version."""
    for name, text in sketch_sources(folder):
        if re.search(rb"(?m)^[ \t]*#[ \t]*define[ \t]+FUOTA_VERSION\b", text):  # or it would become 1.0.0
            fail(f"{name}: FUOTA_VERSION is now called FIRMWARE_VERSION, as it is your firmware's")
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
            fail(f'{name}: FIRMWARE_VERSION must be like "1.0" or "1.0.0", not "{written}"')
        return next_version(folder, *numbers) if len(numbers) == 2 else tuple(numbers)
    notice("no FIRMWARE_VERSION in the sketch, so it is 1.0.0")
    return 1, 0, 0


# In the sketch's folder, so that it goes where the sketch goes.
COUNT_FILE = "firmware_version.txt"
COUNT_HEADER = "# The last build of each FIRMWARE_VERSION. FUOTA counts here: keep this file with the sketch.\n"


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
        fail(f"{series}{build} is too high: raise the second number of FIRMWARE_VERSION")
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
