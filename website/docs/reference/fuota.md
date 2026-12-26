---
icon: lucide/library
---

# FUOTA

`#include <FUOTA.h>` makes the object `FUOTA`. It puts updates into flash, whatever way they arrive.

The version
:   `#define FIRMWARE_VERSION "1.2"` in the sketch, and [each build counts up](../guides/version.md) the third number. `"1.2.3"` is exactly that
    version. Without it, the version is 1.0.0.

## Every sketch

| | |
| --- | --- |
| `FUOTA.firmware_version()` | The version of your sketch, such as `"1.2.3"` |
| `FUOTA.library_version()` | The version of FUOTA itself, such as `"0.18.0"` |
| `FUOTA.on_trial()` | `true` until this version is confirmed |
| `FUOTA.confirm()` | Keep this version |
| `FUOTA.restart()` | Restart the board, and install an update that is ready |
| `FUOTA.pending()` | `true` if an update will be installed by a restart |
| `FUOTA.available()` | `true` if MCUboot started the sketch, so that updates can work |
| `FUOTA.error()` | Why the last call failed |

## Receiving an update yourself

For a way of your own, such as an SD card. `FuotaSMP` and `FuotaTracegale` do this for you.

``` cpp
bool ok = FUOTA.begin(size); // (1)!
while (ok && moreData()) {
  ok = FUOTA.write(data, length); // (2)!
}
if (ok && FUOTA.finish()) { // (3)!
  FUOTA.restart();
} else {
  Serial.println(FUOTA.error());
}
```

1.  The size of the `.update.bin` file.
2.  Its next bytes, any number of them. Interrupts are off while flash is written, so have the sender wait for an answer
    after each piece.
3.  MCUboot checks the signature at the restart.
