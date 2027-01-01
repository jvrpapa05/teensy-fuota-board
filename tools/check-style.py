"""Are the names in our own code as CONTRIBUTING.md wants them?

    python3 tools/check-style.py
"""
import re
import sys
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
OTHERS = set("""_VectorsRam __COUNTER__ __FILE_NAME__ __FUNCTION__ __VA_ARGS__ addMemoryForRead attachInterrupt findUntil parseInt beginTransmission default_CSPRNG digitalPinToInterrupt
digitalRead digitalToggle digitalWrite digitalWriteFast endTransmission localIP pinMode readBytesUntil setCallback setClock setServer setTimeout tempmonGetTemp""".split())
ours = [f for folder, pattern in (("arduino/libraries/FUOTA/src", "*.*"), ("arduino/libraries/FUOTA_TLS/src", "*.*"), ("examples", "**/*.*"),
                                  ("website/includes", "*.h")) for f in sorted((REPO / folder).glob(pattern)) if f.suffix in (".c", ".cpp", ".h", ".ino")]
wrong = 0
for f in ours:
    if f.name == "names.h":  # made by vendor-mbedtls.py
        continue
    text = re.sub(r'R"(\w*)\(.*?\)\1"', lambda m: '""' + "\n" * m[0].count("\n"), f.read_text("utf-8"), flags=re.S)
    text = re.sub(r'"(?:\\.|[^"\\\n])*"', '""', text)
    text = re.sub(r"/\*.*?\*/", lambda m: "\n" * m[0].count("\n"), text, flags=re.S)
    for number, line in enumerate(text.split("\n"), 1):
        line = line.split("//")[0]
        bad = [n for n in re.findall(r"\b[a-z_]\w*[A-Z]\w*\b", line)
               if n not in OTHERS and not n.startswith("uECC_")]
        bad += [n for n in re.findall(r"^\s*#\s*define\s+(\w+)", line) if n != n.upper()]
        for name in dict.fromkeys(bad):
            print(f"{f.relative_to(REPO)}:{number}: {name}")
            wrong += 1
if wrong or not ours:
    sys.exit(f"{wrong} names in another style: see CONTRIBUTING.md")
print(f"ok: {len(ours)} files")
