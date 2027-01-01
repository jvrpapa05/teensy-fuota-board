---
icon: lucide/shield-alert
---

# 12. An update that freezes later

The most important one for boards that you cannot reach. This update works, and the board keeps it. The mistake shows only afterwards, so **the old version does not come back**.

--8<-- "includes/tracegale-needs.md"

--8<-- "includes/exercise-one-board.md"

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 2_Exercises_that_fail > exercise_12_freezes_later**. For a cellular modem, change `USE_ETHERNET` to `0`.

    ![The File menu, with the example exercise_12_freezes_later marked](../assets/exercises/12.png){ .shot width="640" }

1. Choose **File > Save As**. Until then it is only a temporary copy.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

--8<-- "includes/tracegale-get-token.md"

--8<-- "includes/tracegale-add-token.md"

--8<-- "includes/exercise-roll-out.md"

</div>

!!! success "You see"

    The board checks in with version 12.0.0, and 20 seconds later the LED stops. After a minute it starts again, checks in, and stops again. It would go on like this for ever.

    Now send your own sketch in the same way, with a version **above 12.0.0**. The board gets it at its next start, and is saved.

## What saves the board

Two things, and your own sketches need both:

| | Without it |
| --- | --- |
| **A watchdog** that your loop feeds | A frozen board stays frozen until somebody takes the power away |
| **A check-in early in `setup()`**, before your own code | The board restarts for ever, and never asks for a better version |

``` cpp
void setup() {
  watchdog_start();
  network_start();
  tracegale.check_in();                          // first
  if (tracegale.update_ready()) FUOTA.restart();
  // your own code comes here
}
```

Copy `watchdog_start()`, `watchdog_feed()` and the line with `TRACEGALE_WHILE_WAITING` from the exercise. A check-in can take minutes, so the watchdog has to be fed during it.

??? question "Does FUOTA not have a watchdog?"

    Only for the trial of an update. Once the version is confirmed, it is switched off, because only you know how long your sketch may be busy.

??? question "My board is on version 12 now"

    Updates only go up. Give your sketch a version above 12.0.0, or **Upload** it with the USB cable: then any number will do.
