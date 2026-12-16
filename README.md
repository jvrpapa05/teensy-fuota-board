# Teensy 4.1 (FUOTA) for Arduino IDE

A board for Arduino IDE whose **Upload** puts [MCUboot](https://github.com/mcu-tools/mcuboot)
and your signed sketch on a Teensy 4.1 together. After that the sketch can be updated without
Upload, and a new version that does not work is rolled back.

## Install

1. **File > Preferences > Additional boards manager URLs**, add both:

   ```
   https://www.pjrc.com/teensy/package_teensy_index.json
   https://raw.githubusercontent.com/jvrpapa05/teensy-fuota-board/main/package_fuota_index.json
   ```
2. **Boards Manager**: install **Teensy**, then **Teensy with FUOTA**.
3. **Tools > Board > Teensy with FUOTA > Teensy 4.1 (FUOTA)**.
4. **File > Examples > 01.FUOTA > 02_serial_update**, then **Upload**. This erases the board.

If `Documents/Arduino/libraries/FUOTA` or `Documents/Arduino/hardware/fuota` exists from
before, delete it first.

## Use

```cpp
#define FUOTA_VERSION "1.0.0"
#include <FUOTA.h>
```

**Sketch > Export Compiled Binary** makes `YOURSKETCH.ino.update.bin`. Send it over USB with
`pip install smpmgr` and `smpmgr --port COM5 upgrade YOURSKETCH.ino.update.bin`.

**The default signing key is public: anyone can make updates for a board that has it.** For
products choose **Tools > Signing key > My own key**, back up the key it makes, and Upload
once before the board leaves your desk.

See [NOTICE](NOTICE) for what this is made from.
