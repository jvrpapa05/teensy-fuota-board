---
icon: lucide/arrow-up-1-0
---

# The version of your sketch

Write two numbers, and each build adds the third:

``` cpp
#define FIRMWARE_VERSION "3.4"
```

| You do | Version |
| --- | --- |
| The first **Verify**, **Upload** or **Export Compiled Binary** | 3.4.0 |
| Each one after that | 3.4.1, 3.4.2, ... |
| Change it to `"3.5"` | 3.5.0 |

The end of the build says which one it is: `FUOTA: firmware 3.4.2, signed`. A build that fails does not count.

!!! warning "Roll out the newest export"

    **Upload** builds again, so after an export of 3.4.5 it puts 3.4.6 on the board. That board refuses the older 3.4.5. Export
    again for the next update.

A crash report finds its `.elf` by the code, not by the version. If only the number changed, the one you uploaded still fits.

## The exported files

They are in the sketch's `build/fuota.avr.teensy41` folder. For a release, you need the two with the version in their names:

| File | For |
| --- | --- |
| `SKETCH.ino.3.4.2.update.bin` | The update |
| `SKETCH.ino.3.4.2.elf` | Looking up crashes, under **Symbol files** in Tracegale |

The files without a version are always of the last export.

The last two versions stay there, and older ones move into the folder `older`. Keep them as long as a board runs that version: a crash can only be
looked up with its own `.elf`.

## Where it counts

In `firmware_version.txt`, in the sketch's folder. Keep it with the sketch, and in Git if you use it: without it, the count starts
at 0 again. Two people who build the same sketch on two computers can get the same number, so make releases on one.

## Automatic builds

[GitHub](automatic-builds.md) adds the number of its run to the last one in `firmware_version.txt`.

## Your own number

With three numbers, such as `"3.4.2"`, it is always that version. Raise it yourself for every update.
