---
icon: lucide/layout-panel-left
description: Give the sketch or the files more of the 8 MB of flash, with Tools > Flash layout.
---

# Flash layout

**Tools > Flash layout** divides the 8 MB of flash between your sketch and your files:

<div class="flash" role="img" aria-label="The three layouts, drawn to scale. The table below has the sizes.">
  <p>Standard</p>
  <div class="flash-bar">
    <span class="mcuboot" style="flex: 256" title="MCUboot, 256 KB"></span>
    <span class="sketch" style="flex: 2048"><b>Sketch</b> 2 MB</span>
    <span class="update" style="flex: 2048"><b>Update</b> 2 MB</span>
    <span class="tracegale" style="flex: 32" title="Tracegale, 32 KB"></span>
    <span class="files" style="flex: 3552"><b>Files</b> 3.5 MB</span>
    <span class="eeprom" style="flex: 256" title="EEPROM library, 252 KB"></span>
  </div>
  <p>More files</p>
  <div class="flash-bar">
    <span class="mcuboot" style="flex: 256" title="MCUboot, 256 KB"></span>
    <span class="sketch" style="flex: 1024"><b>Sketch</b> 1 MB</span>
    <span class="update" style="flex: 1024"><b>Update</b> 1 MB</span>
    <span class="tracegale" style="flex: 32" title="Tracegale, 32 KB"></span>
    <span class="files" style="flex: 5600"><b>Files</b> 5.5 MB</span>
    <span class="eeprom" style="flex: 256" title="EEPROM library, 252 KB"></span>
  </div>
  <p>Largest sketch</p>
  <div class="flash-bar">
    <span class="mcuboot" style="flex: 256" title="MCUboot, 256 KB"></span>
    <span class="sketch" style="flex: 3824"><b>Sketch</b> 3.7 MB</span>
    <span class="update" style="flex: 3824"><b>Update</b> 3.7 MB</span>
    <span class="tracegale" style="flex: 32" title="Tracegale, 32 KB"></span>
    <span class="eeprom" style="flex: 256" title="EEPROM library, 252 KB"></span>
  </div>
  <p class="flash-key"><span class="mcuboot">MCUboot</span> <span class="sketch">Sketch</span> <span class="update">Update</span> <span class="tracegale">Tracegale</span> <span class="files">Files</span> <span class="eeprom">EEPROM</span></p>
</div>

| Choice | Sketch | Update | Files (LittleFS) | For |
| --- | --- | --- | --- | --- |
| **Standard** | 2 MB | 2 MB | 3.5 MB | Almost everybody |
| **More files** | 1 MB | 1 MB | 5.5 MB | A small sketch that stores a lot |
| **Largest sketch** | 3.7 MB | 3.7 MB | None | A big sketch, with its files on an SD card or without files |

The update always has as much room as the sketch, because the board keeps the old version until the new one works. An SD card and the
`EEPROM` library work with every choice.

## Change it

<div class="steps" markdown>

1. Copy the files you need off the board. The next step erases them.
2. Choose the layout under **Tools > Flash layout**.

    ![The Tools menu, with the three flash layouts](../assets/tools/flash-layout.png){ .shot width="640" }

3. Press **Upload** with the USB cable connected.

    ![The button Upload is marked, the arrow at the top left](../assets/first/upload.png){ .shot width="640" }

4. With Tracegale: approve the board again in the web app, under **Devices > To approve**.

    ![A board that waits, with the button Approve](../assets/web/device-waiting.png){ .shot width="640" }


</div>

!!! warning "An update cannot change the layout"

    Only an **Upload** over USB can. Leave the menu on the same choice for all updates of a board, and check it after you have
    updated FUOTA: the IDE can reset it to Standard then. If you forget, nothing breaks: the board
    refuses the update and says `the update is for another flash layout than this board has`.

??? question "I have boards with different layouts"

    Each layout has its own **Hardware** name in Tracegale, so that no board is offered the wrong update:

    | Layout | Hardware |
    | --- | --- |
    | Standard | `teensy41` |
    | More files | `teensy41-more-files` |
    | Largest sketch | `teensy41-largest-sketch` |

    Export the sketch once for each layout that you use, and upload each file with its hardware name.

??? failure "The build says `the sketch is too large`"

    Look first at what takes the room: pictures, sounds and fonts can go on an SD card. Or choose **Largest sketch**.

??? failure "The build says `this flash layout has no room for files`"

    The sketch uses `LittleFS_Program`, and **Largest sketch** has no room for it. Choose another layout, or use the `SD` library.
