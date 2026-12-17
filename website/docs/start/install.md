---
icon: lucide/download
---

# Install

You need a **Teensy 4.1**, a USB cable, and **Arduino IDE 2**.

## 1. Teensy support

1. Open **File > Preferences** (++ctrl+comma++). In **Additional boards manager URLs**, add:

    ``` text
    https://www.pjrc.com/teensy/package_teensy_index.json
    ```

2. Open **Tools > Board > Boards Manager**, search for **Teensy**, choose version **1.62.0**, and install it.

!!! warning "Do not update Teensy when the IDE offers it"

    Each FUOTA version is tested with one Teensy version, and builds only with that one. Update FUOTA first: if it needs a newer
    Teensy, the build says which.

## 2. The FUOTA board

1. Unzip `fuota-board-VERSION.zip`.
2. Copy its `hardware` folder into your Arduino folder:

    === ":fontawesome-brands-windows: Windows"

        ``` text
        C:\Users\YOU\Documents\Arduino\
        ```

    === ":fontawesome-brands-apple: macOS"

        ``` text
        ~/Documents/Arduino/
        ```

    === ":fontawesome-brands-linux: Linux"

        ``` text
        ~/Arduino/
        ```

3. Close **all** Arduino IDE windows and start it again. Otherwise the examples are missing from the menu.

!!! success "It worked if"

    **Tools > Board > Teensy with FUOTA** offers **Teensy 4.1 (FUOTA)**.

??? question "I had an earlier version"

    If **Teensy with FUOTA** is in the Boards Manager, remove it there. Replace an old `hardware/fuota` folder with the new
    one, and delete `libraries/FUOTA` if it is there: the library now
    comes with the board.

[Next: your first upload](first-upload.md){ .md-button .md-button--primary }
