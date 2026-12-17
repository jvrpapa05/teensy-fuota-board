---
icon: lucide/memory-stick
---

# What is where in flash

| Address | Size | What | Erased by |
| --- | --- | --- | --- |
| `0x60000000` | 256 KB | MCUboot | Upload |
| `0x60040000` | 2 MB | slot0: the sketch that runs | Upload, updates |
| `0x60240000` | 2 MB | slot1: an update, or the version before | Upload, updates |
| `0x60440000` | 3.5 MB | Yours, for `LittleFS_Program` | Upload |
| `0x607C0000` | 252 KB | The `EEPROM` library | See below[^1] |

[^1]: Updates do not touch it. Do not count on it after an Upload.

## What the build reports

Every build ends with this, for your sketch:

``` text
FUOTA: flash, 8 MB
FUOTA:   MCUboot   0x60000000   256 KB  51 KB used, the bootloader
FUOTA:   slot0     0x60040000  2048 KB  83 KB used (4.2%), 1901 KB free: this sketch
FUOTA:   slot1     0x60240000  2048 KB  the next update, or the version before
FUOTA:   files     0x60440000  3584 KB  LittleFS, and Tracegale's 8 KB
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

!!! warning "With Tracegale"

    The board's identity is kept in the first 8 KB at `0x60440000`. Do not give `LittleFS_Program` more than 3.4 MB.
