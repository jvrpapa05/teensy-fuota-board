---
icon: lucide/usb
---

# FuotaSMP

Takes updates through a serial port. `Serial` is the USB cable, which your PC shows as a COM port; `Serial1` and the others are
pins of the Teensy.

On the PC, use `smpmgr`. It speaks SMP, the standard protocol for MCUboot.

``` cpp
#include <FuotaSMP.h>
FuotaSMP smp(Serial);

void loop() {
  smp.poll(); // never waits
}
```

| With `smpmgr --port COM5` | |
| --- | --- |
| `upgrade FILE.update.bin` | Send an update and restart |
| `image state-read` | List the versions on the board |
| `image state-write --confirm` | Confirm the running version |
| `os echo hello` | See whether it answers |
| `os reset` | Restart |

!!! warning "No password"

    Whoever can reach the port can send an update, though only a correctly signed one is installed.
