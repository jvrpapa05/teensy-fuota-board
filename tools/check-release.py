"""Before a new version is released: is the new list for the Boards Manager the old one with
exactly this version added, and does it name the right files?

usage: check-release.py OLD_INDEX RELEASE_DIR VERSION
"""
import hashlib
import json
import sys
from pathlib import Path

from changelog import notes

old_path, folder, version = Path(sys.argv[1]), Path(sys.argv[2]), sys.argv[3]
old, new = (json.loads(p.read_text())["packages"] for p in (old_path, folder / "package_fuota_index.json"))


def need(ok, message):
    if not ok:
        sys.exit(f"NOT RELEASED: {message}")


need(len(old) == len(new) == 1, "the list must have one package")
before, after = old[0].pop("platforms"), new[0].pop("platforms")
need(old == new, "something besides the versions has changed")
need(after[:-1] == before, "the older versions must stay as they are")
need(after[-1]["version"] == version, f"the last version is {after[-1]['version']}, not {version}")
need(version not in [p["version"] for p in before], f"{version} is released already")
need(tuple(map(int, version.split("."))) > max(tuple(map(int, p["version"].split("."))) for p in before),
     f"{version} is not newer than the others")
for platform in before:  # the zips up to 0.15.0 share one release, older-versions
    need("/releases/download/" in platform["url"] and platform["url"].endswith(f"/{platform['archiveFileName']}"),
         f"{platform['url']} is not a release")
new_one = after[-1]
path = folder / new_one["archiveFileName"]
need(new_one["url"].endswith(f"/releases/download/v{version}/{path.name}"), f"{new_one['url']} is not where {path.name} will be")
need(path.is_file(), f"{path.name} is missing")
data = path.read_bytes()
need(new_one["checksum"] == f"SHA-256:{hashlib.sha256(data).hexdigest()}" and new_one["size"] == str(len(data)),
     f"{path.name} is not the file in the list")
need(notes(version), f"website/docs/changelog.md has nothing about {version}")
need((folder / f"fuota-board-{version}.zip").is_file(), f"fuota-board-{version}.zip is missing")
print(f"ok: {len(before)} older versions as before, and {version}")
