"""Make what Arduino's Boards Manager downloads: the package and the index that names it.

usage: board-index.py PLATFORM_DIR VERSION REPOSITORY DOCUMENTATION OUT_DIR

OUT_DIR gets package_fuota_index.json, and fuota-VERSION.zip for the release vVERSION of the
REPOSITORY on GitHub. Older versions stay offered: an index that is already in OUT_DIR is
extended.
"""
import hashlib
import json
import sys
import zipfile
from pathlib import Path

source, version, repository, website, out = Path(sys.argv[1]), sys.argv[2], sys.argv[3].rstrip("/"), sys.argv[4], Path(sys.argv[5])
out.mkdir(parents=True, exist_ok=True)
archive = out / f"fuota-{version}.zip"
with zipfile.ZipFile(archive, "w", zipfile.ZIP_DEFLATED) as z:
    for f in sorted(p for p in source.rglob("*") if p.is_file()):
        # A fixed date, so that the same content gives the same file.
        info = zipfile.ZipInfo(f"fuota-{version}/{f.relative_to(source)}", (2026, 1, 1, 0, 0, 0))
        info.external_attr = 0o100644 << 16
        info.compress_type = zipfile.ZIP_DEFLATED
        z.writestr(info, f.read_bytes())
data = archive.read_bytes()

index_path = out / "package_fuota_index.json"
old = json.loads(index_path.read_text())["packages"][0]["platforms"] if index_path.exists() else []
platform = {
    "name": "Teensy with FUOTA",
    "architecture": "avr",
    "version": version,
    "category": "Contributed",
    "url": f"{repository}/releases/download/v{version}/{archive.name}",
    "archiveFileName": archive.name,
    "checksum": f"SHA-256:{hashlib.sha256(data).hexdigest()}",
    "size": str(len(data)),
    "boards": [{"name": "Teensy 4.1 (FUOTA)"}],
    "toolsDependencies": [],
}
# "More info" in the IDE opens the website.
index = {"packages": [{
    "name": "fuota",
    "maintainer": "PHITES",
    "websiteURL": website,
    "email": "vince@innotech.ph",
    "help": {"online": website},
    "platforms": [p for p in old if p["version"] != version] + [platform],
    "tools": [],
}]}
index_path.write_text(json.dumps(index, indent=2) + "\n")
print(f"Made {index_path}")
