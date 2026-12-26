---
icon: lucide/download
description: Install FUOTA in the Arduino IDE's Boards Manager, step by step with pictures.
---

# Install

You need a **Teensy 4.1**, a USB cable, and **[Arduino IDE 2](https://www.arduino.cc/en/software)**.

!!! warning "Look at the title of the window"

    It must say **Arduino IDE 2**. If it says **Arduino 1.8**, as the one from the Microsoft Store can, you have the old IDE: this
    guide and our tests are for version 2.

## 1. Add the two addresses

<div class="steps wrap" markdown>

1. Open **File > Preferences** (++ctrl+comma++).

    ![The File menu, with Preferences marked](../assets/install/1-preferences.png){ .shot width="560" }

2. Paste this into **Additional boards manager URLs**. It is one line: two addresses with a comma between them.

    ``` text
    https://www.pjrc.com/teensy/package_teensy_index.json,https://raw.githubusercontent.com/jvrpapa05/teensy-fuota-board/main/package_fuota_index.json
    ```

    If there is something in the field already, keep it, and add a comma before this.

    ![The Preferences window, with the field for the addresses marked](../assets/install/2-addresses.png){ .shot width="640" }

3. Press **OK**. The IDE downloads both lists.

</div>

## 2. Install the two packages

<div class="steps" markdown>

1. Open the **Boards Manager**, the second symbol on the left, and search for **teensy**.

    ![The Boards Manager with both packages. The symbol and the search field are marked](../assets/install/3-boards-manager.png){ .shot width="600" }

2. Install **Teensy (for Arduino IDE 2.0.4 or later)**, version **1.62.0**. It has the compiler, so it takes a few minutes.
3. Install **Teensy with FUOTA**, the newest version. The IDE has already chosen it; the pictures show an older one.
4. Close **all** Arduino IDE windows and start it again. Otherwise the examples are missing from the menu.

</div>

!!! success "It worked if"

    Both say **installed**, and **Tools > Board > Teensy with FUOTA** offers **Teensy 4.1 (FUOTA)**.

    ![Both packages are installed](../assets/install/4-installed.png){ .shot width="640" }

!!! warning "Do not update Teensy when the IDE offers it"

    Each FUOTA version is tested with one Teensy version, and builds only with that one. Update FUOTA first: if it needs a newer
    Teensy, the build says which.

[Next: your first upload](first-upload.md){ .md-button .md-button--primary }

## If something is different

??? failure "Teensy with FUOTA is not in the list"

    1. Look at the addresses under **File > Preferences** again: one line, with a comma, and no space or line break inside.
    2. Press ++ctrl+shift+p++, type `update p`, and choose **Arduino: Update Package Index**.

        ![The IDE's search field with Arduino: Update Package Index](../assets/install/update-package-index.png){ .shot width="640" }

    3. Search for **teensy** again. If it is still missing, install it from the zip, as below.

??? question "Install from the zip, without the Boards Manager"

    Download `fuota-board-VERSION.zip` from the [Releases](https://github.com/jvrpapa05/teensy-fuota-board/releases) page, add only the first address above, install **Teensy 1.62.0**, and then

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

    3. Close **all** Arduino IDE windows and start it again.

??? question "I had an earlier version from a zip"

    Delete `hardware/fuota` from your Arduino folder before you install from the Boards Manager, and `libraries/FUOTA` if it is
    there: the library now comes with the board.

??? failure "An Application Control policy has blocked this file"

    Some Windows PCs, often a company's, block Teensy's compiler. The entry with the same name under
    [Troubleshooting](../reference/troubleshooting.md) says what you can do.
