# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Keeps the sketch's folder in order: a .gitignore, and the old exports out of the way."""
import os
import re
from pathlib import Path

from fuota_common import notice

GITIGNORE = """\
# Made by FUOTA. Change it as you like: a .gitignore that is there already is left alone.

# Secret: the Tracegale tokens, and your keys if they are in this folder
tracegale_token.h
tracegale_conf.h
tracegale-token.conf*
*.pem

# What is built. These files have the token in them, too
build/
"""
TOKEN_IN_CONF = re.compile(rb'^[ \t]*CONFIG_TRACEGALE_ENROLL_TOKEN="tge_', re.M)


def make_gitignore(sketch):
    """So that the token is not in Git by accident, if the sketch ever goes there."""
    # Not in the IDE's temporary folder, nor in an automatic build, which starts from Git.
    if ".arduinoide-unsaved" in str(sketch).lower() or os.environ.get("CI"):
        return
    text = GITIGNORE
    for name in sorted(os.listdir(sketch)):  # somebody may have pasted the token into tracegale.conf
        path = Path(sketch, name)
        if name.lower().endswith((".conf", ".conf.txt")) and not name.startswith("tracegale-token.conf") \
                and path.is_file() and TOKEN_IN_CONF.search(path.read_bytes()):
            text = text.replace("*.pem\n", f"/{name}\n*.pem\n")
    try:
        with open(Path(sketch, ".gitignore"), "x", encoding="utf-8", newline="\n") as f:
            f.write(text)
    except OSError:  # there is one, or the folder is read-only
        return
    notice("made a .gitignore, so secrets and built files stay out of Git")


EXPORTED = re.compile(r"(.+\.ino\.([0-9]+)\.([0-9]+)\.([0-9]+))\.(elf|update\.bin)")


def move_old_exports(sketch):
    """The IDE copies each export into the sketch's build folder, and never removes one. The newest
    stays there, and the others go into the folder "older". They are kept, because a crash can only
    be looked up with the .elf of exactly the version that is on the board.

    This runs before the IDE copies the new one, which it also does not say. So after an export
    there are two."""
    folder = Path(sketch, "build", "fuota.avr.teensy41")
    try:
        exports = {}  # SKETCH.ino.1.2.3: its files
        for name in os.listdir(folder):
            found = EXPORTED.fullmatch(name)
            if found:
                exports.setdefault((found[1], tuple(map(int, found.group(2, 3, 4)))), []).append(folder / name)
        newest = max(exports, key=lambda e: (max(f.stat().st_mtime for f in exports[e]), e[1]), default=None)
        for export, files in exports.items():
            if export != newest:
                (folder / "older").mkdir(exist_ok=True)
                for file in files:
                    file.replace(folder / "older" / file.name)
    except OSError:  # there is no such folder yet, or a file is open in another program: then the next time
        pass
