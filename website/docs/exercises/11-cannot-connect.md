---
icon: lucide/unplug
---

# 11. An update that cannot connect

The sketch is fine, but it looks for a server that does not exist. This is what happens with a typing mistake in `tracegale.conf`.

--8<-- "includes/exercise-one-board.md"

<div class="steps" markdown>

1. Open your own sketch, the one that works on the board. Choose **File > Save As**, and give it another name.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

1. Choose **Sketch > Show Sketch Folder**, and open `tracegale.conf` with a text editor.

    ![The Sketch menu, with Show Sketch Folder marked](../assets/export/show-sketch-folder.png){ .shot width="600" }

1. Change only the name of the server:

    ``` text
    CONFIG_TRACEGALE_SERVER_HOST="wrong.invalid"
    ```

1. Raise `FIRMWARE_VERSION`, so that the board takes it for a newer version.

--8<-- "includes/exercise-roll-out.md"

</div>

!!! success "You see"

    The new version runs, and the Serial Monitor shows one failed check-in after the other. After 15 to 20 minutes your old version is back, and the web app shows the update
    as **reverted**.

??? question "Why does it take longer than in exercise 9?"

    This version is alive, and a network can be away for some minutes. So each try gives it more time, but not more than 15 minutes in all. After the last one, the 5 minutes of
    the watchdog begin.

??? question "Why not a wrong APN?"

    Many modems remember the APN that a sketch has set, also after a restart. Then the old version could not connect either, and that is no exercise any more. If your sketch
    sets the APN, let it do so at **every** start.

--8<-- "includes/exercise-three-times.md"
