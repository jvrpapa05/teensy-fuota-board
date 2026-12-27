---
icon: lucide/workflow
---

# Automatic builds

Push your sketch to GitHub, and GitHub builds it and signs it with your key. You download the finished update.

## Set it up once

1. Make a **private** repository on GitHub with your sketch's folder in it.
2. Copy `.github` and `.gitignore` from the `starter` folder of `fuota-board-VERSION.zip`
   ([Releases](https://github.com/jvrpapa05/teensy-fuota-board/releases)) into the repository. The names
   start with a dot, so your PC may hide them.
3. Put `fuota-board-VERSION.zip` itself into `.github/fuota/`.
4. In `.github/workflows/firmware.yml`, set your sketch and its libraries:

    ``` yaml
    env:
      SKETCH: MySketch
      LIBRARIES: "ArduinoJson@7.4.2"
    ```

5. On GitHub, under **Settings > Secrets and variables > Actions**, make these secrets:

| Secret | Contents |
| --- | --- |
| `FUOTA_SIGNING_KEY` | All of [`fuota-signing-key.pem`](signing-key.md), the key your boards have |
| `FUOTA_ENCRYPTION_KEY` | All of `fuota-encryption-key.pem`, for [encrypted updates](encrypted-updates.md) and for the `.hex` of new boards |
| `TRACEGALE_TOKEN` | Only with [Tracegale](tracegale.md): the enrollment token, `tge_...`, from the web app under **Devices > Enrollment keys** |

Updates are encrypted. Without the encryption key, set `UPDATES: signed` in `firmware.yml`.

!!! danger "Never put a key or the token into Git"

    They stay in Git's history, even after you delete them. `tracegale.conf` has no secret: it belongs in your sketch's
    folder, in Git.

## Every release

1. Push to `main`. With `FIRMWARE_VERSION "1.2"`, the third number [comes from the build](version.md#automatic-builds). Otherwise raise it first.
2. Open the build under **Actions** and download **firmware**.

| File | For |
| --- | --- |
| `SKETCH-VERSION.update.bin` | The update, for `smpmgr` or Tracegale |
| `SKETCH-VERSION.hex` | A new board, over USB with the Teensy Loader |
| `SKETCH-VERSION.elf` | Keep it: it says where in the code a crash happened |

Nothing is sent to your boards by itself.

## Good to know

- Everyone who can change the repository can make it sign a sketch, and so make updates for your boards.
- With Tracegale, all three files contain the enrollment token. Do not share them.
- A pull request is only compiled. It does not get your key, and its files are not kept.
