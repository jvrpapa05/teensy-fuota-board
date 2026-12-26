"""Check a signed sketch against what MCUboot needs, then join it with MCUboot.

usage: finish.py SKETCH.elf UPDATE.bin MCUBOOT.hex PUBLIC_KEY.pem OUT.hex
"""
import struct
import subprocess
import sys
from pathlib import Path

from elftools.elf.elffile import ELFFile
from intelhex import IntelHex

FLASH, SLOT0, SLOT_SIZE, HEADER = 0x60000000, 0x60040000, 0x200000, 0x400
USABLE = SLOT_SIZE - 0x10000  # the rest is MCUboot's


def need(ok, message):
    if not ok:
        sys.exit(f"error: {message}")


elf_path, update_path, boot_path, key_path, out_path = sys.argv[1:]
image = Path(update_path).read_bytes()

need(struct.unpack_from("<I", image)[0] == 0x96F3B83D, "no MCUboot header")
need(struct.unpack_from("<H", image, 8)[0] == HEADER, "wrong header size")
need(len(image) <= USABLE, f"the image is {len(image)} bytes; at most {USABLE} fit")

with open(elf_path, "rb") as f:
    elf = ELFFile(f)
    symbols = {s.name: s["st_value"] for s in elf.get_section_by_name(".symtab").iter_symbols()}
    segments = [s for s in elf.iter_segments() if s["p_type"] == "PT_LOAD"]
    for sec in elf.iter_sections():
        if sec["sh_type"] == "SHT_NOBITS" or not sec["sh_flags"] & 2 or not sec["sh_size"]:
            continue  # takes no flash
        seg = next(s for s in segments if s.section_in_segment(sec))
        at = seg["p_paddr"] + sec["sh_addr"] - seg["p_vaddr"]
        need(SLOT0 + HEADER <= at and at + sec["sh_size"] <= SLOT0 + USABLE,
             f"{sec.name} is outside slot0, at {at:#x}")

stack, reset = struct.unpack_from("<II", image, HEADER)
need(stack == 0x20280000, f"wrong first stack pointer {stack:#x}")
need(reset == symbols["fuota_reset"] | 1, f"wrong entry {reset:#x}")
# RAM is still empty when MCUboot jumps.
for name in ("fuota_reset", "fuota_guard", "ResetHandler"):
    need(SLOT0 + HEADER <= symbols[name] < SLOT0 + USABLE, f"{name} is not in flash: {symbols[name]:#x}")

# Against the key that is in MCUboot, not the one that signed.
check = subprocess.run([Path(sys.executable).parent / "imgtool", "verify", "-k", key_path, update_path],
                       capture_output=True, text=True)
need(check.returncode == 0, f"the signature does not match {key_path}: {check.stdout}{check.stderr}")

merged = IntelHex(boot_path)
need(merged.minaddr() == FLASH and merged.maxaddr() < SLOT0, "MCUboot is not inside its 256 KB")
merged.frombytes(image, offset=SLOT0)
merged.start_addr = None
merged.write_hex_file(out_path)
print(f"Checked: entry {reset:#x}, {len(image)} of {USABLE} bytes used, signature good.")
