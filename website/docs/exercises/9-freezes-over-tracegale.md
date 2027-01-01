---
icon: lucide/snowflake
---

# 9. A bad update from the server

Exercise 3 again, but now [Tracegale](../guides/tracegale.md) sends the update. You need a board on which your own sketch with Tracegale works.

--8<-- "includes/exercise-one-board.md"

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 2_Exercises_that_fail > exercise_3_freezes**. It stops at the very start, before it can check in.

    ![The File menu, with the example exercise_3_freezes marked](../assets/exercises/3.png){ .shot width="640" }

1. Choose **File > Save As**.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

--8<-- "includes/exercise-roll-out.md"

1. Wait until the LED stays on. Then wait 5 more minutes.

</div>

!!! success "You see"

    Your own version is back. At its next check-in, the Serial Monitor says `the new version did not work, so the old one is back`, and the web app shows the update as
    **reverted**.

--8<-- "includes/exercise-three-times.md"
