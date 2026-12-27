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

### Or send it from the IDE { #from-the-ide }

One menu entry builds the sketch and sends both files to Tracegale. If you want, it starts the rollout too. No USB cable is needed.

<div class="steps" markdown>

1. In the web app, click your username at the top right, and create a token under **API tokens**. Use an account with the role **Operator**.
2. Paste it into the tab `tracegale_token.h`, and say who gets a rollout. If the lines are not there yet, add them:

    ``` cpp
    #define TRACEGALE_API_TOKEN "tg_..."
    #define TRACEGALE_ROLLOUT_COHORT ""  // all boards, or a cohort such as "test"
    ```

3. Under **Tools > Programmer**, choose one. This is only a setting, and sends nothing yet:

    | | |
    | --- | --- |
    | **Tracegale: upload** | Only uploads. You start the rollout in the web app, under **Updates** |
    | **Tracegale: upload and rollout** | Also starts the rollout, and ends your earlier ones to the same boards |

4. Click **Sketch > Upload Using Programmer**, each time that you want to send an update.

</div>

!!! success "It worked if"

    It ends with `FUOTA: done. Firmware 2.3.16 for teensy41 is on the server`, and with a rollout, also with `rollout started` and the number of
    boards. Each one gets the update at its next check-in.

| `TRACEGALE_ROLLOUT_COHORT` | Who gets the rollout |
| --- | --- |
| `""` | **All** boards of the project, as in the web app |
| `"test"` | Only the boards in the cohort `test`. You set a board's **Cohort** on its page in the web app |

The new rollout replaces the earlier ones for the same hardware and the same cohort, also a paused one. Boards that did not have that update yet get the
new one instead. Rollouts to another cohort go on.

!!! warning "Nobody asks you if you are sure"

    With **upload and rollout** and `""`, one click updates all your boards. Send it to a cohort of boards on your desk first. To stop a rollout, open it in the
    web app, under **Updates**, and choose **End rollout**. Boards that have installed the update keep it.

The normal **Upload** still goes over USB. The IDE remembers the choice under **Tools > Programmer** for each sketch. When you update FUOTA in the
Boards Manager, it can be reset: then choose it again.

!!! danger "This token can do what your account can"

    Whoever has it can upload updates and start rollouts. It is only in `tracegale_token.h`, never in the firmware. Empty it before you give
    the sketch to somebody. If it got out, revoke it on your account page.

??? failure "It says `who gets a rollout?`"

    The line with `TRACEGALE_ROLLOUT_COHORT` is missing in `tracegale_token.h`, or has a typing mistake. It has to be there for both choices,
    also if it is empty.

??? failure "It says `NO BOARD GETS IT YET`"

    The rollout has started, but no board matches it. Look at **Hardware** and **Cohort** on the board's page in the web app: the cohort must be written
    exactly like that in `tracegale_token.h`.

??? failure "It says `cannot reach https://...`"

    It uses the server name in `tracegale.conf`. If you open the web app at another address or port, add that to `tracegale_token.h`:

    ``` cpp
    #define TRACEGALE_WEB "https://tracegale.example.com:8444"
    ```

??? failure "It says `your account has more than one project`"

    Add the short name of this sketch's project to `tracegale_token.h`. It is on the same page of the web app as your
    API token: click your username.

    ``` cpp
    #define TRACEGALE_PROJECT "pumps"
    ```

??? failure "It says `did not answer like Tracegale`"

    Something in front of the server wants a login first, such as a proxy with its own sign-on. It must let `/api/v1/symbols`,
    `/api/v1/releases` and `/api/v1/rollouts` through.

??? question "Can Export Compiled Binary send it?"

    No. A build does not know if you chose Verify or Export, so each Verify would put another update on your server.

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
