---
icon: lucide/circle-check
---

# 1. An update that works

1. Open **File > Examples > 01.FUOTA > 1_Start_here > 02_serial_update**, save it as your own, and **Upload** it.

    ![The File menu, with the example 02_serial_update marked](../assets/first/example.png){ .shot width="640" }

2. Change `FIRMWARE_VERSION` to `"2.0.0"` and the number after `BLINK_MS` to `100`.

    ![The sketch, with the two changed values marked](../assets/update/change.png){ .shot width="640" }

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
