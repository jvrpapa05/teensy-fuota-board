---
icon: lucide/upload
---

# Your first upload

!!! warning "Upload erases the board"

    The old sketch goes, and so do files in flash. Updates do not do that.

<div class="steps" markdown>

1. Connect the Teensy, and choose **Tools > Board > Teensy with FUOTA > Teensy 4.1 (FUOTA)**.
2. Choose it under **Tools > Port**.
3. Open **File > Examples > 01.FUOTA > 1_Start_here > 02_serial_update**.
4. Press **Upload** (++ctrl+u++).

</div>

!!! success "It worked if"

    The LED changes every half second, and the Serial Monitor shows `firmware 1.0.0` every 2 seconds.

!!! danger "Back up your key now"

    The first Upload makes two files in your home folder: your signing key, `fuota-signing-key.pem`, and `fuota-encryption-key.pem`.
    The board takes only updates signed with your signing key. [Keep a copy of both](../guides/signing-key.md#looking-after-it): without the signing key, your boards take no more updates, only a new **Upload**.

??? failure "The upload does not start"

    Press the button on the Teensy once. More under [Troubleshooting](../reference/troubleshooting.md).

## The examples

| Under **Examples > 01.FUOTA** | |
| --- | --- |
| **1_Start_here** | **Build your product on one of these** |
| `01_blink` | The smallest sketch: no updates, only Upload |
| `02_serial_update` | Updates over USB serial |
| `03_tracegale_cellular` | [Cellular updates](../guides/tracegale.md) from a Tracegale server |
| `04_shared_modem` | The same, when [your own code uses the modem too](../guides/share-the-modem.md) |
| `05_metrics` | [Your own measurements](../guides/metrics.md) as charts in Tracegale |
| **2_Exercises_that_fail** | **Only for the [exercises](../exercises/index.md)**: they fail on purpose |
| **3_Board_specific** | **For one board, with its wiring** |
| `PTSA_MCB_Rev_AB` | Cellular updates on the [PTSA MCB](../hardware/ptsa-mcb.md), with its buttons, LEDs and screen |
| **4_Other_networks** | **Without the modem that the library knows** |
| `01_ethernet` | [The Teensy's own Ethernet](../hardware/ethernet.md) |
| `02_port_template` | [Your own modem or network](../hardware/porting.md), to fill in |
| `03_port_sim7600` | A finished port, to learn from |

## The sketch

``` cpp
#define FIRMWARE_VERSION "1.0.0" // (1)!
#include <FUOTA.h>
#include <FuotaSMP.h>

FuotaSMP smp(Serial); // (2)!

void loop() {
  smp.poll(); // (3)!

  if (millis() > 10000 && FUOTA.on_trial()) {
    FUOTA.confirm(); // (4)!
  }
}
```

1.  The version of this sketch. Raise it for every update, or write `"1.0"` and let [each build count](../guides/version.md).
2.  Takes updates through the COM port.
3.  Never waits, so your sketch keeps running. Call it often.
4.  "This version works, keep it." Without this, the old version comes back.

[Next: your first update](first-update.md){ .md-button .md-button--primary }
