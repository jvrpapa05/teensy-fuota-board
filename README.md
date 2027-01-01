# Teensy 4.1 (FUOTA) for Arduino IDE

[![Release](https://github.com/jvrpapa05/teensy-fuota-board/actions/workflows/release.yml/badge.svg)](https://github.com/jvrpapa05/teensy-fuota-board/actions/workflows/release.yml)

A board for Arduino IDE whose **Upload** puts [MCUboot](https://github.com/mcu-tools/mcuboot)
and your signed sketch on a Teensy 4.1 together. After that the sketch can be updated without
Upload, over USB serial or a cellular network, and a new version that does not work is rolled back.

**[Documentation](https://jvrpapa05.github.io/teensy-fuota-board/)**

## Install

In Arduino IDE 2, paste this line into **File > Preferences > Additional boards manager URLs**:

```
https://www.pjrc.com/teensy/package_teensy_index.json,https://raw.githubusercontent.com/jvrpapa05/teensy-fuota-board/main/package_fuota_index.json
```

Then install **Teensy 1.62.0** and **Teensy with FUOTA** in the Boards Manager.
[With pictures](https://jvrpapa05.github.io/teensy-fuota-board/start/install/)

## Where the files come from

Nobody uploads the zips here by hand. [GitHub makes them](.github/workflows/release.yml) from
the source in this repository, for everybody to see under
[Actions](https://github.com/jvrpapa05/teensy-fuota-board/actions/workflows/release.yml):

1. It downloads MCUboot, checks that it is the official source, applies the fixes in `bootloader/patches/`, and builds
   one `mcuboot.hex` for each flash layout. Each must be the known one, byte for byte.
2. It puts the package together: those `mcuboot.hex` files, the library, the examples, and the Python
   scripts that sign your sketch. On Windows, Python itself comes from python.org.
3. It puts the zips on the [Releases](https://github.com/jvrpapa05/teensy-fuota-board/releases) page and adds the version to the list for the
   Boards Manager.

| Source | |
| --- | --- |
| `bootloader/` | Our settings for MCUboot, the flash layout, and a few instructions that run before it |
| `arduino/board/tools/` | The scripts that run on your PC |
| `arduino/libraries/FUOTA/`, `examples/` | The library and the examples |
| `tools/` | What the workflow runs. `tools/setup-zephyr.sh` and `bootloader/build.sh` build MCUboot on your own Linux PC |

From version 0.14.0, GitHub also signs a statement for each zip. With its command-line tool:

```sh
gh attestation verify fuota-VERSION.zip --repo jvrpapa05/teensy-fuota-board
```

## Documentation

**https://jvrpapa05.github.io/teensy-fuota-board/**

To read it without internet, open `docs/index.html` in `fuota-board-VERSION.zip`, from the
[Releases](https://github.com/jvrpapa05/teensy-fuota-board/releases) page.

## Bug reports and ideas

Are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md). We don't accept code.

## License

[PolyForm Noncommercial 1.0.0](LICENSE.md): use it, change it and share it for free, but not to
make money. Hobby projects, schools and government institutions are fine. For anything
commercial, write to [vince@innotech.ph](mailto:vince@innotech.ph) for a license.

Copyright 2026 [PHITES Embedded Research and Development on Engineering](https://innotech.ph). Some
parts belong to others and keep their own licenses: see [NOTICE](NOTICE).
