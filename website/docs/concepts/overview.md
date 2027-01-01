---
icon: lucide/workflow
---

# How it works

Normally a Teensy starts your sketch directly. Here it starts [MCUboot](https://docs.mcuboot.com/) first, which starts your
sketch.

``` mermaid
flowchart LR
    M[MCUboot] --> Q{"An update, signed<br/>with the right key?"}
    Q -- no --> S[Start the sketch]
    Q -- yes --> W[Swap old and new]
    W --> T[Start the new one,<br/>on trial]
    T --> C{Confirmed?}
    C -- yes --> K[It stays]
    C -- no --> R[Swap back at the<br/>next restart]
```

Upload
:   The button in the IDE. The Teensy Loader writes MCUboot and the signed sketch over USB, and erases everything else.

Update
:   No button. The running sketch receives the new one, through its serial port or a modem, and puts it into slot1. MCUboot installs it at the next restart.

Nothing is installed half: both versions stay in flash until the new one is confirmed, and MCUboot continues after a power
cut.

!!! info "Official MCUboot"

    The bootloader is built from [MCUboot](https://github.com/mcu-tools/mcuboot)'s own source, with [one fix](../reference/troubleshooting.md), and works with its
    standard tools.
