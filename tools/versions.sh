# Pinned versions, sourced by the scripts here. Change one only together with a test on a board.
ARDUINO_CLI_VERSION=1.6.0
TEENSY_CORE_VERSION=1.62.0
TEENSY_INDEX=https://www.pjrc.com/teensy/package_teensy_index.json
IMGTOOL_VERSION=2.4.0
SMPMGR_VERSION=0.20.3
# The official Python for Windows, "embeddable package", which goes into the board package.
PYTHON_VERSION=3.14.11
PYTHON_SHA256=52b9775fe08eb7344068fb2ea161482cd78fdccbbe921603271cd60aaaec5964

# Only for building MCUboot, whose revision this Zephyr revision names.
ZEPHYR_REV=b04994206c693adfa9d5e4f1276a05b9d038a303
ZEPHYR_MODULES="mcuboot hal_nxp cmsis cmsis_6 mbedtls tf-psa-crypto"
ZEPHYR_SDK_VERSION=1.0.1
WEST_VERSION=1.5.0

# Where people get our board: the list for the Boards Manager is in it, and the zips are its releases.
BOARD_REPOSITORY=https://github.com/jvrpapa05/teensy-fuota-board
DOCUMENTATION=https://jvrpapa05.github.io/teensy-fuota-board/

REPO_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
TOOLS_DIR="$REPO_DIR/.tools"
# Keep our Arduino install apart from any other on this machine.
export ARDUINO_DIRECTORIES_DATA="$TOOLS_DIR/arduino"
export ARDUINO_DIRECTORIES_DOWNLOADS="$TOOLS_DIR/arduino/staging"
export ARDUINO_DIRECTORIES_USER="$TOOLS_DIR/sketchbook"
export ARDUINO_BOARD_MANAGER_ADDITIONAL_URLS="$TEENSY_INDEX"
die() { echo "error: $*" >&2; exit 1; }
