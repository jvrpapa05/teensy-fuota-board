---
icon: lucide/upload
---

# Your first upload

!!! warning "Upload erases the board"

    The old sketch goes, and so do files in flash. Updates do not do that.

<div class="steps" markdown>

1. Connect the Teensy with the USB cable, and choose **Tools > Board > Teensy with FUOTA > Teensy 4.1 (FUOTA)**.

    ![The Tools menu, with Teensy 4.1 (FUOTA) marked](../assets/first/board.png){ .shot width="640" }

2. Under **Tools > Port**, choose the entry with **Teensy 4.1** in its name. On Windows it begins with a name such as `COM5`, on Linux as in
   the picture.

    ![The Tools menu with the entry Port open, and the Teensy marked](../assets/first/port.png){ .shot width="640" }

3. Open **File > Examples > 01.FUOTA > 1_Start_here > 02_serial_update**.

    ![The File menu, with the example 02_serial_update marked](../assets/first/example.png){ .shot width="640" }

4. Press **Upload** (++ctrl+u++).

    ![The button Upload is marked, the arrow at the top left](../assets/first/upload.png){ .shot width="640" }

5. Open the **Serial Monitor**, at the top right.

    ![The button of the Serial Monitor is marked, at the top right](../assets/first/serial-monitor.png){ .shot width="640" }

</div>

!!! success "It worked if"

    The LED changes every half second, and the Serial Monitor shows `firmware 1.0.0` every 2 seconds:

    ![The Serial Monitor with lines that say firmware 1.0.0](../assets/first/firmware-1.0.0.png){ .shot width="640" }

!!! danger "Back up your keys now"

    The first build makes two files in your home folder. The output says where they are:

    ![The output, with the lines about the two new keys marked](../assets/first/output.png){ .shot width="640" }

    The board takes only updates signed with your signing key. [Keep a copy of both](../guides/signing-key.md#looking-after-it): without the signing
    key, your boards take no more updates, only a new **Upload**.

??? question "Why is it red?"

    The IDE shows the messages of FUOTA in red. That is no error. A real one begins with `FUOTA error:`.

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
