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

!!! warning "With Tracegale"

    The board's identity is kept in the first 8 KB at `0x60440000`. Do not give `LittleFS_Program` more than 3.4 MB.
