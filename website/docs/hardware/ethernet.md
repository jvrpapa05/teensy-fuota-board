---
icon: lucide/ethernet-port
description: Updates over the Teensy 4.1's own Ethernet, without a modem and with nothing to install.
---

# The Teensy's own Ethernet

The Teensy 4.1 has Ethernet built in. With it you can try everything without a modem, and there is nothing to install.

!!! info "Not tested with a cable yet"

    In our tests this example runs in a simulated Teensy, with a real TLS server. If you try it on a board, please
    [tell us](https://github.com/jvrpapa05/teensy-fuota-board/issues) how it went.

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

    The Serial Monitor shows `network:` with an address, and then `Tracegale: connected as dev-...`. The secure connection takes
    the Teensy a few seconds.

??? failure "It says `cannot connect to the server`"

    Set `#define TEST_PORT 1` in the sketch and upload it again. It tries the connection step by step, and says what is wrong.

## Wi-Fi

The tab `tls_port.h` works with any Arduino `Client`. For a Wi-Fi module, put the `Client` of its library in place of
`EthernetClient`, and its own way to connect into `networkReady()`.

!!! warning "Before you ship a product"

    The encryption is mbedTLS 2.12, because it comes with Teensy. It is from 2018 and gets no more fixes. For boards in the field,
    look for a maintained library.
