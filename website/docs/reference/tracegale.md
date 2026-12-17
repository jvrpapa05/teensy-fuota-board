---
icon: lucide/radio-tower
---

# FuotaTracegale

`FuotaTracegale tracegale(modem, TRACEGALE_CONF);` with the modem's serial port and the server's settings.
`#include "tracegale_conf.h"` brings those: the build makes it from `tracegale.conf` and `tracegale-token.conf`, next to the
sketch.
[The guide](../guides/tracegale.md) shows how to use it.

## Calls

| | |
| --- | --- |
| `due()` | `true` when it is time to check in |
| `checkIn(maxSeconds = 600)` | Checks in, and downloads an update if there is one. `false` if it failed |
| `updateReady()` | `true` if a restart will install an update |
| `error()` | Why the last check-in failed |
| `deviceId()` | The board's name on the server, empty until it is enrolled |
| `serial()` | As the web app lists it, such as `teensy-18211780` |
| `downloaded()`, `downloadSize()` | How far a download is, in bytes |

## Settings

Set them in `setup()`.

| | Default | |
| --- | --- | --- |
| `intervalSeconds` | `3600` | Time between check-ins |
| `hardware` | `"teensy41"` | Must be the release's **Hardware** in the web app |
| `confirmWhenOnline` | `true` | Set to `false` to call `FUOTA.confirm()` yourself |
| `whileWaiting` | none | A function to call meanwhile |
| `restartModem` | none | A function that restarts the modem |

After a failure it tries again in 1 minute, then 2, 4 and so on, up to `intervalSeconds`. On trial it tries every minute.

## Errors

| `error()` | What to do |
| --- | --- |
| the modem does not answer | Check its power, the wires, and the speed of the port |
| no mobile network | Check the SIM, the antenna and the APN |
| the modem hangs in a connection | Restart the modem, or wait 5 minutes. See [Share the modem](../guides/share-the-modem.md) |
| waiting for approval in the web app | Approve the board under **Devices** |
| the server refused this device | It was revoked, or its enrollment key was |
| the server is missing in TRACEGALE_CONF | Put `tracegale.conf` next to the sketch |
| the token is missing in TRACEGALE_CONF | Put the token into `tracegale-token.conf` |
| connection lost, the server does not answer | Nothing: it goes on next time |
