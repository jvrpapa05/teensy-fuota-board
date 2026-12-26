"""Bring a release of Mbed TLS into arduino/libraries/FUOTA_TLS, for the Teensy's own Ethernet.

    python3 tools/vendor-mbedtls.py          run it again after changing VERSION and SHA256

Takes only the files that our settings need, all into one folder: with folders in folders, the
compiler's paths get longer than the 260 characters that Windows allows. Two things are changed in
them, by this script: every #include names its file in that folder, and every function has another
name (names.h). Teensy's library FNET has an Mbed TLS of 2018 with the same names, and both end up
in one sketch. One line of a comment, about a compiler that nobody uses for a Teensy, is left out.
"""
import hashlib
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
from pathlib import Path

# A branch that gets fixes until March 2029: https://github.com/Mbed-TLS/mbedtls/blob/development/BRANCHES.md
VERSION = "4.1.2"
SHA256 = "392215e5e4846df04e2f4c4516079303bd73edde837d8f3e68fb4d4d7ddf0126"

REPO = Path(__file__).resolve().parents[1]
LIBRARY = REPO / "arduino/libraries/FUOTA_TLS/src"
OUT = LIBRARY / "mbedtls"
SETTINGS = {"include/mbedtls/mbedtls_config.h": LIBRARY / "tls_config.h",
            "tf-psa-crypto/include/psa/crypto_config.h": LIBRARY / "crypto_config.h"}
SOURCES = ["library", "tf-psa-crypto/core", "tf-psa-crypto/platform", "tf-psa-crypto/extras", "tf-psa-crypto/utilities",
           "tf-psa-crypto/drivers/builtin/src"]
INCLUDES = ["include", "tf-psa-crypto/include", "tf-psa-crypto/drivers/builtin/include", "tf-psa-crypto/dispatch", *SOURCES]
FLAGS = ["-Os", "-ffunction-sections", "-mcpu=cortex-m7", "-mthumb", "-mfloat-abi=hard", "-mfpu=fpv5-d16"]


def tool(name):
    return next((REPO / ".tools/arduino/packages/teensy/tools").glob(f"teensy-compile/*/arm/bin/arm-none-eabi-{name}"))


def download():
    with urllib.request.urlopen(f"https://github.com/Mbed-TLS/mbedtls/releases/download/mbedtls-{VERSION}/mbedtls-{VERSION}.tar.bz2") as r:
        data = r.read()
    if hashlib.sha256(data).hexdigest() != SHA256:
        sys.exit("this is not the release that we know")
    return data


def main():
    with tempfile.TemporaryDirectory() as folder:
        folder = Path(folder)
        with tarfile.open(fileobj=io.BytesIO(download()), mode="r:bz2") as t:
            t.extractall(folder, filter="data")
        source = folder / f"mbedtls-{VERSION}"
        for name, ours in SETTINGS.items():
            shutil.copy(ours, source / name)
            (source / name).with_name("names.h").write_text("")  # still the old names

        # What do our settings need? Every file that is not empty, and every header that it names.
        include = [f"-I{source / i}" for i in INCLUDES]
        keep, names = set(), set()
        for c in sorted(f for s in SOURCES for f in (source / s).glob("*.c")):
            o = folder / "x.o"
            run = subprocess.run([tool("gcc"), *FLAGS, *include, "-MD", "-MF", folder / "x.d", "-c", c, "-o", o], capture_output=True, text=True)
            if run.returncode:
                sys.exit(f"{c.relative_to(source)}:\n{run.stderr[:3000]}")
            symbols = subprocess.run([tool("nm"), "-g", "--defined-only", o], capture_output=True, text=True, check=True).stdout.split()[2::3]
            if not symbols:
                continue
            names |= {s for s in symbols if s.startswith("mbedtls_")}
            needed = (folder / "x.d").read_text().replace("\\\n", " ").split()[1:]
            keep |= {Path(os.path.normpath(n)).relative_to(source) for n in needed if n.startswith(str(source))}

        shutil.rmtree(OUT, ignore_errors=True)
        OUT.mkdir(parents=True)
        # Two files of the same name: all but the first get their folder's name in front.
        flat = {}
        for f in sorted(keep, key=lambda f: (len(f.parts), f)):
            flat[f] = f.name if f.name not in flat.values() else f"{f.parent.name}_{f.name}"
        if len(set(flat.values())) != len(keep):
            sys.exit("two files have the same name")
        for f in sorted(keep):
            to = OUT / flat[f]

            def where(m):
                """The file that this #include in f means."""
                for base in (f.parent, *map(Path, INCLUDES)):
                    found = Path(os.path.normpath(base / m[2]))
                    if found in keep:
                        return f'{m[1]}"{flat[found]}"'
                return m[0]  # the compiler's own, or not used with our settings
            text = re.sub(r"(?m)^ \* - CCC \(.*\n", "", (source / f).read_text("utf-8"))
            to.write_text(re.sub(r'(?m)^(\s*#\s*include\s*)["<]([^">]+)[">]', where, text), "utf-8")
        for name, ours in SETTINGS.items():
            (OUT / flat[Path(name)]).write_text(f'// Our settings.\n#include "../{ours.name}"\n')
        (LIBRARY / "names.h").write_text(
            "// Made by tools/vendor-mbedtls.py: other names than those in Teensy's library FNET.\n#pragma once\n"
            + "".join(f"#define {n} fuota_{n}\n" for n in sorted(names)))
        shutil.copy(source / "LICENSE", OUT / "LICENSE")
        (OUT / "VERSION").write_text(f"Mbed TLS {VERSION}, by tools/vendor-mbedtls.py, which changed the names of files in #include, and of functions (../names.h), and left out one line of a comment.\nhttps://github.com/Mbed-TLS/mbedtls/releases/tag/mbedtls-{VERSION}\n")
        sources = [f for f in keep if f.suffix == ".c"]
        print(f"Mbed TLS {VERSION}: {len(sources)} sources, {len(keep) - len(sources)} headers, {len(names)} new names")


if __name__ == "__main__":
    main()
