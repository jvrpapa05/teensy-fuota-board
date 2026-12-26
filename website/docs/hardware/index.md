---
icon: lucide/cpu
description: The boards and cellular modems that FUOTA works with, and what each needs.
---

# Boards and modems

The guides hold for every board and modem. What is special about one is here.

<div class="grid cards" markdown>

-   :lucide-radio-tower:{ .lg .middle } **[SIM7600](sim7600.md)**

    ---

    The cellular modem that the library has a driver for: wiring, commands, and what to know.

-   :lucide-ethernet-port:{ .lg .middle } **[The Teensy's own Ethernet](ethernet.md)**

    ---

    Try everything without a modem, with nothing to install.

-   :lucide-plug:{ .lg .middle } **[Another modem or network](porting.md)**

    ---

    Five small functions, and a sketch that tests them.

-   :lucide-circuit-board:{ .lg .middle } **[PTSA MCB Rev A/B](ptsa-mcb.md)**

    ---

    An example for this board's buttons, LEDs, screen and modem power.

</div>

## What works?

| Way | Works with |
| --- | --- |
| **From a Tracegale server** | A [SIM7600](sim7600.md), the Teensy's [Ethernet](ethernet.md), and what you [write a port](porting.md) for |
| **[Your own code](../reference/fuota.md)** | Everything that can bring a file to the Teensy: any modem, Ethernet, LoRa, an SD card |
