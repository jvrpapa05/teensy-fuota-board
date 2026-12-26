#!/usr/bin/env bash
# Put together the Arduino board package "Teensy 4.1 (FUOTA)".
#
#   tools/build-package.sh [--board-only]
#
# BOOTLOADER names another MCUboot .hex than prebuilt/mcuboot.hex.
#
# Into build/package/:
#   hardware/fuota/avr/    to copy into Documents/Arduino/, or
#   fuota-board-VERSION.zip, the same with docs/, and starter/ for a GitHub repository
#   site/                  for Boards Manager: its list, and the zip for the release
#
# --board-only makes just hardware/, and needs no access to the release repository.
set -euo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/versions.sh"

version=$(sed -n 's/^version=//p' "$REPO_DIR/arduino/libraries/FUOTA/library.properties")
src="$REPO_DIR/arduino/board"
out="$REPO_DIR/build/package"
to="$out/hardware/fuota/avr"
teensy="$TOOLS_DIR/arduino/packages/teensy/hardware/avr/$TEENSY_CORE_VERSION"
python="$TOOLS_DIR/python-$PYTHON_VERSION-windows"
[[ -d $python ]] || die "no Python for Windows; run tools/setup.sh"
grep -qx "TEENSY=$TEENSY_CORE_VERSION" "$REPO_DIR/starter/.github/fuota/build.sh" || die "starter/ uses another Teensy version"
rm -rf "$out"; mkdir -p "$to/keys" "$to/libraries" "$to/tools" "$to/linker"

sed -e "s/@VERSION@/$version/" -e "s/@TEENSY@/$TEENSY_CORE_VERSION/" "$src/platform.txt" > "$to/platform.txt"
cp "$src/keys/development-key.pem" "$to/keys/"
cp "${BOOTLOADER:-$REPO_DIR/prebuilt/mcuboot.hex}" "$to/mcuboot.hex"
cp "$REPO_DIR/arduino/linker/imxrt1062_t41_slot0.ld" "$to/linker/"
cp -r "$REPO_DIR"/arduino/libraries/FUOTA{,_TLS} "$to/libraries/"
sed -i "s/^version=.*/version=$version/" "$to/libraries/FUOTA_TLS/library.properties"
sed -i "s/^#define FUOTA_LIBRARY_VERSION .*/#define FUOTA_LIBRARY_VERSION \"$version\"/" "$to/libraries/FUOTA/src/FUOTA.h"
grep -q "LIBRARY_VERSION \"$version\"" "$to/libraries/FUOTA/src/FUOTA.h" || die "FUOTA.h does not have the version"
mkdir "$to/libraries/FUOTA/examples"
cp -r "$REPO_DIR"/examples/* "$to/libraries/FUOTA/examples/"

# Teensy's own entry for the 4.1 with all its menus; only the core, the linker script and
# the key menu are ours.
{
	echo "# Made by tools/build-package.sh from the boards.txt of Teensyduino $TEENSY_CORE_VERSION."
	echo "menu.fuotakey=Signing key"
	echo "menu.fuotaencryptionkey=Encryption key"
	echo "menu.fuotaupdates=Updates"
	grep '^menu\.' "$teensy/boards.txt"
	grep '^teensy41\.' "$teensy/boards.txt" |
		sed -e 's/^teensy41\.name=.*/teensy41.name=Teensy 4.1 (FUOTA)/' \
		    -e 's/^teensy41\.build\.core=teensy4$/teensy41.build.core=teensy:teensy4/' \
		    -e 's/^teensy41\.upload\.tool\(.*\)=teensyloader$/teensy41.upload.tool\1=teensy:teensyloader/' \
		    -e 's/"-T{build.core.path}\/imxrt1062_t41.ld"/"-T{runtime.platform.path}\/linker\/imxrt1062_t41_slot0.ld"/' \
		    -e 's/^teensy41\.build\.flags\.ld=-Wl,/&--build-id=sha1,/' \
		    -e 's/^teensy41\.build\.flags\.cpp=/&"-I{build.path}\/fuota" /'
	# The development key is not in the menu, only for automatic tests:
	# --build-property build.fuota.key=dev
	echo "teensy41.menu.fuotakey.own=Hide public key"
	echo "teensy41.menu.fuotakey.own.build.fuota.key=own"
	echo "teensy41.menu.fuotakey.show=Show public key"
	echo "teensy41.menu.fuotakey.show.build.fuota.key=show"
	echo "teensy41.menu.fuotaupdates.signed=Signed"
	echo "teensy41.menu.fuotaupdates.signed.build.fuota.updates=signed"
	echo "teensy41.menu.fuotaupdates.encrypted=Signed and encrypted"
	echo "teensy41.menu.fuotaupdates.encrypted.build.fuota.updates=encrypted"
	echo "teensy41.menu.fuotaencryptionkey.use=Use mine"
	echo "teensy41.menu.fuotaencryptionkey.use.build.fuota.encryptionkey=use"
	echo "teensy41.menu.fuotaencryptionkey.create=Create one"
	echo "teensy41.menu.fuotaencryptionkey.create.build.fuota.encryptionkey=create"
} > "$to/boards.txt"
for want in 'core=teensy:teensy4' 'imxrt1062_t41_slot0.ld' 'tool=teensy:teensyloader' 'flags.cpp="-I{build.path}/fuota"'; do
	grep -q "$want" "$to/boards.txt" || die "Teensy's boards.txt has changed: no $want"
done

cp "$src"/tools/*.py "$to/tools/"
# Python as python.org made it, but only the files that the scripts need: the interpreter, the
# standard library, and Microsoft's runtime.
mkdir "$to/tools/python"
name="python$(cut -d. -f1,2 <<< "$PYTHON_VERSION" | tr -d .)"
for f in python.exe "$name.dll" "$name.zip" "$name._pth" vcruntime140.dll vcruntime140_1.dll LICENSE.txt; do
	cp "$python/$f" "$to/tools/python/"
done
chmod 644 "$to"/tools/*.py "$to"/tools/python/*

cp "$src"/public/{NOTICE,LICENSE.md} "$to/"
[[ ${1:-} != --board-only ]] || { echo "Made $out/hardware"; exit; }
"$REPO_DIR/tools/docs-site.sh"
rm -rf "$out/zip"; mkdir "$out/zip"
cp -r "$out/hardware" "$out/zip/"
cp -r "$REPO_DIR/build/docs/offline" "$out/zip/docs"
cp -r "$REPO_DIR/starter" "$out/zip/starter"
(cd "$out" && python3 -c "import shutil; shutil.make_archive('fuota-board-$version', 'zip', 'zip')")
echo "Made $out/fuota-board-$version.zip"
# The released index, which the new version is added to: without it, Boards Manager would
# offer only this one. It is here in the release repository; elsewhere it comes through gh,
# because that repository may be private.
mkdir -p "$out/site"
if [[ -f $REPO_DIR/package_fuota_index.json ]]; then
	cp "$REPO_DIR/package_fuota_index.json" "$out/site/"
else
	gh api -H "Accept: application/vnd.github.raw" repos/jvrpapa05/teensy-fuota-board/contents/package_fuota_index.json \
		> "$out/site/package_fuota_index.json" || die "can't get the released package_fuota_index.json (gh auth?)"
fi
python3 "$REPO_DIR/tools/board-index.py" "$to" "$version" "$BOARD_REPOSITORY" "$DOCUMENTATION" "$out/site"
cp "$src"/public/* "$out/site/"
