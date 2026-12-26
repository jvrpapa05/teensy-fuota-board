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
2. Choose **Sketch > Export Compiled Binary**. Not Upload.

    ![The Sketch menu, with Export Compiled Binary marked](../assets/export/export-compiled-binary.png){ .shot width="600" }

3. **Close the Serial Monitor.** Only one program can use the port.
4. Choose **Sketch > Show Sketch Folder**, open `build/fuota.avr.teensy41`, and open a terminal there.
5. Send the update, with your own port and file name:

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

    It ends with `Upgrade complete`, and some seconds later the LED blinks fast. The Serial Monitor shows `firmware 2.0.0`.

[Next: the exercises](../exercises/index.md){ .md-button .md-button--primary }
