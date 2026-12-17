---
icon: lucide/radio-tower
---

# Updates over 4G with Tracegale

The board asks your [Tracegale](https://jvrpapa05.github.io/tracegale-firmware/) server for updates, through a SIM7600.

!!! success "Tested on a board"

    With a SIM7600G (firmware `LE20B04SIM7600G`) on 4G and a real Tracegale server: 76 KB downloaded and installed in half a
    minute.

``` mermaid
sequenceDiagram
    participant B as Teensy
    participant T as Tracegale
    B->>T: I run 1.0.0
    T-->>B: There is an update
    B->>T: Give me the next piece
    T-->>B: 4 KB
    Note over B,T: and so on, until it is complete
    B->>B: Restart: MCUboot checks and installs
    B->>T: I run 2.0.0
    Note over B: Only now the new version is kept
    B->>T: Installed
```

## Once, for all boards

1. Set up [your production key](signing-key.md).
2. Register its **public** half in the web app, under **Updates > Signing keys**. To print it:

    ``` sh
    pip install imgtool
    imgtool getpub -k fuota-signing-key.pem -e pem
    ```

3. Under **Devices > Enrollment keys**, choose **New enrollment key**. Copy the token, and download `tracegale.conf`.

## The sketch

1. Open **Examples > 01.FUOTA > 1_Start_here > 03_tracegale_sim7600** and save it as your own.
2. Put two files into its folder, next to the `.ino`. **Sketch > Show Sketch Folder** opens it.

    | File | What is in it |
    | --- | --- |
    | `tracegale.conf` | As downloaded from the web app |
    | `tracegale-token.conf` | **You make this one**, see below. One line, with your token |

    The web app has no download for the second file. Make it with Notepad or any text editor:

    1. Copy the line `CONFIG_TRACEGALE_ENROLL_TOKEN="tge_..."` from the web app into an empty file. It is on the page that
       appears when you make the key, under **Give each device the token**.
    2. Save it in the sketch's folder as `tracegale-token.conf`. If Notepad makes it `tracegale-token.conf.txt`, that works too.

3. **Upload** it.

!!! success "It worked if"

    Within a minute the Serial Monitor shows `checked in: dev-...`, and the web app lists the board as `teensy-` and its
    serial number.

!!! danger "The token is a secret"

    It is in `tracegale-token.conf` and in every file you build from that sketch. Do not put them in Git or send them
    around. `tracegale.conf` has no secret.

## An update

1. Raise `FUOTA_VERSION`, and choose **Sketch > Export Compiled Binary**.
2. In the web app, under **Updates**, upload `SKETCH.ino.update.bin` with the hardware name `teensy41`.
3. Start a rollout.

Each board gets it at its next check-in. A download goes on where it was after a lost connection or a power cut. If the new version cannot reach the server, the old one is back after 15 to 20
minutes, or after 5 if the sketch hangs.

??? question "The board waits for approval again after an Upload"

    **Upload** erases the board, and with it its identity. Approve it in the web app, under **Devices > Waiting for
    approval**. An update does not do this.

??? question "Is it using my files?"

    Every build says so: `Tracegale server tracegale.example.com, from tracegale-token.conf and tracegale.conf.` The IDE
    does not show the two files as tabs.

??? question "My sketch has a `tracegale_conf.h` tab"

    That is how it was before version 0.4.0. It still works, and then the two files are not used. To change over, delete the
    tab.
