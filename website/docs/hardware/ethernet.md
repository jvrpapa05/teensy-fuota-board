---
icon: lucide/ethernet-port
description: Updates over the Teensy 4.1's own Ethernet, without a modem and with nothing to install.
---

# The Teensy's own Ethernet

The Teensy 4.1 has Ethernet built in. With it you can try everything without a modem, and there is nothing to install.

!!! success "Tested on a board"

    A Teensy 4.1 with the Ethernet kit joined a real Tracegale server, sent its logs and metrics, and installed updates with the
    encryption library described [below](#the-encryption). After a power cut in the middle of a download, it went on where it was.

## What you need

- PJRC's [Ethernet kit](https://www.pjrc.com/store/ethernet_kit.html), soldered to the 6 pads of the Teensy 4.1
- A cable to a router that gives out addresses (DHCP)

## The sketch

--8<-- "includes/tracegale-needs.md"

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 4_Other_networks > 01_ethernet**.

    ![The File menu, with the example 01_ethernet marked](../assets/ethernet/example.png){ .shot width="640" }

1. Choose **File > Save As**. Until then it is only a temporary copy.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

--8<-- "includes/tracegale-get-token.md"

--8<-- "includes/tracegale-add-token.md"

--8<-- "includes/tracegale-upload.md"

</div>

!!! success "It worked if"

    The Serial Monitor shows this. The first time, approve the board in the web app if your enrollment key asks for it.

    ``` text
    INF: main: started, firmware 1.0.2, with FUOTA 0.24.0 and Mbed TLS 4.1.2
    INF: main: network: 192.168.8.207
    Tracegale: FUOTA 0.24.0, encryption: Mbed TLS 4.1.2
    Tracegale: checking in
    Tracegale: joining the server as teensy-18211780
    Tracegale: connected as dev-8f9a..., with firmware 1.0.2
    Tracegale: no update
    ```

??? example "Next: send an update from the IDE, with one click"

    <div class="steps" markdown>

    --8<-- "includes/tracegale-send.md"

    </div>

??? failure "It says `network: no address. Is the cable in?`"

    It asks the router for an address, again and again, so you can plug the cable in at any time. If it keeps saying so, look at the
    solder joints of the kit, and whether the router gives out addresses (DHCP).

??? failure "It says `cannot connect to the server`"

    Many company networks block the port of MQTT, 8883. Then add `TRACEGALE_TRANSPORT(TRACEGALE_HTTPS);` at the top of the sketch: [HTTPS](../reference/tracegale.md#https-or-mqtt)
    passes almost everywhere.

    If that does not help, set `#define TEST_PORT 1` in the sketch and upload it again. It tries the connection step by step, and says what is wrong.

## Your own connections

For a web or MQTT server of your own, with the same encryption and at the same time as Tracegale, see [Your own server](../guides/own-server.md).

## Wi-Fi

`fuota_tls()` works with any Arduino `Client`. For a Wi-Fi module, put the `Client` of its library in place of
`EthernetClient`, and its own way to connect into `network_ready()`.

## The encryption

The connection uses Mbed TLS 4.1, which gets security fixes until March 2029. It comes with FUOTA, in the library `FUOTA_TLS`.

### Why FUOTA brings its own { #why-its-own }

Teensy already has an Mbed TLS, in its Ethernet library, but it is version 2.12 from 2018. We added a current one next to it:

- **It gets security fixes.** Known weaknesses in the old version are never repaired. This matters most for a device that installs new firmware
  over the internet.
- **You get the fixes with a FUOTA update.** We look for new versions every week, and don't have to wait for a new Teensy package.
- **Nothing of yours breaks.** Teensy's version stays, and both can be in one sketch. Your own code that uses it works as before.
- **You see which one is used.** It's in the sketch, not in a menu, so the same sketch uses the same one on every PC.
  [`tls_version()`](../reference/tracegale.md#versions) and the end of each build say it.

The price is about 80 KB of the 2 MB for the sketch.

??? question "My sketch is from before 0.17.0. Does it use it?"

    No, it has its own copy of the old code, in the tab `tls_port.h`. The easiest way is to start from the new example:

    1. Open **01_ethernet** again, and choose **File > Save As**.
    2. Copy `tracegale.conf` and your tokens into the new folder, and your own code into the sketch.
    3. Give it a higher `FIRMWARE_VERSION` than the board has.

??? question "I have to use Teensy's own Mbed TLS"

    You can, if you must. It is from 2018, so do this only if you know why, and not for boards on the internet.

    1. Add a tab `tls_port.h` to the sketch, with the code below.
    2. Take out `#include <FuotaTls.h>`, and put `#include "tls_port.h"` right **after** the line with `EthernetClient network`.
    3. Write `tls_port` in place of `fuota_tls(network)`.

    The Serial Monitor then says `encryption: Teensy's mbedTLS 2.12, from 2018`.

    ``` cpp title="tls_port.h"
    --8<-- "includes/tls_port.h"
    ```
