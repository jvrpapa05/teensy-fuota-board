---
icon: lucide/rocket
description: From a new Teensy to your first update without the Upload button.
---

# Get started

From a new Teensy to your first update without the Upload button. Follow the pages in order.

``` mermaid
flowchart LR
    I[Install the<br/>two packages] --> U[Upload once,<br/>over USB] --> K[Back up<br/>your key] --> N[Send version 2<br/>without Upload] --> E[Break it<br/>on purpose]
```

<div class="grid cards" markdown>

-   :lucide-download:{ .lg .middle } **[1. Install](install.md)**

    ---

    Two packages in the Arduino IDE's Boards Manager.

-   :lucide-upload:{ .lg .middle } **[2. Your first upload](first-upload.md)**

    ---

    MCUboot and your sketch, with the usual button.

-   :lucide-refresh-cw:{ .lg .middle } **[3. Your first update](first-update.md)**

    ---

    Version 2 goes to the board as a file.

-   :lucide-graduation-cap:{ .lg .middle } **[4. The exercises](../exercises/index.md)**

    ---

    What happens when an update fails, tried out safely.

</div>

Then your own product: [cellular updates](../guides/tracegale.md), or [your own sketch](../exercises/7-own-sketch.md) over USB serial.
