---
icon: lucide/history
description: What changed in each version of the board package.
---

# What's new

To get a new version, open **Tools > Board > Boards Manager** in the Arduino IDE, search for **FUOTA**, and press **Update**. Boards in the
field get it with their next update, except where it says **needs an Upload**.

## 0.27.0 – 2 January 2027

- **New: [move your boards to another Tracegale server](guides/move-server.md) with an update.** The board joins the new server while the update is on trial, and keeps
  what it needs for the old one. If the new server does not answer, the old version comes back, and the board is where it was. It works for boards with any older version.
- **New: [Tracegale over HTTPS](reference/tracegale.md#https-or-mqtt)**, for networks that block the port of MQTT. One line: `TRACEGALE_TRANSPORT(TRACEGALE_HTTPS);`. It works with
  cellular modems, Ethernet, Wi-Fi and your own ports. Without the line, all is as before.
- **New: [your own web or MQTT server](guides/own-server.md) next to Tracegale.** Four examples in `5_Your_own_server`: HTTP and MQTT, over Ethernet and with a cellular modem. Free test pages show in your browser what arrives.
- **New: `FuotaTlsClient`**, a secure connection for your own code over Ethernet or Wi-Fi. It works with libraries that take an Arduino `Client`, and next to Tracegale's.
- **New: four exercises with a bad update that Tracegale sends.** It [freezes at the start](exercises/9-freezes-over-tracegale.md),
  [crashes at once](exercises/10-crashes-at-start.md), [cannot connect](exercises/11-cannot-connect.md), or [freezes only later](exercises/12-freezes-later.md). Three times the old
  version comes back by itself. The fourth shows what your own sketch needs, so that a board far away never gets lost: a watchdog, and an early check-in.
- If a proxy or another server answers in place of Tracegale, the Serial Monitor says so, for example `the server answered with HTTP 502`.
- With Ethernet, a sketch gets some 7 KB larger, because most public servers have RSA certificates. Tracegale's own connection is as strict as before.

## 0.26.1 – 2 January 2027

- **Important fix in the bootloader. Each board needs an Upload over USB to get it,** because an update does not change the bootloader.
- What could happen: the power is cut while an update is installed, in the moment when its last piece is moved. The new version then ran, but the board could
  **not go back** to the old one any more. With a good update you would not notice. A bad one would stay, and the board would need a USB cable.
- We found it with updates that are not larger than the version on the board, encrypted or not.
- It is [issue 2991](https://github.com/mcu-tools/mcuboot/issues/2991) of MCUboot. We use the fix that is proposed there, and have cut the power at the same 79 places with
  the old and the new bootloader in our simulator. With the old one, the way back was lost 13 times. With the new one, never.
- With Tracegale, the board joins again after that Upload, as a known board with a new key. So **approve it** in the web app, under **Devices > To approve**.
- **Can't get to a board with a cable?** It goes on working and takes updates as before. Until you can, try each update on a board at your desk first. Updates that are 40 KB **larger** than
  the version on the board never had the fault in our tests.

## 0.26.0 – 1 January 2027

- **Each token has its own tab now.** [`tracegale_board.h`](guides/tracegale.md#the-sketch) has the enrollment token, which goes into the board. `tracegale_upload.h` has the API token
  and who gets a rollout, which only your PC uses. If you mix up the two tokens, the build says so.
- Your sketches with `tracegale_token.h` go on working. You don't have to change them.
- If a sketch is in Git and its `.gitignore` does not know the file with a token, the build now warns you.

## 0.25.0 – 28 December 2026

- **The settings of Tracegale have a new form. Please change your sketches:** `TRACEGALE_INTERVAL_SECONDS(600);` at the top of the sketch, in place of
  `tracegale.interval_seconds = 600;` in `setup()`. [All seven are like this](reference/tracegale.md#settings). The build shows each old line, and what to write instead.
- **New: [change a setting while the sketch runs](reference/tracegale.md#settings),** such as `tracegale.set_interval_seconds(3600);`. A new
  interval counts at once. Before, it did only after the next check-in.
- Sketches without Tracegale need no change.
- Newer Tracegale servers ask [what an API token may do](guides/tracegale.md#from-the-ide): choose **Read and write** for **Crashes** and **Updates**. If yours may
  not, or has ended, **Upload Using Programmer** now says so. Tokens that you have already go on working.

## 0.24.1 – 28 December 2026

- **More examples write their messages as `LOG_...` lines:** `04_shared_modem`, `05_metrics`, and all of `01_ethernet`. The web app now shows a warning
  when a ping gets no answer, and when the network cable was missing. What repeats all the time, such as the temperature, only shows on the Serial Monitor.
- Your own sketches need no change.

## 0.24.0 – 28 December 2026

- **New: [a name for each tab in the logs](guides/logs-and-crashes.md#a-name-for-each-tab).** With `LOG_MODULE_REGISTER(sensor);` in a tab, the web app
  shows `sensor` under **Module**. Before, everything was `sketch`. It is written as in Zephyr.
- **[A level for each tab](guides/logs-and-crashes.md#what-is-shown-and-sent):** `LOG_MODULE_REGISTER(sensor, LOG_LEVEL_DBG);` also sends the `LOG_DBG` lines of
  that tab. With `LOG_LEVEL_WRN`, the tab only shows and sends warnings and errors.
- The `LOG_` lines now also work in `.c` tabs.
- FUOTA's own messages have a name too: `fuota`, and `tls` for the secure connection.
- You don't have to change your sketches. Tabs without the new line are still called `sketch`.

## 0.23.0 – 27 December 2026

- **Tracegale: upload and rollout** now ends your earlier rollouts to the same boards. Before, they stayed in the web app's list as **Overtaken**, and
  it looked as if you had uploaded twice. Rollouts to another cohort, or for other hardware, go on.
- It also says how many boards get the update, and warns if there is none, for example after a typing mistake in the cohort.
- Pressing **Verify** while an update is being sent can no longer disturb it.

## 0.22.1 – 27 December 2026

- Fixed: **Tracegale: upload and rollout** uploaded the update, but then stopped with `no rollout was started`.

## 0.22.0 – 27 December 2026

- **New: [the IDE can start the rollout too](guides/tracegale.md#from-the-ide).** Under **Tools > Programmer**, choose **Tracegale: upload** or
  **Tracegale: upload and rollout**. The first one was called **Tracegale server**.
- **Upload Using Programmer needs one new line** in `tracegale_token.h`, for both choices: `#define TRACEGALE_ROLLOUT_COHORT ""`. Empty means that a
  rollout goes to all boards, as in the web app. Or write the name of a cohort. If you have more than one project in Tracegale, it now also says how to choose one.
- **Updates are now encrypted, unless you choose otherwise.** [Only your own boards can read them](guides/encrypted-updates.md). To have it as before, choose
  **Tools > Updates > Signed**.
- **Did you start with a version before 0.16.0?** Then the build can stop with `no encryption key`, because your boards do not have one yet.
  [What to do](guides/encrypted-updates.md#what-you-have-to-do).
- Older sketches keep the choice they had. Look at **Tools > Updates** once in each of them.
- The [automatic builds](guides/automatic-builds.md) of new repositories encrypt too. Yours stay as they are.

## 0.21.0 – 27 December 2026

- **New: [send an update to Tracegale from the IDE](guides/tracegale.md#from-the-ide).** Choose **Tools > Programmer > Tracegale server** once. Then
  **Sketch > Upload Using Programmer** builds the sketch and sends the update and its `.elf` to the server. You start the rollout in the web app.

## 0.20.0 – 27 December 2026

- **A tidy build folder.** Only the last two exports stay in `build/fuota.avr.teensy41`. Older ones move into
  [the folder `older`](guides/version.md#the-exported-files).
- **Your token stays out of Git.** The first build of a sketch makes a [`.gitignore`](guides/tracegale.md#the-sketch), if there is none.
- **Your sketches go on working.** From 0.18.0 on, no name changes without the old one still working. Before each new version, we build
  the examples of all versions since then with it.

## 0.19.0 – 27 December 2026

- **New:** [Tools > Flash layout](guides/flash-layout.md). Give your files 5.5 MB, or your sketch 3.7 MB. **Standard** is as before, so you don't have
  to do anything.
- A sketch that is too large now gets a clear message, and says if another layout has room for it.
- `LittleFS_Program` can no longer write over the board's identity by accident. It can have up to 3520 KB in the Standard layout.

## 0.18.0 – 26 December 2026

- **New names. Please change your sketches:** `FUOTA_VERSION` is now `FIRMWARE_VERSION`, because it's your firmware's version, not FUOTA's. All functions
  and settings are written like `check_in()` and `interval_seconds`, which were `checkIn()` and `intervalSeconds`. The build tells you what to change.
- The file that counts your builds is now `firmware_version.txt`. Rename `fuota_version.txt`, or the third number starts at 0 again.
- **New:** [see which versions are in a sketch](reference/tracegale.md#versions): `FUOTA.firmware_version()` is your sketch's,
  `FUOTA.library_version()` is FUOTA's, and `tracegale.tls_version()` is the encryption's. The board says them at its first check-in, and so does
  the end of each build.
- If you have to use Teensy's own Mbed TLS, the documentation says [how, and why FUOTA brings a newer one](hardware/ethernet.md#why-its-own).

## 0.17.0 – 26 December 2026

- The [Ethernet example](hardware/ethernet.md) uses a current encryption library, Mbed TLS 4.1, in place of the one from 2018 that comes with
  Teensy. It gets security fixes until March 2029.
- After a failed check-in, each board waits a little shorter or longer, at random. So many boards don't all come back at the same
  moment after an outage.
- Fixed: a mistake in the server's settings is now always reported and tried again.

If you made a sketch from the old Ethernet example, it goes on using the old library until you
[change it](hardware/ethernet.md#the-encryption).

## 0.16.1 – 26 December 2026

- Build messages are much shorter. A normal build says three lines: the server, the signing key and the version.
- **Tools > Encryption key** is a menu of its own: **Use mine** or **Create one**.
- **Tools > Signing key** now says **Hide public key** or **Show public key**.

If the IDE complains about an invalid option, choose the board again under **Tools > Board**.

## 0.16.0 – 26 December 2026

- **New:** [encrypted updates](guides/encrypted-updates.md), so that nobody can read your firmware from the update file. Signed updates
  stay the default.
- **Needs an Upload** over USB, once for each board, but only if you want to send it encrypted updates: the bootloader is new.
- Your first build makes a second key, `fuota-encryption-key.pem`. Back it up, like your signing key.

## 0.15.1 – 26 December 2026

- The server now gets the reason for a board's last restart: power, software or watchdog.
- New versions are on GitHub's Releases page.

## 0.15.0 – 26 December 2026

- **New:** updates over the [Teensy 4.1's own Ethernet](hardware/ethernet.md), without a modem.
- **New:** use [your own modem or network](hardware/porting.md), with a template and a test that says which part is wrong.
- The example `03_tracegale_sim7600` is now called `03_tracegale_cellular`.

## 0.14.1 – 26 December 2026

- The license names whom to contact, in every file of ours.

## 0.14.0 – 26 December 2026

- **New:** [metrics](guides/metrics.md). Send your own values to the server, and see them as charts.
- **New:** a [license](reference/license.md), PolyForm Noncommercial 1.0.0.
- New documentation, with pictures.
- GitHub now builds each version from its source, so you can check where the files come from.

## 0.13.0 – 26 December 2026

- What runs on your PC is now readable Python, in place of a program that Windows could block. There is nothing to install on Windows.

## 0.12.4 – 26 December 2026

- Fixed: a cellular modem could restart by itself in the middle of a download, after an answer that never came.

## 0.12.3 – 20 December 2026

- Fixed: a restart of the modem in the middle of a block of data was not noticed.

## 0.12.2 – 20 December 2026

- Fixed: after a modem restarted by itself, downloads stayed slow. Now they go on after 15 seconds, at full speed.

## 0.12.1 – 19 December 2026

- Fixed: updates never arrived on mobile networks that cut large answers short.

## 0.12.0 – 17 December 2026

- The exported files have the version in their names, such as `SKETCH.ino.1.2.3.update.bin`, so you cannot mix them up.

## 0.11.0 – 17 December 2026

- Each build [counts up the version](guides/version.md) by itself: `"3.4"` becomes 3.4.0, 3.4.1 and so on.

## 0.10.1 – 17 December 2026

- Fixed: a board that had just sent logs missed a waiting update.

## 0.10.0 – 17 December 2026

- A build stops if the installed Teensy version is not the one we tested, and says which one to install.
- The end of a build names the libraries and their versions.

## 0.9.0 – 17 December 2026

- Fixed: crash reports were lost at the restart on a real board.
- **New:** [exercise 8](exercises/8-crash.md), a crash on purpose and its report.

## 0.8.0 – 17 December 2026

- **New:** [logs and crash reports](guides/logs-and-crashes.md) on your server.

## 0.7.0 – 17 December 2026

- Every build is signed with your own key. The public development key is only for automatic tests.
- The Serial Monitor shows each step of an update, and why one was refused.
- The examples are shorter, in plain C.

## 0.5.1 – 17 December 2026

- The enrollment token has a tab of its own in the sketch, `tracegale_token.h`.
- The **Tools** menu can show your public key.
- Every build ends with how much [flash and RAM](concepts/flash.md) is used.

## 0.5.0 – 17 December 2026

- **New:** a complete example for a [ready-made board](hardware/ptsa-mcb.md).

## 0.4.1 – 17 December 2026

- **New:** an example that [shares the modem](guides/share-the-modem.md) with your own code.

## 0.4.0 – 17 December 2026

- The server's settings come from `tracegale.conf`, next to your sketch.
- Fixed: some modems never connected, because they answer in another order.

## 0.3.2 – 17 December 2026

- The signing key can be in the sketch's folder.
- **New:** [automatic builds](guides/automatic-builds.md) on GitHub.

## 0.3.1 – 16 December 2026

- The examples are in groups: some to start from, and some that fail on purpose, for the [exercises](exercises/index.md).

## 0.3.0 – 16 December 2026

- **New:** [cellular updates](guides/tracegale.md) from a Tracegale server.
- **New:** this documentation, also in the zip.

## 0.2.1 – 16 December 2026

- Our examples come first in the IDE's list.

## 0.2.0 – 16 December 2026

The first version. Install the board, press **Upload**, and send [updates over USB serial](start/first-update.md). If a new version doesn't work, the
old one comes back.
