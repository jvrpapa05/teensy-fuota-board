# Automatic builds

On every push to `main`, GitHub builds the sketch and signs it with your key.

## Set it up once

1. Make this repository **private**.
2. Copy `.github` and `.gitignore` into it. The names start with a dot, so your PC may hide them.
3. Put `fuota-board-VERSION.zip` into `.github/fuota/`.
4. In `.github/workflows/firmware.yml`, set `SKETCH` to your sketch's folder. It must hold an `.ino` with the same name.
   List your libraries there too, or put their folders into `libraries/`.
5. On GitHub, under **Settings > Secrets and variables > Actions**, make these secrets:

| Secret | Contents |
| --- | --- |
| `FUOTA_SIGNING_KEY` | All of `fuota-signing-key.pem`, the key your boards have |
| `FUOTA_ENCRYPTION_KEY` | All of `fuota-encryption-key.pem`, for encrypted updates and for the `.hex` of new boards |
| `TRACEGALE_TOKEN` | Only with Tracegale: the token, `tge_...` |

Updates are encrypted. Without the encryption key, set `UPDATES: signed` in `firmware.yml`.

Never put a key or the token into Git. `tracegale.conf` has no secret: it belongs in your sketch's folder, in Git.

## Every release

1. Push. With `FIRMWARE_VERSION "1.2"`, each build has a new third number; raise `"1.2.3"` yourself.
2. Open the build under **Actions** and download **firmware**:

| File | For |
| --- | --- |
| `SKETCH-VERSION.update.bin` | The update, for `smpmgr` or Tracegale |
| `SKETCH-VERSION.hex` | A new board, over USB with the Teensy Loader |
| `SKETCH-VERSION.elf` | Keep it: it says where in the code a crash happened |

Nothing is sent to your boards by itself.

## Good to know

- Everyone who can change this repository can make it sign a sketch, and so make updates for your boards.
- With Tracegale, all three contain the enrollment token. Do not share them.
- A pull request is only compiled. It does not get your key, and its files are not kept.
