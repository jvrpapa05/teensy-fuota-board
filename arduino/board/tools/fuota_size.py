# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Reports what the sketch takes, in place of Teensy's own report, which does not know about
MCUboot and the slots:

    fuota.py size -elf SKETCH.elf -boot mcuboot.hex -name SKETCH.ino [-build DIR -core DIR]

It answers as Arduino's recipe.advanced_size wants it. The RAM is counted as teensy_size does.
"""
import json
import os
import re
from collections import Counter
from pathlib import Path

from fuota_common import EEPROM, EEPROM_SIZE, FLASH, SLOT0, Elf, Layout, fail, options, read_hex, teensy_version
from fuota_pack import versioned_files

RAM_SIZE, RAM_BLOCK = 512 * 1024, 32 * 1024


def kb(n):
    return f"{(n + 1023) // 1024} KB"


def kb_down(n):
    return f"{max(n, 0) // 1024} KB"


def size(args):
    o = options("size", args, "elf", "boot", "name", "build", "core", "layout")
    layout = Layout(o.layout)
    updates = [f for f in versioned_files(o.name) if f.suffix == ".bin"]
    if not updates:
        fail(f"there is no {o.name}.VERSION.update.bin")
    used = updates[0].stat().st_size

    section = Counter()
    for name, _, flags, _, _, length in Elf(o.elf).sections:
        if flags & Elf.ALLOC:
            section[name] += length
    # Code in RAM1 gets whole blocks of 32 KB.
    code = section[".text.itcm"] + section[".fini"] + section[".ARM.exidx"]
    code_blocks = -(-code // RAM_BLOCK) * RAM_BLOCK
    variables1 = section[".data"] + section[".bss"]
    variables2, kinds2 = section[".bss.dma"], "DMAMEM variables"
    if section[".fuota_crash"]:
        variables2 += 0x20280000 - 0x2027EF00  # the heap ends where it starts
        kinds2 += ", and 4 KB for a crash"
    free1, free2 = RAM_SIZE - code_blocks - variables1, RAM_SIZE - variables2

    lines = ["flash, 8 MB"]
    for name, at, length, text in (
            ("MCUboot", FLASH, SLOT0 - FLASH, f"{kb(len(read_hex(o.boot)))} used, the bootloader"),
            ("slot0", SLOT0, layout.slot_size,
             f"{kb(used)} used ({100 * used / layout.usable:.1f}%), {kb_down(layout.usable - used)} free: this sketch"),
            ("slot1", layout.slot1, layout.slot_size, "the next update, or the version before"),
            ("files", layout.storage, EEPROM - layout.storage,
             f"Tracegale 32 KB, LittleFS {layout.for_files // 1024} KB" if layout.for_files else "only for Tracegale"),
            ("EEPROM", EEPROM, EEPROM_SIZE, "the EEPROM library")):
        lines.append(f"  {name:<9} 0x{at:08X}  {length // 1024:4} KB  {text}")
    lines.append("RAM")
    lines.append(f"  RAM1      {kb(code_blocks + variables1)} of 512 KB used: code {kb(code_blocks)}, variables {kb(variables1)}. "
                 f"{kb_down(free1)} free for local variables")
    lines.append(f"  RAM2      {kb(variables2)} of 512 KB used: {kinds2}. {kb_down(free2)} free for malloc and new")
    if section[".bss.extram"]:
        lines.append(f"  EXTRAM    {kb(section['.bss.extram'])} used: needs the extra memory chip")
    if o.core:
        lines.append(f"built with Teensy {teensy_version(o.core)}, FUOTA {our_version()}"
                     + "".join(f", {tls}" for tls in tls_versions(o.elf)))
        others = other_libraries(o.build, o.core)
        if others:
            lines.append("other libraries: " + ", ".join(others))

    answer = {"severity": "info"}
    if free1 <= 0 or free2 < 0:
        lines.append("*** THE SKETCH NEEDS MORE RAM THAN THERE IS.")
        answer = {"severity": "error", "error": "the sketch needs more RAM than there is"}
    elif free1 < 16 * 1024:
        lines.append("*** LITTLE RAM1 IS LEFT for local variables. The sketch may crash.")
        answer = {"severity": "warning"}
    answer["output"] = "\n".join(f"FUOTA: {line}" for line in lines)
    answer["sections"] = [{"name": name, "size": taken, "max_size": most} for name, taken, most in (
        ("slot0", used, layout.usable), ("RAM1", code_blocks + variables1, RAM_SIZE), ("RAM2", variables2, RAM_SIZE))]
    print(json.dumps(answer))


def our_version():
    found = re.search(r"(?m)^version=([0-9.]+)\s*$", (Path(__file__).parents[1] / "platform.txt").read_text("utf-8"))
    return found[1] if found else "(development)"


def tls_versions(elf):
    """FUOTA_TLS, if the sketch uses it: its name is in the sketch then, for tls_version()."""
    return sorted({m[1].decode() for m in re.finditer(rb"\0(Mbed TLS \d+\.\d+\.\d+)\0", Path(elf).read_bytes())})


def other_libraries(build, core):
    """Those that the sketch uses besides FUOTA and Teensy's own, with their versions: nothing
    keeps these from changing between two builds."""
    try:
        paths = json.loads(Path(build, "libraries.cache").read_text("utf-8")) or []  # the IDE writes it
    except (OSError, ValueError):
        return []
    teensy, found = Path(os.path.normpath(core)).parent.parent, []
    for path in (Path(os.path.normpath(p)) for p in paths):
        if teensy in path.parents:
            continue
        folder = path.parent if path.name == "src" else path
        name, version = folder.name, "without a version"
        try:
            properties = Path(folder, "library.properties").read_text("utf-8", "replace")
        except OSError:
            properties = ""
        for line in properties.splitlines():
            key, _, value = line.strip().partition("=")
            if key == "name":
                name = value
            elif key == "version":
                version = value
        if name not in ("01.FUOTA", "FUOTA_TLS"):
            found.append(f"{name} {version}")
    return sorted(found)
