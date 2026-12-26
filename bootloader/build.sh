#!/usr/bin/env bash
# Build MCUboot into build/bootloader/mcuboot.hex, and say whether it is the same as the
# committed prebuilt/mcuboot.hex. Run tools/setup-zephyr.sh first.
#
#   bootloader/build.sh [--console]
#
#   --console   print what MCUboot does on pins 0/1 (into mcuboot-console.hex)
#
# ZEPHYR_WORKSPACE names another west workspace at the same revision to use instead.
# The key built in is the public one, keys/signing-key.pub.pem.
set -euo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/../tools/versions.sh"

name=mcuboot quiet=";$REPO_DIR/bootloader/quiet.conf"
case "${1:-}" in
'') ;;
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

export ZEPHYR_TOOLCHAIN_VARIANT=zephyr
: "${ZEPHYR_SDK_INSTALL_DIR:=$HOME/zephyr-sdk-$ZEPHYR_SDK_VERSION}"
export ZEPHYR_SDK_INSTALL_DIR
out="$REPO_DIR/build/bootloader"
(cd "$ws" && PATH="$ws/.venv/bin:$PATH" west build -p always -b teensy41 --no-sysbuild \
	-d "$out/$name" bootloader/mcuboot/boot/zephyr -- \
	"-DEXTRA_CONF_FILE=$REPO_DIR/bootloader/mcuboot.conf$quiet" \
	"-DEXTRA_DTC_OVERLAY_FILE=$REPO_DIR/bootloader/flash-layout.dtsi" \
	"-DEXTRA_ZEPHYR_MODULES=$REPO_DIR/bootloader/module" \
	"-DCONFIG_BOOT_SIGNATURE_KEY_FILE=\"$key\"" "-DCONFIG_BOOT_ENCRYPTION_KEY_FILE=\"$placeholder\"")
cp "$out/$name/zephyr/zephyr.hex" "$out/$name.hex"
echo "Built $out/$name.hex"
if [[ $name == mcuboot ]]; then
	if cmp -s "$out/mcuboot.hex" "$REPO_DIR/prebuilt/mcuboot.hex"; then
		echo "It is identical to prebuilt/mcuboot.hex."
	else
		echo "It DIFFERS from prebuilt/mcuboot.hex."
	fi
fi
