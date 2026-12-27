#!/usr/bin/env bash
# Download what bootloader/build.sh needs, into .tools/zephyrproject: Zephyr at the pinned
# revision, MCUboot and the few modules it uses, and the ARM toolchain and QEMU of the Zephyr SDK.
# Not needed to build sketches. Safe to re-run. Debian/Ubuntu x86-64.
#
# Needs: git curl wget cmake ninja-build device-tree-compiler gperf file xz-utils python3-venv
set -euo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/versions.sh"
ws="$TOOLS_DIR/zephyrproject" sdk="$HOME/zephyr-sdk-$ZEPHYR_SDK_VERSION"

for c in git curl wget cmake ninja dtc gperf file xz; do
	command -v "$c" > /dev/null || die "$c is missing; see the list at the top of $0"
done

mkdir -p "$ws"
[[ -x "$ws/.venv/bin/python" ]] || python3 -m venv "$ws/.venv"
"$ws/.venv/bin/pip" install -q "west==$WEST_VERSION"

if [[ ! -d "$ws/zephyr/.git" ]]; then
	git init -q "$ws/zephyr"
	git -C "$ws/zephyr" remote add origin https://github.com/zephyrproject-rtos/zephyr
fi
git -C "$ws/zephyr" fetch -q --depth 1 origin "$ZEPHYR_REV"
git -C "$ws/zephyr" checkout -q FETCH_HEAD
cd "$ws"
[[ -d .west ]] || .venv/bin/west init -l zephyr
# shellcheck disable=SC2086
.venv/bin/west update --narrow -o=--depth=1 $ZEPHYR_MODULES
.venv/bin/pip install -q -r zephyr/scripts/requirements-base.txt -r bootloader/mcuboot/scripts/requirements.txt

if [[ ! -x "$sdk/gnu/arm-zephyr-eabi/bin/arm-zephyr-eabi-gcc" || ! -d "$sdk/hosttools/sysroots" ]]; then # or only half of it
	tmp=$(mktemp -d); trap 'rm -rf "$tmp"' EXIT
	base="https://github.com/zephyrproject-rtos/sdk-ng/releases/download/v$ZEPHYR_SDK_VERSION"
	tarball="zephyr-sdk-${ZEPHYR_SDK_VERSION}_linux-x86_64_minimal.tar.xz"
	(cd "$tmp" && curl -fSLO "$base/$tarball" && curl -fsSLO "$base/sha256.sum" &&
		grep " $tarball\$" sha256.sum | sha256sum -c -)
	tar xf "$tmp/$tarball" -C "$HOME"
	(cd "$sdk" && ./setup.sh -t arm-zephyr-eabi -h -c)
fi
echo "Ready: bootloader/build.sh"
