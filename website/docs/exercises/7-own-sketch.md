---
icon: lucide/code-xml
---

# 7. Your own sketch

Three additions, and the sketch you already have can be updated:

``` cpp hl_lines="1-3 5 8 10-12"
#define FIRMWARE_VERSION "1.0.0"
#include <FUOTA.h>
#include <FuotaSMP.h>

FuotaSMP smp(Serial);

void loop() {
  smp.poll();

  if (FUOTA.on_trial() && connectedToMyServer) { // (1)!
    FUOTA.confirm();
  }

  // ... your own code
}
```

1.  Confirm where your sketch **knows** that it does its job, not after some seconds as in the examples.

**Upload** it once, then repeat [exercise 1](1-works.md) and [exercise 2](2-never-confirms.md) with it.

## Take care of

Serial input
:   It belongs to `smp`. If your sketch reads commands from `Serial`, use another port for one of them. Printing is fine.

Long delays
:   They make `smpmgr` give up. Compare `millis()` instead, as the examples do.

Size
:   The sketch may use up to 1984 KB of flash, or more with another [flash layout](../guides/flash-layout.md).

Interrupts
:   While an update arrives, writing flash blocks them, for up to 0.4 s at a time.
