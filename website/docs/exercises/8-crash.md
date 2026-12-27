---
icon: lucide/bug
---

# 8. A crash report

You need a board with [Tracegale](../guides/tracegale.md) and a button.

--8<-- "includes/tracegale-needs.md"

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 2_Exercises_that_fail > exercise_8_crash**.

    ![The File menu, with the example exercise_8_crash marked](../assets/exercises/8.png){ .shot width="640" }

1. Choose **File > Save As**. Until then it is only a temporary copy.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

--8<-- "includes/tracegale-get-token.md"

--8<-- "includes/tracegale-add-token.md"

1. Choose **Sketch > Export Compiled Binary**. The next two files are in the sketch's `build/fuota.avr.teensy41` folder.

    ![The Sketch menu, with Export Compiled Binary marked](../assets/export/export-compiled-binary.png){ .shot width="600" }

1. In the web app, open **Updates > Upload a release**. Choose `exercise_8_crash.ino.8.0.0.update.bin` as **Signed image**,
   `exercise_8_crash.ino.8.0.0.elf` as **Symbol file**, and the hardware `teensy41`. Then choose **Upload**.

    ![The web app's page for uploading a release, with the hardware marked](../assets/web/updates-upload.png){ .shot width="640" }

1. Choose **Roll out** beside the release, and **Start rollout**.

    ![The web app's page for starting a rollout](../assets/web/rollout-new.png){ .shot width="640" }

1. When the board runs version 8.0.0, press the button 10 times.

</div>

!!! success "You see"

    The Serial Monitor counts the presses. At the 10th, the board stops, and restarts after 8 seconds. At its next check-in:

    ``` text
    ERR: fuota: restarted after a crash: access to a wrong address 0x00000000, in the code at 0x...
    Tracegale: sending the crash report
    Tracegale: the crash report is sent
    ```

    In the web app, under **Issues**, the crash is in `save_reading`, called by `check_button`, each with its file and line.

??? question "Why?"

    `last_reading` is a pointer that never got an address, so `save_reading` writes to address 0. The Teensy stops any access there.

??? question "It says: waiting for symbols"

    The `.elf` is of another build. Upload the one from the same export as the `.update.bin`.

Afterwards, send the board your own sketch with a version above 8.0.0.
