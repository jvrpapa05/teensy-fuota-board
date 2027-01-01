---
icon: lucide/radio-tower
---

# FuotaTracegale

`FuotaTracegale tracegale(modem, TRACEGALE_CONF);` with the modem's serial port, or [your own port](../hardware/porting.md), and
the server's settings.
`#include "tracegale_conf.h"` brings those: the build makes it from `tracegale.conf` and `tracegale_board.h`, next to the
sketch.
[The guide](../guides/tracegale.md) shows how to use it.

## Calls

| | |
| --- | --- |
| `due()` | `true` when it is time to check in |
| `check_in(max_seconds = 600)` | Checks in, and downloads an update if there is one. `false` if it failed |
| `update_ready()` | `true` if a restart will install an update |
| `error()` | Why the last check-in failed |
| `device_id()` | The board's name on the server, empty until it is enrolled |
| `serial()` | As the web app lists it, such as `teensy-18211780` |
| `tls_version()` | What does the encryption, such as `Mbed TLS 4.1.2`. See [versions](#versions) |
| `downloaded()`, `download_size()` | How far a download is, in bytes |

## Settings

At the top of the sketch, one line for each. You need only those that you want to change:

``` cpp
TRACEGALE_LOG(Serial);
TRACEGALE_INTERVAL_SECONDS(600);

FuotaTracegale tracegale(MODEM, TRACEGALE_CONF);
```

To change one **while the sketch runs**, there is a function with the same name:

``` cpp
if (battery_is_low) tracegale.set_interval_seconds(3600);
```

<div class="names" markdown>

| At the top | While it runs | Without it |
| --- | --- | --- |
| `TRACEGALE_INTERVAL_SECONDS(600);` | `set_interval_seconds(600)` | `3600` |
| `TRACEGALE_LOG(Serial);` | `set_log(Serial)` | nothing is shown |
| `TRACEGALE_LOG_LEVEL(LOG_LEVEL_DBG);` | `set_log_level(LOG_LEVEL_DBG)` | `LOG_LEVEL_INF` |
| `TRACEGALE_TRANSPORT(TRACEGALE_HTTPS);` | `set_transport(TRACEGALE_HTTPS)` | `TRACEGALE_MQTT` |
| `TRACEGALE_HARDWARE("pump");` | `set_hardware("pump")` | `"teensy41"` |
| `TRACEGALE_CONFIRM_WHEN_ONLINE(false);` | `set_confirm_when_online(false)` | `true` |
| `TRACEGALE_WHILE_WAITING(my_function);` | `set_while_waiting(my_function)` | nothing is called |
| `TRACEGALE_RESTART_MODEM(my_function);` | `set_restart_modem(my_function)` | the modem's own command |

</div>

- **Interval:** the time between check-ins. A new one counts at once, from the last check-in.
- **Log:** where to show each step. `set_log(nullptr)` shows nothing any more.
- **Log level:** which [log messages](../guides/logs-and-crashes.md#what-is-shown-and-sent) are sent: `LOG_LEVEL_ERR`, `_WRN`, `_INF`, `_DBG` or `_NONE`. A tab can have
  [its own](../guides/logs-and-crashes.md#a-name-for-each-tab).
- **Transport:** HTTPS or MQTT, on all networks and modems. Both can do the same, and both are encrypted. [Which one?](#https-or-mqtt)
- **Hardware:** must be the release's **Hardware** in the web app. [Another flash layout](../guides/flash-layout.md) has another name. **Upload Using Programmer** only knows
  the name in `TRACEGALE_HARDWARE`.
- **Confirm when online:** with `false`, you call `FUOTA.confirm()` yourself.
- **While waiting:** a function to call during a check-in. It must not use the modem.
- **Restart modem:** a function for a modem that hangs, or when an answer never came. See [Share the modem](../guides/share-the-modem.md#a-modem-that-hangs).

The lines with a function go **below** that function, because the sketch has to know it first.

??? failure "The build says `the settings of Tracegale have a new form`"

    Before 0.25.0 it was `tracegale.interval_seconds = 600;` in `setup()`. The build shows each such line, and what to write instead.

After a failure it tries again in about 1 minute, then 2, 4 and so on, up to half an hour, or the interval if that is shorter. On
trial it tries about every minute. Each wait is a little shorter or longer, at random, so that many boards do not all come back at
the same moment after an outage.

## HTTPS or MQTT { #https-or-mqtt }

| | `TRACEGALE_MQTT` | `TRACEGALE_HTTPS` |
| --- | --- | --- |
| Port of the server | 8883 | 8443, or 443 behind a proxy |
| Choose it | If you have no reason for the other one | If a network lets only websites through, as in many companies |

The ports are in `tracegale.conf`, which has both, so this one line is all that you change. The board keeps its identity, and the web app shows no difference.

??? question "Can the board find out by itself which one works?"

    With a few lines in your sketch. This one changes to the other after each check-in that failed:

    ``` cpp
    static bool use_https = false;

    if (tracegale.due() && !tracegale.check_in()) {
      use_https = !use_https;
      tracegale.set_transport(use_https ? TRACEGALE_HTTPS : TRACEGALE_MQTT);
    }
    ```

## Messages

With `TRACEGALE_LOG(Serial);`, the Serial Monitor shows each step:

``` text
Tracegale: FUOTA 0.18.0, encryption: Mbed TLS 4.1.2
Tracegale: checking in
Tracegale: connected as dev-05d3..., with firmware 1.0.0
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
Tracegale: connected as dev-05d3..., with firmware 2.0.0
Tracegale: the update is installed
Tracegale: no update
```

| If it says | |
| --- | --- |
| the update is signed with another key than this board has | It was built on a PC with another key, or the board got its sketch with another one. Use the same [key file](../guides/signing-key.md) for all, and **Upload** to the board over USB once |
| the update is encrypted, and this board does not have the key for it | See [Encrypted updates](../guides/encrypted-updates.md) |
| the update was not installed | Without the line above: it was damaged, or the power was cut. It is tried again, 3 times at most |
| the new version did not work, so the old one is back | It restarted, or did not reach the server in time |
| it has the same number as this version | Raise `FIRMWARE_VERSION`, or you cannot tell the two apart |

## Errors

| `error()` | What to do |
| --- | --- |
| the modem does not answer | Check its power, the wires, and the speed of the port |
| no mobile network | Check the SIM, the antenna and the APN |
| the modem hangs in a connection | It could not be restarted either. Switch its power, or wait 5 minutes. See [Share the modem](../guides/share-the-modem.md) |
| waiting for approval in the web app | Approve the board under **Devices** |
| the server refused this device | It was revoked, or its enrollment key was |
| the server is missing in TRACEGALE_CONF | Put `tracegale.conf` next to the sketch |
| the token is missing in TRACEGALE_CONF | Put the token into `tracegale_board.h` |
| connection lost, the server does not answer | Nothing: it goes on next time |
| the modem restarted by itself | Nothing: it goes on 15 s later, where it stopped. If it happens often, check the modem's power supply: it draws up to 2 A in short bursts |

## Versions

``` cpp
Serial.println(FUOTA.firmware_version());  // your sketch: 1.2.3
Serial.println(FUOTA.library_version());   // FUOTA: 0.18.0
Serial.println(tracegale.tls_version());   // the encryption: Mbed TLS 4.1.2
```

You don't have to: the first check-in after each start says all three, and so does the end of a build.

| `tls_version()` | |
| --- | --- |
| `Mbed TLS 4.1.2` | The sketch uses `fuota_tls()` |
| `the modem's own` | The sketch gave a serial port, and the modem does the encryption |
| `the sketch's own` | A [port](../hardware/porting.md) that doesn't say its version, or the old tab `tls_port.h` |
| Anything else | What the port gives as its last entry |
