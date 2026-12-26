---
icon: lucide/ethernet-port
description: Updates over the Teensy 4.1's own Ethernet, without a modem and with nothing to install.
---

# The Teensy's own Ethernet

The Teensy 4.1 has Ethernet built in. With it you can try everything without a modem, and there is nothing to install.

!!! success "Tested on a board"

    A Teensy 4.1 with the Ethernet kit joined a real Tracegale server, sent its logs and metrics, and installed an update of 340 KB.
    After a power cut in the middle of a download, it went on where it was.

## What you need

- PJRC's [Ethernet kit](https://www.pjrc.com/store/ethernet_kit.html), soldered to the 6 pads of the Teensy 4.1
- A cable to a router that gives out addresses (DHCP)

## The sketch

<div class="steps" markdown>

1. Open **Examples > 01.FUOTA > 4_Other_networks > 01_ethernet**, and choose **File > Save As**.
2. Put `tracegale.conf` next to it and paste your token, as in [cellular updates](../guides/tracegale.md#the-sketch).
3. **Upload** it, and open the Serial Monitor.

</div>

!!! success "It worked if"

    The Serial Monitor shows this. The first time, approve the board in the web app if your enrollment key asks for it.

    ``` text
    INF: started, version 1.0.2
    INF: network: 192.168.8.207
    Tracegale: checking in
    Tracegale: joining the server as teensy-18211780
    Tracegale: connected as dev-8f9a..., with version 1.0.2
    Tracegale: no update
    ```

??? failure "It says `network: no address. Is the cable in?`"

    It asks the router for an address, again and again, so you can plug the cable in at any time. If it keeps saying so, look at the
    solder joints of the kit, and whether the router gives out addresses (DHCP).

??? failure "It says `cannot connect to the server`"

    Set `#define TEST_PORT 1` in the sketch and upload it again. It tries the connection step by step, and says what is wrong.

## Wi-Fi

`fuotaTls()` works with any Arduino `Client`. For a Wi-Fi module, put the `Client` of its library in place of
`EthernetClient`, and its own way to connect into `networkReady()`.

## The encryption

The connection uses Mbed TLS 4.1, which gets security fixes until March 2029. It comes with FUOTA, in the library `FUOTA_TLS`.

!!! info "New in 0.17.0"

    The test on a board above was with the encryption library of 0.16. The new one has only run in our simulator so far.

??? question "Why is there an older Mbed TLS in my sketch too?"

    Teensy's Ethernet library brings one from 2018 along. FUOTA does not use it. Your own code does, if it calls
    `EthernetClient`'s `connect(host, port, true)`.
