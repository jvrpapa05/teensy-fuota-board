# Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
"""What the "Teensy 4.1 (FUOTA)" board does besides compiling. The Arduino IDE runs this three
times for each build, as platform.txt says:

    fuota.py conf   before compiling: makes tracegale_conf.h from the settings next to the sketch
    fuota.py pack   after linking: signs the sketch, and joins it with MCUboot
    fuota.py size   at the end: reports what the sketch takes

And for Sketch > Upload Using Programmer, if you use it:

    fuota.py send   sends the update to your Tracegale server

Plain Python, 3.9 or newer, with nothing to install. Only "send" uses the network, and starts another
program, the curl of your PC. The others do neither. It writes into the build folder, and elsewhere only this:

    next to the sketch    firmware_version.txt, and a .gitignore if there is none
    in its build/ folder  moves the exports of old versions into the folder "older"
    in your home folder   new keys, if you have none yet
"""
import os
import sys

# Python is started with -I, so that nothing from outside this folder is taken for a part of it.
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

from fuota_common import fail  # noqa: E402
from fuota_conf import conf  # noqa: E402
from fuota_pack import pack  # noqa: E402
from fuota_send import send  # noqa: E402
from fuota_size import size  # noqa: E402

COMMANDS = {"conf": conf, "pack": pack, "send": send, "size": size}


def main():
    for stream in (sys.stdout, sys.stderr):
        stream.reconfigure(encoding="utf-8", errors="backslashreplace", newline="\n")
    if len(sys.argv) < 2 or sys.argv[1] not in COMMANDS:
        fail("usage: fuota.py conf|pack|send|size ... ; see fuota.py")
    try:
        COMMANDS[sys.argv[1]](sys.argv[2:])
    except OSError as problem:
        fail(str(problem))


if __name__ == "__main__":
    main()
