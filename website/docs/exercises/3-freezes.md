---
icon: lucide/snowflake
---

# 3. An update that freezes

1. Open **File > Examples > 01.FUOTA > 2_Exercises_that_fail > exercise_3_freezes** and
   [send it as an update](index.md).

    ![The File menu, with the example exercise_3_freezes marked](../assets/exercises/3.png){ .shot width="640" }

2. Wait 5 minutes.

!!! success "You see"

    The LED stays on and the Serial Monitor is silent. After 5 minutes `firmware 2.0.0` is back.

??? question "Why?"

    The watchdog is started before any code of the new version runs, so even a sketch that hangs at once is replaced.
