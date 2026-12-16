---
icon: lucide/usb
---

# FuotaSMP

Takes updates from MCUboot's standard tools, over USB or a UART.

``` cpp
#include <FuotaSMP.h>
FuotaSMP smp(Serial); // or Serial1, ...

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
