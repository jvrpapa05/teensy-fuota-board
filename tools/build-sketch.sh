#!/usr/bin/env bash
# Build an Arduino sketch so that MCUboot can start it, sign it, and make both files.
#
#   tools/build-sketch.sh SKETCH_DIR VERSION [arduino-cli compile options]
#
# SKETCH_DIR holds the .ino; libraries it needs beyond Teensyduino's go in with
# `--libraries DIR`. VERSION is like 1.0.0. Into build/<sketch>/:
#
#   first-install.hex   MCUboot and the sketch, for the first time over USB
#   update.bin          the signed sketch alone, for updates
#
# FUOTA_LAYOUT=files or sketch makes both for another flash layout, with the scripts of the board package.
#
# SIGNING_KEY names the private key (default keys/signing-key.pem), BOOTLOADER the
# MCUboot .hex (default prebuilt/mcuboot.hex).
set -euo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/versions.sh"

[[ $# -ge 2 ]] || { sed -n '2,14s/^# \{0,1\}//p' "$0"; exit 2; }
sketch="$(cd "$1" && pwd)" version=$2; shift 2
[[ $version =~ ^[0-9]+\.[0-9]+\.[0-9]+$ ]] || die "VERSION must be like 1.0.0"
key="${SIGNING_KEY:-$REPO_DIR/keys/signing-key.pem}"
boot="${BOOTLOADER:-$REPO_DIR/prebuilt/mcuboot.hex}"
[[ -f "$key" ]] || die "no signing key at $key"
[[ -f "$boot" ]] || die "no bootloader at $boot"

case "${FUOTA_LAYOUT:-standard}" in
standard) slot_kb=2048 ;;
files) slot_kb=1024 ;;
sketch) slot_kb=3824 ;;
*) die "there is no flash layout $FUOTA_LAYOUT" ;;
esac
name="$(basename "$sketch")"
out="$REPO_DIR/build/$name"
py="$TOOLS_DIR/venv/bin/python"
rm -rf "$out"; mkdir -p "$out"
sed -e "s/LENGTH = 1983K/LENGTH = $((slot_kb - 65))K/" -e "s/_flashimagelen = 0x440000;/_flashimagelen = $((0x40000 + slot_kb * 2048 + 32768));/" \
	"$REPO_DIR/arduino/linker/imxrt1062_t41_slot0.ld" > "$out/slot0.ld"
defines=$(sed -n 's/^teensy41\.build\.flags\.defs=//p' "$TOOLS_DIR"/arduino/packages/teensy/hardware/avr/*/boards.txt | head -1)

# The post-build hook opens the Teensy Loader, which would offer an image that cannot
# start by itself; leave it out.
"$TOOLS_DIR/bin/arduino-cli" compile --fqbn "teensy:avr:teensy41" \
	--library "$REPO_DIR/arduino/libraries/FUOTA" --library "$REPO_DIR/arduino/libraries/FUOTA_TLS" --build-path "$out/sketch" \
	--build-property "build.flags.ld=-Wl,--build-id=sha1,--gc-sections,--relax,--no-warn-rwx-segments \"-T$out/slot0.ld\"" \
	--build-property "recipe.hooks.postbuild.1.pattern=" \
	--build-property "build.flags.defs=$defines -DFUOTA_SLOT_KB=$slot_kb" \
	"$@" "$sketch"

elf="$out/sketch/$name.ino.elf"
objcopy="$(find "$ARDUINO_DIRECTORIES_DATA/packages/teensy/tools/teensy-compile" -name arm-none-eabi-objcopy -path '*/bin/*' | head -1)"
"$objcopy" -O binary --gap-fill 0xff "$elf" "$out/sketch.bin"
if [[ $slot_kb != 2048 ]]; then
	mkdir "$out/version"
	echo "#define FIRMWARE_VERSION \"$version\"" > "$out/version/version.ino"
	FUOTA_KEY=$key FUOTA_ENCRYPTION_KEY=$out/version/encryption-key.pem python3 -I "$REPO_DIR/arduino/board/tools/fuota.py" pack -elf "$elf" \
		-layout "$FUOTA_LAYOUT" -boot "$REPO_DIR/prebuilt/mcuboot-$FUOTA_LAYOUT.hex" -key own -sketch "$out/version" -name "$out/made" \
		-hex "$out/first-install.hex" -updates signed -encryptionkey use
	mv "$out/made.$version.update.bin" "$out/update.bin"
	exit
fi

"$TOOLS_DIR/venv/bin/imgtool" sign -k "$key" --version "$version" --align 1 \
	--header-size 0x400 --pad-header --slot-size 0x200000 \
	"$out/sketch.bin" "$out/update.bin"
"$py" "$REPO_DIR/tools/finish.py" "$elf" "$out/update.bin" "$boot" \
	"$REPO_DIR/keys/signing-key.pub.pem" "$out/first-install.hex"
echo
echo "  first time, over USB: $out/first-install.hex"
echo "  update:               $out/update.bin"
