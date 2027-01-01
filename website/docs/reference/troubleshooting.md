---
icon: lucide/life-buoy
---

# FAQ and troubleshooting

??? failure "Upload does not find the board"

    Press the button on the Teensy once, with the Teensy Loader window open.

??? question "What runs on my computer?"

    Python scripts that you can read: **File > Preferences** shows the address of a folder; from there they are in
    `packages/fuota/hardware/avr/VERSION/tools`. They sign your sketch and join it with MCUboot. They use no network and start no
    other program, except when you [send an update to Tracegale](../guides/tracegale.md#from-the-ide): that uses the `curl` of your PC.

    On Windows the package brings Python itself, unchanged from [python.org](https://www.python.org/downloads/windows/), as
    `tools/python/python.exe`. Right-click it: **Properties > Digital Signatures** shows the Python Software Foundation.

??? failure "An Application Control policy has blocked this file"

    Windows blocks a program that it cannot trust. The message names it:

    - **`fuota.exe`:** update to FUOTA 0.13.0 or newer, which has no such file.
    - **`arm-none-eabi-gcc.exe`:** Teensy's own compiler. In Teensy 1.62.0 its digital signature is damaged. The normal
      **Teensy 4.1** board fails on that PC too.

    **On your own PC** it is Smart App Control. It allows no exceptions for single programs, only on or off:

    1. Open **Windows Security > App & browser control > Smart App Control settings**.
    2. Choose **Off**, and build again.

        ![Smart App Control in Windows Security, turned off](../assets/install/smart-app-control.png){ .shot width="640" }

    !!! warning "It protects the whole PC"

        While it is off, Windows no longer stops other programs that it does not trust. You can choose **On** again in the same
        place, but then the compiler is blocked again too. On an older Windows 11 it may stay off until Windows is installed again.

    **On a company's PC**, ask the administrator to allow the folder `AppData\Local\Arduino15\packages\teensy`.

    **To leave the PC as it is**, let [GitHub build](../guides/automatic-builds.md) the sketch.

??? failure "python3 is not found, on a Mac or Linux"

    The package uses the computer's own Python, 3.9 or newer. On a Mac, `xcode-select --install` in the Terminal installs it,
    or take it from [python.org](https://www.python.org/downloads/). On Linux, install `python3`. Then start the IDE again.

??? failure "The examples are not in the menu, or still the old ones after an update"

    1. Close **all** Arduino IDE windows and start it again. The IDE does not reload this menu when a board is installed or
       updated.
    2. Choose the **Teensy 4.1 (FUOTA)** board.
    3. Open **File > Examples**. **01.FUOTA** is the first one under "Examples for Teensy 4.1 (FUOTA)".

    A sketch that was already open is still your old copy. Open the example again.

??? failure "Teensy ... is installed, but this version of FUOTA was tested with 1.62.0"

    The Teensy package was updated. In **Tools > Board > Boards Manager**, search for **Teensy**, choose **1.62.0**, and press
    **Install**. Your sketches stay as they are.

??? failure "A sketch that worked before does not, and I did not change it"

    Compare the end of both builds. `built with Teensy` is always the same for one FUOTA version, but a library may have been updated:

    ``` text
    FUOTA: other libraries: Adafruit GFX Library 1.12.1, Adafruit SH110X 2.1.13
    ```

    **Tools > Manage Libraries** can install the older version again.

??? failure "The Boards Manager does not show the newest version"

    1. Press ++ctrl+shift+p++ (macOS: ++cmd+shift+p++), type **Update Package Index**, and press ++enter++. Closing **all**
       Arduino IDE windows and starting it again does the same.
    2. Search for **FUOTA** in the Boards Manager again.

    Still the old one? Close the IDE, delete only `package_fuota_index.json` from the folder below, and start the IDE again. It
    downloads a new list.

    | System | Folder |
    | --- | --- |
    | Windows | `%LOCALAPPDATA%\Arduino15` |
    | macOS | `~/Library/Arduino15` |
    | Linux | `~/.arduino15` |

    This is only for a board installed with the Boards Manager. If you copied the `hardware` folder, replace that folder as
    under [Install](../start/install.md).

??? question "Is this the official MCUboot?"
    Yes, with one fix. It is built from the commit `c38f7a10c14ae8b95c0296cd10320907c28e02c7` of [mcu-tools/mcuboot](https://github.com/mcu-tools/mcuboot).
    The fix is for [its issue 2991](https://github.com/mcu-tools/mcuboot/issues/2991), one line that is proposed there and not in MCUboot yet. You find it in
    [`bootloader/patches`](https://github.com/jvrpapa05/teensy-fuota-board/tree/main/bootloader/patches). Ours are also the settings, the flash layout, and a few
    instructions that run before MCUboot and reset a RAM setting of the chip. Upload then puts your public key in, so that the board takes only
    your updates.

??? question "Why can I not Upload the exercises that fail?"

    You send them as an update instead, so that the old version is there to come back. See
    [Exercises](../exercises/index.md).

??? failure "`smpmgr` cannot open the port"

    Close the Serial Monitor. Check the port under **Tools > Port**: its number can change.

    ![The Tools menu with the entry Port open, and the Teensy marked](../assets/first/port.png){ .shot width="640" }

??? failure "`smpmgr` is not recognized"

    Open a new terminal after `pip install smpmgr`. If it is still not found, Python's `Scripts` folder is not in `PATH`:
    install Python again with **Add to PATH** ticked.

??? failure "`smpmgr` gets no answer"

    The sketch must call `smp.poll()` often, without long delays, and must not read from the same port.

??? failure "The update arrived, but the old version is back"

    Either of these:

    - The update was signed with another key, such as on another PC. See [Your signing key](../guides/signing-key.md).
    - The new version did not confirm in time, or restarted before it did.

??? failure "`confirm this version first`"

    The running version is still on trial. Until it is confirmed, slot1 holds the version to go back to.

??? failure "The board does nothing at all"

    Press its button and **Upload** again. That always works over USB.
