"""Check where a first-install.hex comes from.

usage: .tools/venv/bin/python tools/verify.py FILE.hex

It must hold exactly prebuilt/mcuboot.hex, which bootloader/build.sh can rebuild from
source, and a sketch signed with our key (keys/signing-key.pub.pem), and nothing else.
"""
import subprocess
import sys
import tempfile
from pathlib import Path

from intelhex import IntelHex

REPO = Path(__file__).resolve().parents[1]
SLOT0 = 0x60040000

if len(sys.argv) != 2:
    sys.exit(__doc__)
given = IntelHex(sys.argv[1]).todict()
given.pop("start_addr", None)
ours = IntelHex(str(REPO / "prebuilt/mcuboot.hex")).todict()
ours.pop("start_addr", None)
if {a: b for a, b in given.items() if a < SLOT0} != ours:
    sys.exit("NOT OK: the bootloader is not prebuilt/mcuboot.hex")
print("ok: the bootloader is prebuilt/mcuboot.hex")

sketch = {a - SLOT0: b for a, b in given.items() if a >= SLOT0}
if sorted(sketch) != list(range(len(sketch))):
    sys.exit("NOT OK: there is something besides the bootloader and one sketch")
with tempfile.NamedTemporaryFile(suffix=".bin") as f:
    f.write(bytes(sketch[i] for i in range(len(sketch))))
    f.flush()
    imgtool = Path(sys.executable).parent / "imgtool"
    r = subprocess.run([imgtool, "verify", "-k", REPO / "keys/signing-key.pub.pem", f.name],
                       capture_output=True, text=True)
if r.returncode:
    sys.exit(f"NOT OK: the sketch is not signed with our key. {r.stdout}{r.stderr}")
print("ok: the sketch is signed with our key")
