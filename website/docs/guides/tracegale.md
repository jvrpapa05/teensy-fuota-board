---
icon: lucide/radio-tower
---

# Cellular updates with Tracegale

The board asks your [Tracegale](https://jvrpapa05.github.io/tracegale-firmware/) server for updates, through a cellular modem.
[Which ones work, and Ethernet](../hardware/index.md#what-works)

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

1. Back up [your signing key](signing-key.md).
2. Register its **public** half in the web app, under **Updates > Signing keys**. To see it, choose **Tools > Signing key >
   Show public key**, and press **Verify**. Copy these 4 lines from the output:

    ``` text
    -----BEGIN PUBLIC KEY-----
    ...
    ...
    -----END PUBLIC KEY-----
    ```

3. Under **Devices > Enrollment keys**, choose **New enrollment key**. Copy the token, and download `tracegale.conf`.

## The sketch

1. Open **Examples > 01.FUOTA > 1_Start_here > 03_tracegale_cellular**, and choose **File > Save As**. Until then it is
   only a temporary copy.
2. Put `tracegale.conf` into its folder, next to the `.ino`. **Sketch > Show Sketch Folder** opens it.
3. In the tab `tracegale_token.h`, paste the token between the quotes:

    ``` cpp
    #define TRACEGALE_ENROLL_TOKEN "tge_..."
    ```

4. **Upload** it.

!!! success "It worked if"

    Within a minute the Serial Monitor shows `Tracegale: connected as dev-...`, and the web app lists the board as `teensy-` and its
    serial number.

!!! danger "The token is a secret"

    It is in `tracegale_token.h` and in every file you build from that sketch. Do not put them in Git or send them
    around. `tracegale.conf` has no secret.

??? question "Can I put my sketch in Git?"

    Yes. The first build puts a `.gitignore` next to your sketch, which keeps out the token, your keys and the `build` folder.
    `tracegale.conf` and `firmware_version.txt` belong in Git.

    If you have a `.gitignore` already, it is not changed. Make sure that it has these lines:

    ``` text
    tracegale_token.h
    *.pem
    build/
    ```

    A token that is in Git already stays in its history. Then make a new enrollment key in the web app, paste its token into your
    sketch, and revoke the old key. Boards that have joined already go on working.

??? question "My sketch has no tab `tracegale_token.h`"

    Make it with the **...** button at the right of the tabs, **New Tab**, and put the line above into it. A file
    `tracegale-token.conf` with the line `CONFIG_TRACEGALE_ENROLL_TOKEN="tge_..."` works as well.

## An update

<div class="steps" markdown>

1. Choose **Sketch > Export Compiled Binary**. Not Upload.

    ![The Sketch menu, with Export Compiled Binary marked](../assets/export/export-compiled-binary.png){ .shot width="600" }

2. Choose **Sketch > Show Sketch Folder**, and open `build`, then `fuota.avr.teensy41`. You need the two files with the version
   in their names:

    ![The folder with the build, with the two files marked](../assets/export/two-files.png){ .shot width="640" }

    | | |
    | --- | --- |
    | `...update.bin` | The update for your boards |
    | `...elf` | Only for the server: it finds the line where a board crashed |

3. In the web app, under **Updates**, upload the `.update.bin` with the hardware name `teensy41`. Under **Symbol files**, upload
   the `.elf`.
4. Start a rollout.

</div>

Each board gets it at its next check-in, and the Serial Monitor shows
[the progress](../reference/tracegale.md#messages). A download goes on where it was after a lost connection or a power cut. If the new version cannot reach the server, the old one is back after 15 to 20
minutes, or after 5 if the sketch hangs.

??? question "The board waits for approval again after an Upload"

    **Upload** erases the board, and with it its identity. Approve it in the web app, under **Devices > Waiting for
    approval**. An update does not do this.

??? question "Is it using my files?"

    Every build says which server it uses, `Tracegale server tracegale.example.com`, and also if the token is missing. The IDE shows
    `tracegale_token.h` as a tab, but not `tracegale.conf`.

??? question "My sketch has a `tracegale_conf.h` tab"

    That is how it was before version 0.4.0. It still works, and then the two files are not used. To change over, delete the
    tab.
