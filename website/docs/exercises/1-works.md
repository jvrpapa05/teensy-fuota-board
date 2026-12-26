---
icon: lucide/circle-check
---

# 1. An update that works

1. Open **Examples > 01.FUOTA > 1_Start_here > 02_serial_update**, save it as your own, and **Upload** it.
2. Change `FIRMWARE_VERSION` to `"2.0.0"` and the number after `BLINK_MS` to `100`.
3. [Send the update](index.md).

!!! success "You see"

    The LED blinks fast, and the Serial Monitor shows:

    ``` text
    firmware 2.0.0, with FUOTA 0.18.0, on trial
    confirmed: this version stays
    firmware 2.0.0, with FUOTA 0.18.0
    ```

    If you open it later than 10 seconds after the restart, only the last line is left.

??? question "Why “on trial”?"

    MCUboot keeps the old version until the new one calls `FUOTA.confirm()`. This sketch does so after 10 seconds. The next
    exercise leaves it out.
