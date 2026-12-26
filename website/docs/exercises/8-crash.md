---
icon: lucide/bug
---

# 8. A crash report

You need a board with [Tracegale](../guides/tracegale.md) and a button.

1. Open **Examples > 01.FUOTA > 2_Exercises_that_fail > exercise_8_crash**, and choose **File > Save As**. Put your `tracegale.conf`
   into its folder, and your token into the tab `tracegale_token.h`.
2. Choose **Sketch > Export Compiled Binary**. The next two files are in the sketch's `build/fuota.avr.teensy41` folder.
3. In the web app, under **Symbol files**, upload `exercise_8_crash.ino.8.0.0.elf`.
4. Under **Updates**, upload `exercise_8_crash.ino.8.0.0.update.bin`, and roll it out.
5. When the board runs version 8.0.0, press the button 10 times.

!!! success "You see"

    The Serial Monitor counts the presses. At the 10th, the board stops, and restarts after 8 seconds. At its next check-in:

    ``` text
    ERR: restarted after a crash: access to a wrong address 0x00000000, in the code at 0x...
    Tracegale: sending the crash report
    Tracegale: the crash report is sent
    ```

    In the web app, under **Issues**, the crash is in `save_reading`, called by `check_button`, each with its file and line.

??? question "Why?"

    `last_reading` is a pointer that never got an address, so `save_reading` writes to address 0. The Teensy stops any access there.

??? question "It says: waiting for symbols"

    The `.elf` is of another build. Upload the one from the same export as the `.update.bin`.

Afterwards, send the board your own sketch with a version above 8.0.0.
