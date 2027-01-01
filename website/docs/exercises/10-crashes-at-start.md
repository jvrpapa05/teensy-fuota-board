---
icon: lucide/bomb
---

# 10. An update that crashes at once

You need a board on which your own sketch with [Tracegale](../guides/tracegale.md) works.

--8<-- "includes/exercise-one-board.md"

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 2_Exercises_that_fail > exercise_10_crashes_at_start**.

    ![The File menu, with the example exercise_10_crashes_at_start marked](../assets/exercises/10.png){ .shot width="640" }

1. Choose **File > Save As**.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

--8<-- "includes/exercise-roll-out.md"

</div>

!!! success "You see"

    The LED goes on for some 8 seconds. Then your own version is back, much sooner than in exercise 9: the first restart is enough. The web app shows the update as
    **reverted**, and the crash under **Issues**, with its line in the sketch.

??? question "Why can the old version report the crash of the new one?"

    FUOTA keeps the crash in a part of the RAM that a restart leaves alone. Whichever version runs next sends it.

--8<-- "includes/exercise-three-times.md"
