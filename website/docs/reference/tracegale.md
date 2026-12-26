---
icon: lucide/radio-tower
---

# FuotaTracegale

`FuotaTracegale tracegale(modem, TRACEGALE_CONF);` with the modem's serial port, or [your own port](../hardware/porting.md), and
the server's settings.
`#include "tracegale_conf.h"` brings those: the build makes it from `tracegale.conf` and `tracegale_token.h`, next to the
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
| `logLevel` | `LOG_LEVEL_INF` | Which [log messages](../guides/logs-and-crashes.md) are sent: `LOG_LEVEL_ERR`, `_WRN`, `_INF`, `_DBG` or `_NONE` |
| `log` | none | Where to report each step: `&Serial` |
| `whileWaiting` | none | A function to call meanwhile |
| `restartModem` | The modem's own command | Your own function to restart the modem when it hangs, or when an answer never came. See [Share the modem](../guides/share-the-modem.md) |

After a failure it tries again in about 1 minute, then 2, 4 and so on, up to half an hour, or `intervalSeconds` if that is shorter. On
trial it tries about every minute. Each wait is a little shorter or longer, at random, so that many boards do not all come back at
the same moment after an outage.

## Messages

With `tracegale.log = &Serial;` in `setup()`, the Serial Monitor shows each step:

``` text
Tracegale: checking in
Tracegale: connected as dev-05d3..., with version 1.0.0
Tracegale: downloading an update of 83 KB
Tracegale: 10%
Tracegale: 20%
...
Tracegale: 100%
Tracegale: version 2.0.0 is complete, and is installed at the next restart
```

and after the restart:

``` text
Tracegale: checking in
Tracegale: connected as dev-05d3..., with version 2.0.0
Tracegale: the update is installed
Tracegale: no update
```

| If it says | |
| --- | --- |
| the update is signed with another key than this board has | It was built on a PC with another key, or the board got its sketch with another one. Use the same [key file](../guides/signing-key.md) for all, and **Upload** to the board over USB once |
| the update is encrypted, and this board does not have the key for it | See [Encrypted updates](../guides/encrypted-updates.md) |
| the update was not installed | Without the line above: it was damaged, or the power was cut. It is tried again, 3 times at most |
| the new version did not work, so the old one is back | It restarted, or did not reach the server in time |
| it has the same number as this version | Raise `FUOTA_VERSION`, or you cannot tell the two apart |

## Errors

| `error()` | What to do |
| --- | --- |
| the modem does not answer | Check its power, the wires, and the speed of the port |
| no mobile network | Check the SIM, the antenna and the APN |
| the modem hangs in a connection | It could not be restarted either. Switch its power, or wait 5 minutes. See [Share the modem](../guides/share-the-modem.md) |
| waiting for approval in the web app | Approve the board under **Devices** |
| the server refused this device | It was revoked, or its enrollment key was |
| the server is missing in TRACEGALE_CONF | Put `tracegale.conf` next to the sketch |
| the token is missing in TRACEGALE_CONF | Put the token into `tracegale_token.h` |
| connection lost, the server does not answer | Nothing: it goes on next time |
| the modem restarted by itself | Nothing: it goes on 15 s later, where it stopped. If it happens often, check the modem's power supply: it draws up to 2 A in short bursts |
