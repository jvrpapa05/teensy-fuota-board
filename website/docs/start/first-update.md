---
icon: lucide/refresh-cw
---

# Your first update

Now a new version **without** the Upload button.

## Once: the tool

`smpmgr` sends updates through the Teensy's COM port, the one that the Serial Monitor uses. It needs [Python](https://www.python.org/downloads/) 3.11 or newer.

``` sh
pip install smpmgr
```

## Every time

<div class="steps" markdown>

1. Change the sketch: `FIRMWARE_VERSION` to `"2.0.0"`, and the number after `BLINK_MS` to `100`.

    ![The sketch, with the two changed values marked](../assets/update/change.png){ .shot width="640" }

2. Choose **Sketch > Export Compiled Binary**. Not Upload.

    ![The Sketch menu, with Export Compiled Binary marked](../assets/export/export-compiled-binary.png){ .shot width="600" }

3. **Close the Serial Monitor.** Only one program can use the port.

    ![The tab of the Serial Monitor, with the cross that closes it marked](../assets/update/close-monitor.png){ .shot width="600" }

4. Choose **Sketch > Show Sketch Folder**.

    ![The Sketch menu, with Show Sketch Folder marked](../assets/export/show-sketch-folder.png){ .shot width="600" }

5. Open `build`, then `fuota.avr.teensy41`. The update is the file that ends with `.update.bin`. The picture shows another sketch.

    ![The folder with the build, with the two files marked](../assets/export/two-files.png){ .shot width="640" }

6. Open a terminal in this folder. On Windows, click with the right mouse button on an empty place, and choose **Open in Terminal**.
7. Send the update, with your own port and file name:

    === ":fontawesome-brands-windows: Windows"

        ``` powershell
        smpmgr --port COM5 upgrade 02_serial_update.ino.2.0.0.update.bin
        ```

    === ":fontawesome-brands-apple: macOS"

        ``` sh
        smpmgr --port /dev/cu.usbmodem12345 upgrade 02_serial_update.ino.2.0.0.update.bin
        ```

    === ":fontawesome-brands-linux: Linux"

        ``` sh
        smpmgr --port /dev/ttyACM0 upgrade 02_serial_update.ino.2.0.0.update.bin
        ```

</div>

!!! success "It worked if"

    After some 5 seconds it ends with `Upgrade complete`:

    ![The terminal with the command, and Upgrade complete marked](../assets/update/upgrade-complete.png){ .shot width="640" }

    Some seconds later the LED blinks fast. Open the Serial Monitor again. It shows `firmware 2.0.0`:

    ![The Serial Monitor with lines that say firmware 2.0.0](../assets/update/firmware-2.0.0.png){ .shot width="640" }

    The pictures are from a simulated board, which is slower than a real one.

[Next: the exercises](../exercises/index.md){ .md-button .md-button--primary }
