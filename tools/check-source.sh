#!/usr/bin/env bash
# Show that what bootloader/build.sh compiles is the official source, plus the patches in bootloader/patches/. Run
# tools/setup-zephyr.sh first. Needs gh, logged in or with GH_TOKEN.
#
# A Git commit's name is a hash of all its files. So a clean checkout of a commit that is in
# the official main branch is the official source.
set -euo pipefail
. "$(dirname "${BASH_SOURCE[0]}")/versions.sh"
ws="${ZEPHYR_WORKSPACE:-$TOOLS_DIR/zephyrproject}"

unchanged() { # folder
	[[ -z $(git -C "$ws/$1" status --porcelain) ]] || die "$1 has been changed: $(git -C "$ws/$1" status --porcelain | head -5)"
}
official() { # folder repository
	local rev status
	rev=$(git -C "$ws/$1" rev-parse HEAD)
	unchanged "$1"
	status=$(gh api "repos/$2/compare/$rev...main" -q .status)
	[[ $status == ahead || $status == identical ]] || die "$2 does not have $rev in main ($status)"
	echo "| $2 | \`$rev\` | in its main branch |"
}

echo "| Source | Commit | |"
echo "| --- | --- | --- |"
official bootloader/mcuboot mcu-tools/mcuboot
official zephyr zephyrproject-rtos/zephyr
# The other modules are the ones that this Zephyr commit names.
cd "$ws"
# shellcheck disable=SC2086
.venv/bin/west list -f '{path} {url} {sha} {revision}' ${ZEPHYR_MODULES/mcuboot /} | while read -r path url sha revision; do
	[[ $sha == "$revision" ]] || die "$path is at $sha, but Zephyr names $revision"
	unchanged "$path"
	echo "| ${url#https://github.com/} | \`$sha\` | named by Zephyr, unchanged |"
done
# What bootloader/build.sh changes in a copy of it. Each file says why, and links to MCUboot's own discussion of it.
for patch in "$REPO_DIR"/bootloader/patches/*.patch; do
	echo "| our change to MCUboot | \`bootloader/patches/$(basename "$patch")\` | $(head -1 "$patch"): +$(grep -c '^+[^+]' "$patch") -$(grep -c '^-[^-]' "$patch") lines |"
done
