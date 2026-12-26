"""What website/docs/changelog.md says about one version, as text for its release on GitHub.

usage: changelog.py VERSION
"""
import re
import sys
from pathlib import Path

PAGE = Path(__file__).resolve().parents[1] / "website/docs/changelog.md"
SITE = "https://jvrpapa05.github.io/teensy-fuota-board/"


def notes(version):
    """The part under this version's heading, or "" if there is none."""
    for part in re.split(r"(?m)^## ", PAGE.read_text("utf-8"))[1:]:
        heading, _, text = part.partition("\n")
        if heading.split(" ")[0] == version:
            # Links to pages of the documentation, as they are on the website.
            text = re.sub(r"\]\((?!https?:)((?:[^)#]*/)?)(?:index|([^)/#]+))\.md(#[^)]*)?\)",
                          lambda m: f"]({SITE}{m[1]}{m[2] + '/' if m[2] else ''}{m[3] or ''})", text)
            return re.sub(r"(?m)(?<=\S)\n(?=  \S|[a-z])", " ", text).replace("   ", " ").strip()
    return ""


if __name__ == "__main__":
    print(notes(sys.argv[1]) or sys.exit(f"website/docs/changelog.md has nothing about {sys.argv[1]}"))
