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

-   :lucide-circuit-board:{ .lg .middle } **[PTSA MCB Rev A/B](ptsa-mcb.md)**

    ---

    An example for this board's buttons, LEDs, screen and modem power.

</div>

## Which modems work?

| Way | Works with |
| --- | --- |
| **From a Tracegale server** | A SIM7600. Other modems need a driver of their own |
| **[Your own code](../reference/fuota.md)** | Everything that can bring a file to the Teensy: any modem, Ethernet, LoRa, an SD card |

??? question "What must a modem be able to do for Tracegale?"

    Open a TLS 1.2 connection with a client certificate, because that is how each board proves who it is. The library speaks
    MQTT itself, so the modem's own MQTT or HTTP commands do not matter.
