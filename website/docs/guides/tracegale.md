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

## What you need

--8<-- "includes/tracegale-needs.md"

## Once, for all boards

<div class="steps" markdown>

1. Back up [your signing key](signing-key.md).
1. Choose **Tools > Signing key > Show public key**.

    ![The Tools menu, with Show public key marked](../assets/tracegale/signing-key.png){ .shot width="640" }

1. Press **Verify**, and copy the 4 lines of the public key from the output, from `BEGIN` to `END`.

    ![The output, with the 4 lines of the public key marked](../assets/tracegale/public-key.png){ .shot width="640" }

1. In the web app, open **Updates > Keys and tokens**, and choose **Manage** beside **Signing keys**. Enter a name, paste the 4 lines, and choose
   **Register key**. From now on, the server takes only updates that you have signed.

    ![The web app's page Signing keys, with the field for the public key marked](../assets/web/signing-keys.png){ .shot width="640" }

--8<-- "includes/tracegale-get-token.md"

</div>

## The sketch

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 1_Start_here > 03_tracegale_cellular**.

    ![The File menu, with the example 03_tracegale_cellular marked](../assets/tracegale/example.png){ .shot width="640" }

1. Choose **File > Save As**. Until then it is only a temporary copy.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

--8<-- "includes/tracegale-add-token.md"

--8<-- "includes/tracegale-upload.md"

</div>

!!! success "It worked if"

    Within a minute the Serial Monitor shows `Tracegale: connected as dev-...`, and the web app lists the board as `teensy-` and its
    serial number.

!!! danger "The token is a secret"

    It is in `tracegale_board.h` and in every file you build from that sketch. Do not put them in Git or send them
    around. `tracegale.conf` has no secret.

??? question "Can I put my sketch in Git?"

    Yes. The first build puts a `.gitignore` next to your sketch, which keeps out the token, your keys and the `build` folder.
    `tracegale.conf` and `firmware_version.txt` belong in Git.

    If you have a `.gitignore` already, it is not changed. Make sure that it has these lines:

    ``` text
    tracegale_board.h
    tracegale_upload.h
    *.pem
    build/
    ```

    A token that is in Git already stays in its history. Then make a new enrollment key in the web app, paste its token into your
    sketch, and revoke the old key. Boards that have joined already go on working.

??? question "My sketch has a tab `tracegale_token.h` instead"

    It is from before 0.26.0, when both tokens were in one tab. It goes on working, so you do not have to change anything.

    To change it anyway, make the two new tabs with the **...** button at the right of the tabs, **New Tab**. Put `TRACEGALE_ENROLL_TOKEN` into `tracegale_board.h`, and all
    other lines into `tracegale_upload.h`. Then delete the old tab, and add both names to your `.gitignore`.

??? question "Which token is which?"

    | | For | Begins with | In the board? |
    | --- | --- | --- | --- |
    | **Enrollment token**, in `tracegale_board.h` | The **board**, which joins your project with it | `tge_` | Yes |
    | **API token**, in `tracegale_upload.h` | Your **PC**, which sends updates with it | `tg_` | Never |

    If you mix them up, the build says so.

## An update

The easiest way is [from the IDE](#from-the-ide), with one click. By hand it is like this:

<div class="steps" markdown>

1. Choose **Sketch > Export Compiled Binary**. Not Upload.

    ![The Sketch menu, with Export Compiled Binary marked](../assets/export/export-compiled-binary.png){ .shot width="600" }

1. Choose **Sketch > Show Sketch Folder**, and open `build`, then `fuota.avr.teensy41`. You need the two files with the version
   in their names:

    ![The folder with the build, with the two files marked](../assets/export/two-files.png){ .shot width="640" }

    | | |
    | --- | --- |
    | `...update.bin` | The update for your boards |
    | `...elf` | Only for the server: it finds the line where a board crashed |

1. In the web app, open **Updates > Upload a release**. Choose the `.update.bin` as **Signed image** and the `.elf` as **Symbol file**, choose the
   **Hardware** `teensy41`, and choose **Upload**.

    ![The web app's page for uploading a release, with the hardware marked](../assets/web/updates-upload.png){ .shot width="640" }

1. Choose **Roll out** beside the release. Leave **Cohort** empty for all boards, and choose **Start rollout**.

    ![The web app's page for starting a rollout](../assets/web/rollout-new.png){ .shot width="640" }

</div>

### Or send it from the IDE { #from-the-ide }

One menu entry builds the sketch and sends both files to Tracegale. If you want, it starts the rollout too. No USB cable is needed.

<div class="steps" markdown>

--8<-- "includes/tracegale-send.md"

</div>

!!! success "It worked if"

    It ends with `done`, and with a rollout, also with `rollout started` and the number of boards. Each one gets the update at its next check-in.

    ![The output, with the lines about the finished upload and the rollout marked](../assets/tracegale/rollout-started.png){ .shot width="640" }

| `TRACEGALE_ROLLOUT_COHORT` | Who gets the rollout |
| --- | --- |
| `""` | **All** boards of the project, as in the web app |
| `"test"` | Only the boards in the cohort `test` |

You put a board into a cohort on its page in the web app, under **Settings**:

![A board's page in the web app, with its cohort marked](../assets/web/device-cohort.png){ .shot width="640" }


The new rollout replaces the earlier ones for the same hardware and the same cohort, also a paused one. Boards that did not have that update yet get the
new one instead. Rollouts to another cohort go on.

!!! warning "Nobody asks you if you are sure"

    With **upload and rollout** and `""`, one click updates all your boards. Send it to a cohort of boards on your desk first. To stop a rollout, open it in the
    web app, under **Updates**, and choose **End rollout…**. Boards that have installed the update keep it.

The normal **Upload** still goes over USB. The IDE remembers the choice under **Tools > Programmer** for each sketch. When you update FUOTA in the
Boards Manager, it can be reset: then choose it again.

!!! danger "Keep this token secret"

    Whoever has it can upload updates and start rollouts. It is only in `tracegale_upload.h`, never in the firmware. Empty it before you give
    the sketch to somebody. If it got out, revoke it on your account page.

??? failure "It says `who gets a rollout?`"

    The line with `TRACEGALE_ROLLOUT_COHORT` is missing in `tracegale_upload.h`, or has a typing mistake. It has to be there for both choices,
    also if it is empty.

??? failure "It says `NO BOARD GETS IT YET`"

    The rollout has started, but no board matches it. Look at **Hardware** and **Cohort** on the board's page in the web app: the cohort must be written
    exactly like that in `tracegale_upload.h`.

??? failure "It says `this API token may not do that`"

    You choose what a token may do when you make it, and cannot change it later. Make a new one, with **Read and write** for **Crashes** and for **Updates**.

??? failure "It says `the server does not know this API token`"

    It may have ended: a token lasts 30 days, 90 days or a year. Your account page shows which are active. Make a new one, and put it into `tracegale_upload.h`.

??? failure "It says `cannot reach https://...`"

    It uses the server name in `tracegale.conf`. If you open the web app at another address or port, add that to `tracegale_upload.h`:

    ``` cpp
    #define TRACEGALE_WEB "https://tracegale.example.com:8444"
    ```

??? failure "It says `your account has more than one project`"

    Add the short name of this sketch's project to `tracegale_upload.h`. It is on the same page of the web app as your
    API token, under **Your projects**:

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

    **Upload** erases the board, and with it its identity. Approve it in the web app, under **Devices > To
    approve**. An update does not do this.

??? question "Is it using my files?"

    Every build says which server it uses, `Tracegale server tracegale.example.com`, and also if the token is missing. The IDE shows
    `tracegale_board.h` and `tracegale_upload.h` as tabs, but not `tracegale.conf`.

??? question "My sketch has a `tracegale_conf.h` tab"

    That is how it was before version 0.4.0. It still works, and then the two files are not used. To change over, delete the
    tab.
