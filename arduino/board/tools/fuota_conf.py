# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Makes tracegale_conf.h from the settings next to the sketch, before it is compiled:

    fuota.py conf -sketch DIR -out DIR [-core DIR -teensy VERSION]

They are tracegale.conf, as the web app gives it, and the enrollment token: in tracegale_board.h, which
the examples bring, or in another .conf file. The sketch does not include tracegale_board.h,
so that it can be left out of Git. The names of .conf files do not matter, so
"tracegale (1).conf" and Notepad's "tracegale.conf.txt" do too. A sketch with its own
tracegale_conf.h uses that.
"""
import os
import re
from pathlib import Path

from fuota_common import fail, notice, options, sketch_sources, teensy_version
from fuota_folder import BOARD_HEADER, OLD_HEADER, make_gitignore, warn_git

HOST = "CONFIG_TRACEGALE_SERVER_HOST"
TOKEN = "CONFIG_TRACEGALE_ENROLL_TOKEN"

HOST_LINE = re.compile(rb'^[ \t]*CONFIG_TRACEGALE_SERVER_HOST="([^"\r\n]*)"', re.M)
CONF_INCLUDE = re.compile(rb'^[ \t]*#[ \t]*include[ \t]*"tracegale_conf\.h"', re.M)
CONF_LINE = re.compile(r'(CONFIG_TRACEGALE_\w+)\s*=\s*("[^"]*"|[^"\s]+)', re.A)
TOKEN_DEFINE = re.compile(r"^[ \t]*#[ \t]*define[ \t]+TRACEGALE_ENROLL_TOKEN\b[ \t]*([^\r\n]*?)[ \t]*(?://[^\r\n]*)?\r?$", re.M)
OBJECT = re.compile(rb"\bFuotaTracegale[ \t]+(\w+)[ \t]*[({]")
SETTINGS = rb"(interval_seconds|log_level|log|hardware|confirm_when_online|while_waiting|restart_modem)"
TOKEN_VALUE = re.compile(r'"tge_[A-Za-z0-9_-]{43}"')


def conf(args):
    o = options("conf", args, "sketch", "out", "core", "teensy")
    need_teensy(o.core, o.teensy)
    need_macros(o.sketch)
    os.makedirs(o.out, exist_ok=True)  # the compiler is told to look there in any case
    header, own = Path(o.out, "tracegale_conf.h"), Path(o.sketch, "tracegale_conf.h")

    if own.is_file() or not any(CONF_INCLUDE.search(text) for _, text in sketch_sources(o.sketch)):
        header.unlink(missing_ok=True)
        found = own.is_file() and HOST_LINE.search(own.read_bytes())
        if found:
            warn_example(found[1].decode("utf-8", "replace"))
        make_gitignore(o.sketch)
        warn_git(o.sketch)
        return
    lines, files = read_conf(o.sketch)
    if not lines.get(HOST):
        source = "             It is from the Tracegale web app: Devices > Enrollment keys."
        # An example, or a new sketch: the IDE keeps it in its own temporary folder until it is saved.
        if ".arduinoide-unsaved" in o.sketch.lower():
            fail("this sketch is not saved yet. First choose File > Save As.\n"
                 "             Then put tracegale.conf into the new folder, next to the .ino file.\n" + source)
        fail(f"put tracegale.conf into the sketch's folder, {o.sketch}\n{source}")
    make_gitignore(o.sketch)
    warn_git(o.sketch)
    made_from = " and ".join(files)
    text = f"// Made from {made_from}. Change those, not this.\n" 'static const char TRACEGALE_CONF[] = R"CONF(\n'
    text += "".join(f"{name}={lines[name]}\n" for name in sorted(lines)) + ')CONF";\n'
    # Left alone if it is the same, or everything would be compiled again.
    if not header.is_file() or header.read_bytes() != text.encode():
        with open(os.open(header, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o600), "wb") as f:
            f.write(text.encode())
    host = lines[HOST].strip('"')
    notice(f"Tracegale server {host}")
    warn_example(host)
    if TOKEN not in lines:
        notice(f"no token, so a new board cannot join. Paste it into {BOARD_HEADER}")


def need_teensy(core, needed):
    """Stops the build with any other Teensy package than the one that this version of FUOTA was
    tested with. It brings the core, the compiler and Teensy's own libraries."""
    found = teensy_version(core)
    if needed and found != needed:
        fail(f"Teensy {found} is installed, but this version of FUOTA was tested with {needed}.\n"
             f"             Tools > Board > Boards Manager > Teensy: choose {needed}, then Install.")


def need_macros(sketch):
    """Before 0.25.0 it was `tracegale.interval_seconds = 600;`. Says what to write instead, before the compiler complains."""
    sources = [(name, text.replace(b"\r", b"")) for name, text in sketch_sources(sketch)]
    objects = {found for _, text in sources for found in OBJECT.findall(text)}
    if not objects:
        return
    old = re.compile(rb"^[^/\"\n]*?\b((?:" + rb"|".join(sorted(objects)) + rb")[ \t]*\.[ \t]*" + SETTINGS + rb"[ \t]*=(?!=)[ \t]*([^;\n]*);)", re.M)
    changes = []
    for name, text in sources:
        for found in old.finditer(text):
            line, setting, value = (part.decode("utf-8", "replace") for part in found.groups())
            value = value.strip().lstrip("&") if setting == "log" else value.strip()
            changes.append(f"             {name}, line {text.count(bytes([10]), 0, found.start(1)) + 1}:\n"
                           f"                 {line}\n"
                           f"             is now\n"
                           f"                 TRACEGALE_{setting.upper()}({value});")
    if changes:
        fail("the settings of Tracegale have a new form, best at the top of the sketch:\n" + "\n".join(changes))


def warn_example(host):
    if host == "example.com" or host.endswith(".example.com"):
        notice(f"*** STILL THE EXAMPLE SERVER, {host}. Use the tracegale.conf from your web app")


def read_conf(folder):
    """The settings of all .conf files and the enrollment token's header in the folder, and which files had any."""
    lines, where, files = {}, {}, []
    for name in sorted(os.listdir(folder)):
        path = Path(folder, name)
        if path.is_dir() or not name.lower().endswith((".conf", ".conf.txt")):
            continue
        data = path.read_bytes()
        if data[:2] in (b"\xff\xfe", b"\xfe\xff"):
            fail(f"save {name} as UTF-8")
        for number, line in enumerate(data.decode("utf-8-sig", "replace").split("\n"), 1):
            line = line.strip()
            if not line.startswith("CONFIG_TRACEGALE_"):
                continue
            found = CONF_LINE.fullmatch(line)
            if not found or ')CONF"' in found[2]:
                fail(f'{name}, line {number}, is not like NAME="value"')  # not the line: it may be the token
            key, value = found.groups()
            if key == TOKEN and not TOKEN_VALUE.fullmatch(value):
                fail(f'{name}, line {number}: the token must be all of "tge_..." from the web app, in quotes')
            if lines.get(key, value) != value:
                fail(f"{where[key]} and {name} have different values for {key}. Remove the old file.")
            lines[key], where[key] = value, name
            if name not in files:
                files.append(name)
    for name in (BOARD_HEADER, OLD_HEADER):
        path = Path(folder, name)
        found = path.is_file() and TOKEN_DEFINE.search(path.read_text("utf-8", "replace"))
        if not found or found[1] == '""':
            continue
        if found[1].startswith('"tg_'):
            fail(f"{name}: this is the API token, tg_... It is for your PC, so it goes into tracegale_upload.h.\n"
                 '             The board needs the enrollment token, tge_...')
        if not TOKEN_VALUE.fullmatch(found[1]):
            fail(f'{name}: the token must be all of "tge_..." from the web app, in quotes')
        if lines.get(TOKEN, found[1]) != found[1]:
            fail(f"{where[TOKEN]} and {name} have different tokens. Remove the old one.")
        lines[TOKEN], where[TOKEN] = found[1], name
        files.append(name)
    return lines, files
