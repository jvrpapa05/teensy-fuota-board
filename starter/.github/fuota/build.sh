#!/usr/bin/env bash
# What firmware.yml runs, on Linux x86-64. Into firmware/:
#   SKETCH-VERSION.update.bin   the signed update
#   SKETCH-VERSION.hex          MCUboot and the sketch, for a new board over USB
#   SKETCH-VERSION.elf          for looking up where a crash happened
#
# SKETCH              the sketch's folder
# LIBRARIES           names for the Library Manager, may be empty
# KEY                 own, or dev: the public development key
# FUOTA_SIGNING_KEY   for own: the contents of fuota-signing-key.pem
# UPDATES             encrypted, or signed
# FUOTA_ENCRYPTION_KEY  the contents of fuota-encryption-key.pem. For encrypted, and for the .hex of new boards
# TRACEGALE_TOKEN     with Tracegale: the enrollment token, tge_...
set -euo pipefail
die() { echo "::error::$*" >&2; exit 1; }
retry() { # for downloads
	local i
	for i in 1 2 3; do "$@" && return; sleep $((i * 5)); done
	die "This did not work, three times: $*"
}

CLI=1.6.0
CLI_SHA256=321ee249f44c78053234fec0f36101092bc6021bf24939e15e0cc2449c5ed250
TEENSY=1.62.0

repo=$PWD
name=$(basename "${SKETCH:?}")
[[ -f $SKETCH/$name.ino ]] || die "There is no $SKETCH/$name.ino. Set SKETCH in .github/workflows/firmware.yml."
shopt -s nullglob
boards=(.github/fuota/fuota-board-*.zip)
[[ ${#boards[@]} == 1 ]] || die "Put exactly one fuota-board-VERSION.zip into .github/fuota/."

# Outside the repository, and gone afterwards.
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
export ARDUINO_DIRECTORIES_DATA="$work/data" ARDUINO_DIRECTORIES_DOWNLOADS="$work/staging" ARDUINO_DIRECTORIES_USER="$work/user"
export ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS=https://www.pjrc.com/teensy/package_teensy_index.json
mkdir -p "$work/user"

if [[ ${KEY:-own} == own ]]; then
	[[ -n ${FUOTA_SIGNING_KEY:-} ]] || die "The secret FUOTA_SIGNING_KEY is missing. See .github/fuota/README.md."
	export FUOTA_KEY="$work/key.pem"
	(umask 077; printf '%s\n' "$FUOTA_SIGNING_KEY" > "$FUOTA_KEY")
fi
unset FUOTA_SIGNING_KEY
encryption_key=${FUOTA_ENCRYPTION_KEY:-}
export FUOTA_ENCRYPTION_KEY="$work/encryption-key.pem"
[[ -z $encryption_key ]] || (umask 077; printf '%s\n' "$encryption_key" > "$FUOTA_ENCRYPTION_KEY")
[[ -n $encryption_key || ${UPDATES:-encrypted} == signed || ${KEY:-own} == dev ]] || die "The secret FUOTA_ENCRYPTION_KEY is missing. Add it, or set UPDATES: signed in firmware.yml. See .github/fuota/README.md."
unset encryption_key

# A copy, so that nothing secret is left in the repository's folder.
cp -r "$SKETCH" "$work/$name"
if [[ -n ${TRACEGALE_TOKEN:-} ]]; then
	printf 'CONFIG_TRACEGALE_ENROLL_TOKEN="%s"\n' "${TRACEGALE_TOKEN//[[:space:]]/}" > "$work/$name/tracegale-token.conf"
fi
unset TRACEGALE_TOKEN

echo "::group::Arduino and Teensy"
tarball=arduino-cli_${CLI}_Linux_64bit.tar.gz
curl -fsSL --retry 3 -o "$work/$tarball" "https://github.com/arduino/arduino-cli/releases/download/v$CLI/$tarball"
echo "$CLI_SHA256  $work/$tarball" | sha256sum -c -
tar xzf "$work/$tarball" -C "$work" arduino-cli
cli="$work/arduino-cli"
retry "$cli" core update-index
retry "$cli" core install "teensy:avr@$TEENSY"
unzip -q "${boards[0]}" 'hardware/*' -d "$work/user"
read -ra libraries <<< "${LIBRARIES:-}"
[[ ${#libraries[@]} == 0 ]] || retry "$cli" lib install "${libraries[@]}"
echo "::endgroup::"

more=()
[[ ! -d libraries ]] || more=(--libraries "$repo/libraries")
CI=true "$cli" compile --fqbn "fuota:avr:teensy41:fuotaupdates=${UPDATES:-encrypted}" --build-property "build.fuota.key=${KEY:-own}" --build-path "$work/build" "${more[@]}" "$work/$name"

# SKETCH.ino.VERSION.update.bin
updates=("$work/build/$name.ino."*.update.bin)
[[ ${#updates[@]} == 1 ]] || die "The build made no update. Is fuota-board-*.zip 0.12.0 or newer?"
version=${updates[0]##*"/$name.ino."}
version=${version%.update.bin}
rm -rf firmware; mkdir firmware
cp "${updates[0]}" "firmware/$name-$version.update.bin"
cp "$work/build/$name.ino.hex" "firmware/$name-$version.hex"
cp "$work/build/$name.ino.elf" "firmware/$name-$version.elf"
echo "Version $version:"; ls -l firmware
