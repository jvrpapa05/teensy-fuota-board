#!/usr/bin/env bash
# Build MCUboot into build/bootloader/mcuboot.hex, and say whether it is the same as the
# committed prebuilt/mcuboot.hex. Run tools/setup-zephyr.sh first.
#
#   bootloader/build.sh [--files | --sketch | --console]
#
#   --files     for Tools > Flash layout > More files (into mcuboot-files.hex)
#   --sketch    for Tools > Flash layout > Largest sketch (into mcuboot-sketch.hex)
#   --console   print what MCUboot does on pins 0/1 (into mcuboot-console.hex)
#
# ZEPHYR_WORKSPACE names another west workspace at the same revision to use instead.
# The key built in is the public one, keys/signing-key.pub.pem.
set -euo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/../tools/versions.sh"

name=mcuboot quiet=";$REPO_DIR/bootloader/quiet.conf" slot_kb=2048
case "${1:-}" in
'') ;;
--files) name=mcuboot-files slot_kb=1024 ;;
--sketch) name=mcuboot-sketch slot_kb=3824 ;;
--console) name=mcuboot-console quiet='' ;;
*) die "unknown option '$1'" ;;
esac

ws="${ZEPHYR_WORKSPACE:-$TOOLS_DIR/zephyrproject}"
[[ -x "$ws/.venv/bin/west" ]] || die "no Zephyr workspace at $ws; run tools/setup-zephyr.sh"
rev=$(git -C "$ws/zephyr" rev-parse HEAD)
[[ $rev == "$ZEPHYR_REV"* ]] || die "$ws has Zephyr $rev, not $ZEPHYR_REV"
key="$REPO_DIR/keys/signing-key.pub.pem"
[[ -f "$key" ]] || die "no $key; see tools/new-key.sh"

# For BOOT_ENCRYPT_IMAGE: the private key whose 32 bytes are "FUOTA placeholder, gets replaced".
mkdir -p "$REPO_DIR/build/bootloader"
placeholder="$REPO_DIR/build/bootloader/placeholder.pem"
python3 -I - "$REPO_DIR/arduino/board/tools" > "$placeholder" <<'END'
import sys
sys.path.insert(0, sys.argv[1])
from fuota_encrypt import PLACEHOLDER
from fuota_key import Key
print(Key(int.from_bytes(PLACEHOLDER, "big")).private_pem(), end="")
END

# The other layouts have the same map with other sizes.
layout="$REPO_DIR/bootloader/flash-layout.dtsi"
if [[ $slot_kb != 2048 ]]; then
	slot1=$(printf '%x' $((0x40000 + slot_kb * 1024)))
	sed -e "s/<0x00040000 DT_SIZE_M(2)>/<0x00040000 DT_SIZE_K($slot_kb)>/" -e "s/<0x00240000 DT_SIZE_M(2)>/<0x$slot1 DT_SIZE_K($slot_kb)>/" \
		-e "s/partition@240000/partition@$slot1/" "$layout" > "$REPO_DIR/build/bootloader/$name.dtsi"
	layout="$REPO_DIR/build/bootloader/$name.dtsi"
	[[ $(grep -c "DT_SIZE_K($slot_kb)" "$layout") == 2 ]] || die "flash-layout.dtsi has changed"
fi

# MCUboot's official source, with our few changes to it in bootloader/patches/. In a copy, so that the official one stays clean.
source="$REPO_DIR/build/bootloader/source"
rm -rf "$source"; mkdir -p "$source"
git -C "$ws/bootloader/mcuboot" archive HEAD | tar x -C "$source"
shopt -s nullglob
for patch in "$REPO_DIR"/bootloader/patches/*.patch; do
	(cd "$source" && GIT_CEILING_DIRECTORIES="$(dirname "$source")" git apply "$patch") || die "$(basename "$patch") does not fit this MCUboot"
	echo "Patched MCUboot with $(basename "$patch")"
done

export ZEPHYR_TOOLCHAIN_VARIANT=zephyr
: "${ZEPHYR_SDK_INSTALL_DIR:=$HOME/zephyr-sdk-$ZEPHYR_SDK_VERSION}"
export ZEPHYR_SDK_INSTALL_DIR
out="$REPO_DIR/build/bootloader"
(cd "$ws" && PATH="$ws/.venv/bin:$PATH" west build -p always -b teensy41 --no-sysbuild \
	-d "$out/$name" "$source/boot/zephyr" -- \
	"-DEXTRA_CONF_FILE=$REPO_DIR/bootloader/mcuboot.conf$quiet" \
	"-DEXTRA_DTC_OVERLAY_FILE=$layout" \
	"-DEXTRA_ZEPHYR_MODULES=$REPO_DIR/bootloader/module" \
	"-DCONFIG_BOOT_SIGNATURE_KEY_FILE=\"$key\"" "-DCONFIG_BOOT_ENCRYPTION_KEY_FILE=\"$placeholder\"")
cp "$out/$name/zephyr/zephyr.hex" "$out/$name.hex"
echo "Built $out/$name.hex"
if [[ $name != mcuboot-console ]]; then
	if cmp -s "$out/$name.hex" "$REPO_DIR/prebuilt/$name.hex"; then
		echo "It is identical to prebuilt/$name.hex."
	else
		echo "It DIFFERS from prebuilt/$name.hex."
	fi
fi
