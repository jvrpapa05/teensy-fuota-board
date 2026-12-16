---
icon: lucide/upload
---

# Your first upload

!!! warning "Upload erases the board"

    The old sketch goes, and so do files in flash. Updates do not do that.

1. Connect the Teensy, and choose **Tools > Board > Teensy with FUOTA > Teensy 4.1 (FUOTA)**.
2. Choose it under **Tools > Port**.
3. Open **File > Examples > 01.FUOTA > 02_serial_update**.
4. Press **Upload** (++ctrl+u++).

!!! success "It worked if"

    The LED changes every half second, and the Serial Monitor shows `version 1.0.0` every 2 seconds.

The output also says that the sketch was signed with the **development key**. That is fine for now, and
[exercise 6](../exercises/6-own-key.md) changes it.

??? failure "The upload does not start"

    Press the button on the Teensy once. More under [Troubleshooting](../reference/troubleshooting.md).

## The sketch

``` cpp
#define FUOTA_VERSION "1.0.0" // (1)!
#include <FUOTA.h>
#include <FuotaSMP.h>

FuotaSMP smp(Serial); // (2)!

void loop() {
  smp.poll(); // (3)!

  if (millis() > 10000 && FUOTA.onTrial()) {
    FUOTA.confirm(); // (4)!
  }
}
```

1.  The version of this sketch. Raise it for every update.
2.  Takes updates over USB.
3.  Never waits, so your sketch keeps running. Call it often.
4.  "This version works, keep it." Without this, the old version comes back.

[Next: your first update](first-update.md){ .md-button .md-button--primary }
