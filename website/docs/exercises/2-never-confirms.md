---
icon: lucide/undo-2
---

# 2. An update that never confirms

1. Open **File > Examples > 01.FUOTA > 2_Exercises_that_fail > exercise_2_never_confirms** and
   [send it as an update](index.md).

    ![The File menu, with the example exercise_2_never_confirms marked](../assets/exercises/2.png){ .shot width="640" }

2. Watch the Serial Monitor for 5 minutes, or unplug the board and plug it in again.

!!! success "You see"

    `firmware 3.0.0` and `on trial`, with a slow LED. Then the board restarts by itself, and `firmware 2.0.0` is back.

??? question "Why?"

    Any restart before `FUOTA.confirm()` brings the old version back. A watchdog restarts the board after 5 minutes.

``` mermaid
flowchart LR
    A[New version starts<br/>on trial] --> B{"FUOTA.confirm()<br/>within 5 minutes?"}
    B -- yes --> C[It stays]
    B -- no --> D[The watchdog restarts the board]
    D --> E[The old version is back]
```
