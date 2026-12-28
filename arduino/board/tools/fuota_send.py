# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""Sketch > Upload Using Programmer, with Tools > Programmer > Tracegale: upload, or upload and rollout:

    fuota.py send -build DIR -name SKETCH.ino -layout LAYOUT [-rollout yes]

sends the update and its .elf, which the build before this has made, to the Tracegale server. It
offers them to no board: you start the rollout in the web app. With -rollout yes, it starts that too, for
the cohort in tracegale_token.h, or for all boards of the project if that is "", as in the web app.

The calls and their fields are those of https://jvrpapa05.github.io/tracegale-firmware/upload-tool.md

The API token is in tracegale_token.h, next to the sketch. The server is the one in tracegale.conf.
This is the only part of FUOTA on the PC that uses the network, with the curl that Windows and
macOS bring, and it runs only for this menu entry.
"""
import base64
import json
import os
import re
import shutil
import subprocess
from pathlib import Path
from urllib.parse import urlencode

from fuota_common import fail, notice, options, sketch_sources
from fuota_conf import HOST, TOKEN_HEADER, read_conf

SKETCH_FOLDER = "sketch_folder.txt"  # in the build folder: the IDE does not say it for an upload
HARDWARE = {"standard": "teensy41", "files": "teensy41-more-files", "sketch": "teensy41-largest-sketch"}  # as in FuotaTracegale.h
HARDWARE_LINE = re.compile(rb'^[ \t]*TRACEGALE_HARDWARE[ \t]*\([ \t]*"([^"\r\n]+)"', re.M)
API_TOKEN = re.compile(r"tg_[A-Za-z0-9_-]{20,}")


def read_define(sketch, name, missing=""):
    """The text of  #define NAME "text"  in tracegale_token.h, or `missing` without such a line."""
    path = Path(sketch, TOKEN_HEADER)
    text = path.read_text("utf-8", "replace") if path.is_file() else ""
    found = re.search(rf'^[ \t]*#[ \t]*define[ \t]+{name}[ \t]+"([^"\r\n]*)"', text, re.M)
    return found[1].strip() if found else missing


def refuse_token_in(elf, sketch):
    """The API token can do what your account can, so it must not get into the firmware."""
    token = read_define(sketch, "TRACEGALE_API_TOKEN")
    if API_TOKEN.fullmatch(token) and token.encode() in Path(elf).read_bytes():
        fail(f'your TRACEGALE_API_TOKEN is in the firmware. Remove #include "{TOKEN_HEADER}" from the sketch:\n'
             "             the build reads that file by itself")


def send(args):
    o = options("send", args, "build", "name", "layout", "rollout")
    build = Path(o.build)
    try:
        sketch = Path(build, "fuota", SKETCH_FOLDER).read_text("utf-8")
    except OSError:
        fail("build the sketch first")
    token = read_define(sketch, "TRACEGALE_API_TOKEN")
    if not token:
        fail(f"no API token. It is from the Tracegale web app: your name > Your account > New token,\n"
             f"             with Read and write for Crashes and for Updates.\n"
             f"             Put it into {TOKEN_HEADER}, in a line of its own:\n"
             '             #define TRACEGALE_API_TOKEN "tg_..."')
    if token.startswith("tge_"):
        fail("TRACEGALE_API_TOKEN has the enrollment token, tge_... The API token begins with tg_")
    if not API_TOKEN.fullmatch(token):
        fail(f'{TOKEN_HEADER}: TRACEGALE_API_TOKEN must be all of "tg_..." from the web app')
    cohort = read_define(sketch, "TRACEGALE_ROLLOUT_COHORT", missing=None)
    if cohort is None:  # "" is for all boards, so never take that for granted. Also said before a rollout is wanted
        fail(f"who gets a rollout? Put one of these lines into {TOKEN_HEADER}. Nothing was sent:\n"
             '             #define TRACEGALE_ROLLOUT_COHORT "test"   only the boards in the cohort test\n'
             '             #define TRACEGALE_ROLLOUT_COHORT ""       ALL boards of the project')
    warn_git(sketch)

    updates = [f for f in sorted(os.listdir(build)) if f.startswith(o.name + ".") and f.endswith(".update.bin")]
    if len(updates) != 1:
        fail("build the sketch first")
    update = updates[0]
    elf = update[:-len("update.bin")] + "elf"
    version = update[len(o.name) + 1:-len(".update.bin")]
    hardware = next((found[1].decode("utf-8", "replace") for _, text in sketch_sources(sketch)
                     for found in [HARDWARE_LINE.search(text)] if found), HARDWARE[o.layout or "standard"])
    lines, _ = read_conf(sketch)
    address = read_define(sketch, "TRACEGALE_WEB").rstrip("/") or "https://" + lines.get(HOST, '""').strip('"')
    if not re.fullmatch(r"https://[A-Za-z0-9.-]+(:[0-9]{1,5})?", address):
        fail(f"no Tracegale server. Put tracegale.conf into {sketch}" if address == "https://" else
             f"{TOKEN_HEADER}: TRACEGALE_WEB must be like \"https://tracegale.example.com\"")
    server = Server(address, token, read_define(sketch, "TRACEGALE_PROJECT"), build,
                    lines.get("CONFIG_TRACEGALE_SERVER_CA", "").strip('"'))

    # Copies, because a Verify in the meantime puts the next version there.
    for name, copy in ((elf, "fuota/send.elf"), (update, "fuota/send.update.bin")):
        shutil.copyfile(build / name, build / copy)
    # The .elf first: then no release is ever there without it.
    notice(f"sending firmware {version} to {address}")
    server.post("symbols", "fuota/send.elf", elf, name=elf)
    answer = server.post("releases", "fuota/send.update.bin", update, hardware=hardware)
    there = f"the server has firmware {version} already" if answer.get("already_uploaded") else \
        f"done. Firmware {version} for {hardware} is on the server"
    if o.rollout != "yes":
        notice(f"{there}.\n       Start the rollout in the web app, under Updates")
        return
    notice(there)
    try:
        number = answer["release"]["id"]
    except (KeyError, TypeError):
        fail(f"no rollout was started: the server did not say the number of the release, but {json.dumps(answer)[:500]}\n"
             "             Start it in the web app, under Updates")
    request = Path(build, "fuota", "rollout.json")
    # "replace" ends the other rollouts of this hardware to the same cohort, which this one overtakes.
    request.write_text(json.dumps({"release_id": number, "cohort": cohort, "percent": 100, "replace": True}), "utf-8")
    started = server.post("rollouts", "fuota/rollout.json", "the rollout. The update is there: start it in the web app", kind="application/json")
    boards = started.get("devices_matching")
    notice(f'rollout started to {f"the {hardware} boards in the cohort {cohort}" if cohort else f"ALL {hardware} boards of the project"}'
           f'{f": {boards}" if boards else ""}.\n'
           "       Each one gets it at its next check-in. Earlier rollouts to the same boards have ended")
    if boards == 0:
        notice(f"*** NO BOARD GETS IT YET: none is {hardware}" + (f" and in the cohort {cohort}. Is its name right?" if cohort else ""))


class Server:
    def __init__(self, address, token, project, build, authority):
        self.address, self.token, self.project, self.build = address, token, project, build
        self.authority = authority  # the server's own, for a server without a public certificate
        self.use_authority = False

    def post(self, what, file, called, kind="application/octet-stream", **query):
        if self.project:
            query["project"] = self.project
        url = f"{self.address}/api/v1/{what}" + (f"?{urlencode(query)}" if query else "")
        code, status, answer = self.curl(url, file, kind)
        if code == 60 and self.authority and not self.use_authority:  # not a public certificate
            self.use_authority = True
            code, status, answer = self.curl(url, file, kind)
        if code:
            why = {6: "there is no such server", 7: "it does not answer", 28: "it takes too long", 35: "no secure connection",
                   60: "its certificate is not trusted"}.get(code, f"curl error {code}")
            fail(f"cannot reach {self.address}: {why}.\n"
                 f"             Is the web app at another address? Add it to {TOKEN_HEADER}:\n"
                 '             #define TRACEGALE_WEB "https://tracegale.example.com:8444"')
        try:
            found = json.loads(answer)
        except ValueError:
            found = None
        if status in (200, 201) and isinstance(found, dict):
            return found
        if status == 401:
            fail("the server does not know this API token. Is it complete? Was it revoked, or has it ended?\n"
                 "             Make a new one in the web app: your name > Your account > New token")
        if status == 403 and isinstance(found, dict) and found.get("needs"):
            fail("this API token may not do that. Make a new one in the web app: your name > Your account > New token,\n"
                 "             with Read and write for Crashes and for Updates.\n"
                 f"             The server says: {str(found.get('error'))[:500]}")
        if status == 403:
            fail("this account may not upload. It must be an Operator: see Members in the web app")
        if isinstance(found, dict):
            text = str(found.get("error") or answer)
            if status == 400 and "project" in text and not self.project:
                fail("your account has more than one project. Put the short name of this one into\n"
                     f'             {TOKEN_HEADER}:  #define TRACEGALE_PROJECT "..."\n'
                     "             It is in the web app: your name > Your account > Your projects\n"
                     f"             The server says: {text[:500]}")
            fail(f"the server refused {called}: {text[:500]}")
        fail(f"{self.address} did not answer like Tracegale, but with HTTP {status}. If a sign-on page is in front of it,\n"
             f"             let /api/v1/{what} through")

    def curl(self, url, file, kind):
        """curl's own exit code, the HTTP status, and the answer. All that is secret goes through a pipe, not into
        the command line, which others on this PC could read."""
        settings = ["silent", "http1.1", 'proto = "=https"', "connect-timeout = 20", "max-time = 900", f'url = "{url}"',
                    f'header = "Authorization: Bearer {self.token}"', 'header = "Expect:"', f'header = "Content-Type: {kind}"',
                    f'data-binary = "@{file}"', r'write-out = "\n%{http_code}"']
        if self.use_authority:
            pem = Path(self.build, "fuota", "server-ca.pem")
            text = base64.b64encode(base64.b64decode(self.authority)).decode()
            pem.write_text("-----BEGIN CERTIFICATE-----\n" + "\n".join(text[i:i + 64] for i in range(0, len(text), 64))
                           + "\n-----END CERTIFICATE-----\n", "ascii")
            settings.append('cacert = "fuota/server-ca.pem"')
            if os.name == "nt":
                settings.append("ssl-no-revoke")  # such an authority has no list of revoked ones to look at
        program = Path(os.environ.get("SystemRoot", r"C:\Windows"), "System32", "curl.exe") if os.name == "nt" else shutil.which("curl")
        if not program or not Path(program).exists():
            fail("this needs curl. Windows 10 and macOS have it; on Linux, install the package curl")
        # From the build folder, so that no folder with special letters in its name is in the settings.
        done = subprocess.run([str(program), "--disable", "--config", "-"], input="\n".join(settings).encode(), cwd=self.build,
                              stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                              creationflags=getattr(subprocess, "CREATE_NO_WINDOW", 0))  # Windows only
        answer, _, status = done.stdout.decode("utf-8", "replace").rpartition("\n")
        return done.returncode, int(status) if status.isdigit() else 0, answer


def warn_git(sketch):
    """Is the sketch in Git, and no .gitignore keeps the token out?"""
    folders = [Path(sketch), *Path(sketch).parents]
    top = next((i for i, folder in enumerate(folders) if (folder / ".git").exists()), None)
    if top is None:
        return
    for folder in folders[:top + 1]:
        ignore = folder / ".gitignore"
        if ignore.is_file() and TOKEN_HEADER in ignore.read_text("utf-8", "replace"):
            return
    notice(f"*** {TOKEN_HEADER} HAS YOUR API TOKEN, AND NO .gitignore KEEPS IT OUT OF GIT. Add its name to {Path(sketch, '.gitignore')}")
