#!/usr/bin/env bash
# Install what building a sketch needs, into .tools/. Safe to re-run. Linux x86-64.
# Zephyr is not needed here; see setup-zephyr.sh for rebuilding MCUboot.
set -euo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/versions.sh"
mkdir -p "$TOOLS_DIR/bin"

if [[ "$("$TOOLS_DIR/bin/arduino-cli" version 2>/dev/null)" != *"Version: $ARDUINO_CLI_VERSION "* ]]; then
	tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
	base="https://github.com/arduino/arduino-cli/releases/download/v$ARDUINO_CLI_VERSION"
	tarball="arduino-cli_${ARDUINO_CLI_VERSION}_Linux_64bit.tar.gz"
	curl -fsSL -o "$tmp/$tarball" "$base/$tarball"
	curl -fsSL -o "$tmp/sums" "$base/$ARDUINO_CLI_VERSION-checksums.txt"
	(cd "$tmp" && grep " $tarball\$" sums | sha256sum -c -)
	tar xzf "$tmp/$tarball" -C "$TOOLS_DIR/bin" arduino-cli
fi

python="$TOOLS_DIR/python-$PYTHON_VERSION-windows"
if [[ ! -d $python ]]; then
	tmp2=$(mktemp -d)
	curl -fsSL -o "$tmp2/python.zip" "https://www.python.org/ftp/python/$PYTHON_VERSION/python-$PYTHON_VERSION-embed-amd64.zip"
	echo "$PYTHON_SHA256  $tmp2/python.zip" | sha256sum -c -
	python3 -m zipfile -e "$tmp2/python.zip" "$tmp2/python"
	mv "$tmp2/python" "$python"; rm -rf "$tmp2"
fi

cli="$TOOLS_DIR/bin/arduino-cli"
"$cli" core update-index
"$cli" core install "teensy:avr@$TEENSY_CORE_VERSION"

[[ -x "$TOOLS_DIR/venv/bin/python" ]] || python3 -m venv "$TOOLS_DIR/venv"
"$TOOLS_DIR/venv/bin/pip" install -q "imgtool==$IMGTOOL_VERSION" intelhex pyelftools "smpmgr==$SMPMGR_VERSION"
echo "Ready."
