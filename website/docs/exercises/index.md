---
icon: lucide/graduation-cap
---

# Exercises

They show what happens when an update works, and when it does not. Do them in order, after
[your first update](../start/first-update.md). You need about 30 minutes, 10 of them waiting.

- [ ] [1. An update that works](1-works.md)
- [ ] [2. An update that never confirms](2-never-confirms.md)
- [ ] [3. An update that freezes](3-freezes.md)
- [ ] [4. An update from somebody else](4-wrong-key.md)
- [ ] [5. A power cut](5-power-cut.md)
- [ ] [6. The production key](6-production-key.md)
- [ ] [7. Your own sketch](7-own-sketch.md)

!!! info "What “send the update” always means"

    1. **Sketch > Export Compiled Binary**. If it is an example, **File > Save As** first.
    2. Close the Serial Monitor.
    3. In the sketch's `build/fuota.avr.teensy41` folder: `smpmgr --port COM5 upgrade SKETCH.ino.update.bin`
    4. After some seconds the board is back. Open the Serial Monitor again.

!!! warning "Do not use the Upload button for `2_Exercises_that_fail`"

    These two sketches fail on purpose. Upload erases the board, so there would be no old version to come back. Sent as an
    update, the old one waits next to it.

    If you did press Upload, nothing is damaged: Upload `02_serial_update` again, with the button on the Teensy if needed.

For exercises 1 to 5, **Tools > Signing key** stays on the development key.
