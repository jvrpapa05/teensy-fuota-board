---
icon: lucide/memory-stick
---

# What is where in flash

This is the **Standard** layout. [Tools > Flash layout](../guides/flash-layout.md) has two others, with other sizes for the slots and the files.

<div class="flash" role="img" aria-label="The Standard layout, drawn to scale. The table below has the sizes.">
  <div class="flash-bar">
    <span class="mcuboot" style="flex: 256" title="MCUboot, 256 KB"></span>
    <span class="sketch" style="flex: 2048"><b>Sketch</b> 2 MB</span>
    <span class="update" style="flex: 2048"><b>Update</b> 2 MB</span>
    <span class="tracegale" style="flex: 32" title="Tracegale, 32 KB"></span>
    <span class="files" style="flex: 3552"><b>Files</b> 3.5 MB</span>
    <span class="eeprom" style="flex: 256" title="EEPROM library, 252 KB"></span>
  </div>
  <p class="flash-key"><span class="mcuboot">MCUboot</span> <span class="sketch">Sketch</span> <span class="update">Update</span> <span class="tracegale">Tracegale</span> <span class="files">Files</span> <span class="eeprom">EEPROM</span></p>
</div>

| Address | Size | What | Erased by |
| --- | --- | --- | --- |
| `0x60000000` | 256 KB | MCUboot | Upload |
| `0x60040000` | 2 MB | slot0: the sketch that runs | Upload, updates |
| `0x60240000` | 2 MB | slot1: an update, or the version before | Upload, updates |
| `0x60440000` | 32 KB | Tracegale: the board's identity | Upload |
| `0x60448000` | 3.5 MB | Yours, for `LittleFS_Program` | Upload |
| `0x607C0000` | 252 KB | The `EEPROM` library | See below[^1] |

[^1]: Updates do not touch it. Do not count on it after an Upload.

## What the build reports

Every build ends with this, for your sketch:

``` text
FUOTA: flash, 8 MB
FUOTA:   MCUboot   0x60000000   256 KB  51 KB used, the bootloader
FUOTA:   slot0     0x60040000  2048 KB  83 KB used (4.2%), 1901 KB free: this sketch
FUOTA:   slot1     0x60240000  2048 KB  the next update, or the version before
FUOTA:   files     0x60440000  3584 KB  Tracegale 32 KB, LittleFS 3520 KB
FUOTA:   EEPROM    0x607C0000   252 KB  the EEPROM library
FUOTA: RAM
FUOTA:   RAM1      98 KB of 512 KB used: code 64 KB, variables 34 KB. 414 KB free for local variables
FUOTA:   RAM2      13 KB of 512 KB used: DMAMEM variables. 499 KB free for malloc and new
```

| | |
| --- | --- |
| **slot0** | A sketch can have 1984 KB. MCUboot needs the last 64 KB for itself |
| **RAM1** | Fast. Code is copied here in blocks of 32 KB; mark a function `FLASHMEM` to keep it out. What is free is for local variables, and a sketch that runs out of it crashes |
| **RAM2** | For `malloc`, `new` and `String`, and variables marked `DMAMEM` |

A build fails if the sketch does not fit, and warns if less than 16 KB of RAM1 is left.

!!! info "The most for your files"

    `LittleFS_Program` can have up to 3520 KB, or 5568 KB with **More files**. It refuses more, so it cannot reach the board's identity or the update.
