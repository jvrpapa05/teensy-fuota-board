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
- [ ] [6. Back up your key](6-back-up-your-key.md)
- [ ] [7. Your own sketch](7-own-sketch.md)
- [ ] [8. A crash report](8-crash.md), with Tracegale and a button

With an update that Tracegale sends, for when you have your own sketch on a board:

- [ ] [9. A bad update from the server](9-freezes-over-tracegale.md)
- [ ] [10. An update that crashes at once](10-crashes-at-start.md)
- [ ] [11. An update that cannot connect](11-cannot-connect.md)
- [ ] [12. An update that freezes later](12-freezes-later.md): what every board far away needs

!!! info "What “send the update” always means"

    1. If it is an example, choose **File > Save As** first.

        ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

    2. **Sketch > Export Compiled Binary**.

        ![The Sketch menu, with Export Compiled Binary marked](../assets/export/export-compiled-binary.png){ .shot width="600" }

    3. Close the Serial Monitor.

        ![The tab of the Serial Monitor, with the cross that closes it marked](../assets/update/close-monitor.png){ .shot width="600" }

    4. In the sketch's `build/fuota.avr.teensy41` folder: `smpmgr --port COM5 upgrade SKETCH.ino.VERSION.update.bin`

        ![The folder with the build, with the two files marked](../assets/export/two-files.png){ .shot width="640" }

        ![The terminal with the command, and Upgrade complete marked](../assets/update/upgrade-complete.png){ .shot width="640" }

    5. After some seconds the board is back. Open the Serial Monitor again.

        ![The button of the Serial Monitor is marked, at the top right](../assets/first/serial-monitor.png){ .shot width="640" }

!!! warning "Do not use the Upload button for `2_Exercises_that_fail`"

    Exercises 2 and 3 fail on purpose. Upload erases the board, so there would be no old version to come back. Sent as an
    update, the old one waits next to it.

    If you did press Upload, nothing is damaged: Upload `02_serial_update` again, with the button on the Teensy if needed.
