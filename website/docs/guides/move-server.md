---
icon: lucide/server
---

# Move boards to another server

Your boards check in at server A, and should go to server B. Nobody has to visit them.

| | Choose this if |
| --- | --- |
| [**1. The same address, a new machine**](#1-the-same-address-a-new-machine) | B takes the place of A, with all that A knows. The boards do not notice it |
| [**2. A separate server, with an update**](#2-a-separate-server-with-an-update) | B is a server of its own, with another address |

!!! danger "Do it while server A still works"

    Boards only listen to the server that they know. Once A is gone for good, only the first way is left, and only with a backup of A, its key, and the name of its
    address. Without those, each board needs a visit with a USB cable.

## 1. The same address, a new machine

<div class="steps" markdown>

1. On A, [make a backup](https://jvrpapa05.github.io/tracegale-firmware/reference/server/back-up/). You also need the key file of the backup.
2. On B, [restore it](https://jvrpapa05.github.io/tracegale-firmware/reference/server/restore/).
3. Let the name of A's address, such as `tracegale.example.com`, lead to B.
4. Watch the boards check in on B. Then switch A off.

</div>

Nothing changes in your sketches. This works only if `tracegale.conf` has a **name**, and not a number such as `192.168.1.10`.

## 2. A separate server, with an update

You send one last update from A, which has the address of B in it. The board installs it on trial, joins B, and only then keeps it. If B does not answer, the old
version is back after 15 to 20 minutes, and the board is on A again.

Your boards can have any older version of FUOTA. The sketch for the move needs **0.27.0 or newer**, and so does every one after it.

### Prepare server B

<div class="steps" markdown>

1. In B's web app, open **Devices > Enrollment keys**.

    ![The web app's page Devices, with Enrollment keys marked](../assets/web/devices-enroll.png){ .shot width="640" }

1. Choose **New key**. Let new boards be **added at once**. If they wait for approval, the board may go back to A before you approve it.

    ![A new enrollment key, with the choice between Are added at once and Wait for approval](../assets/web/enroll-key-new.png){ .shot width="640" }

1. Copy the **token**, and download B's **`tracegale.conf`**.

    ![The new key, with its token marked, and the button for tracegale.conf below it](../assets/web/enroll-key-created.png){ .shot width="640" }

1. [Register your signing key](tracegale.md#once-for-all-boards) on B too, so that the next updates can come from there.

</div>

### Make the update

<div class="steps" markdown>

1. Open your sketch. Choose **File > Save As**, and give it a new name. So you keep the one for A.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

1. Choose **Sketch > Show Sketch Folder**. Replace `tracegale.conf` by the one from B.

    ![The Sketch menu, with Show Sketch Folder marked](../assets/export/show-sketch-folder.png){ .shot width="600" }

1. In the tab `tracegale_board.h`, replace the token by the one from B.

    ![The tab tracegale_board.h, with the line of the enrollment token marked](../assets/tracegale/enroll-token.png){ .shot width="640" }

1. Raise `FIRMWARE_VERSION`, and choose **Sketch > Export Compiled Binary**. The output must name **B**: `Tracegale server ...`.

    ![The Sketch menu, with Export Compiled Binary marked](../assets/export/export-compiled-binary.png){ .shot width="600" }

</div>

### Send it from server A

**Upload Using Programmer** sends to the server in `tracegale.conf`, which is B now. So this one goes by hand.

<div class="steps" markdown>

1. In **A's** web app, put **one test board** into a cohort of its own, such as `move`. It is on the board's page, under **Settings**.

    ![A board's page in the web app, with its cohort marked](../assets/web/device-cohort.png){ .shot width="640" }

1. In **A's** web app, open **Updates > Upload a release**, and [upload the two files](tracegale.md#an-update).

    ![The web app's page for uploading a release, with the hardware marked](../assets/web/updates-upload.png){ .shot width="640" }

1. Choose **Roll out**, with the cohort `move`.

    ![The web app's page for starting a rollout](../assets/web/rollout-new.png){ .shot width="640" }

1. Wait until the board is in **B's** list of devices, with the same serial number. Then put some more boards into the cohort, and at last the rest.

</div>

!!! success "It worked if"

    The board is **Online** on B. With a USB cable, the Serial Monitor shows:

    ``` text
    Tracegale: checking in
    Tracegale: another server than before: joining b.example.com
    Tracegale: joining the server as teensy-18211780
    Tracegale: connected as dev-8f9a..., with firmware 2.0.0
    ```

### When all have moved

- **Compare the serial numbers** in the lists of A and B. A does not show who has moved: a board only goes silent there, with its old version.
- **Then switch A off**, and not before.
- **Revoke B's enrollment key**, because its token is in the update. Boards that have joined go on working.

??? question "What does the board take with it?"

    Its serial number, its key and your files. On B it is a new device: what it reported before stays on A.

??? question "What happens with a wrong address?"

    The new version cannot connect, so it is not confirmed. After 15 to 20 minutes the old one is back, with its identity on A, and A shows the update as
    **reverted**. The board tries the same update 3 times at most.

??? question "And a power cut during the move?"

    Nothing is lost. The board goes on where it was, or the old version comes back. Our tests cut the power at each step.

??? failure "The board is on A again"

    The Serial Monitor says why, before the board goes back:

    | It says | What to do |
    | --- | --- |
    | `waiting for approval in the web app` | B's enrollment key lets boards wait. Make a new key on B that adds them at once, and a new update with it |
    | `the token is missing in TRACEGALE_CONF` | Put B's token into `tracegale_board.h` |
    | `the server refused this device` | The enrollment key is revoked on B, or the board was deleted there |
    | `server name not found` | The address in B's `tracegale.conf` cannot be reached from the internet |

??? question "Can I move a board back?"

    Yes, in the same way, with A's `tracegale.conf` and token. A knows the board by its key, so it has its old history again.

??? question "Only the name of my server has changed"

    Build with the new name in `tracegale.conf`, and send it as an update while the old name still works. The board sees that it is the same server.
