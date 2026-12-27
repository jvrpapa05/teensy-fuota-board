---
icon: lucide/house
description: Firmware updates for Teensy 4.1 sketches over USB serial or a cellular network, from the Arduino IDE. A version that does not work is replaced by the old one.
hide:
  - navigation
  - toc
---

# Update your Teensy without a cable

<div class="hero" markdown>
<div markdown>

<p class="hero-lead">Keep working in the Arduino IDE. Press Upload once, and from then on your board takes new versions of your
sketch by itself. A version that does not work is replaced by the old one.</p>

``` cpp title="In your sketch"
void loop() {
  if (tracegale.due()) tracegale.check_in();
  if (tracegale.update_ready()) FUOTA.restart();
}
```

[Get started](start/index.md){ .md-button .md-button--primary } [How it works](concepts/overview.md){ .md-button }

</div>
<div class="monitor" markdown>

<p class="monitor-title">Serial Monitor</p>

``` text
INF: main: started, firmware 1.0.0
Tracegale: checking in
Tracegale: connected as dev-05d3..., with firmware 1.0.0
Tracegale: downloading an update of 83 KB
Tracegale: 10%
Tracegale: 50%
Tracegale: 100%
Tracegale: version 2.0.0 is complete, and is installed at the next restart

INF: main: started, firmware 2.0.0
Tracegale: checking in
Tracegale: connected as dev-05d3..., with firmware 2.0.0
Tracegale: the update is installed
```

</div>
</div>

<div class="grid cards" markdown>

-   :lucide-upload:{ .lg .middle } **One click, as always**

    ---

    **Upload** puts MCUboot and your signed sketch on the board together.

    [Your first upload](start/first-upload.md)

-   :lucide-undo-2:{ .lg .middle } **A bad update goes back**

    ---

    A new version is on trial until it says that it works. Otherwise the old one returns.

    [See it happen](exercises/2-never-confirms.md)

-   :lucide-key-round:{ .lg .middle } **Only your updates**

    ---

    MCUboot checks a signature before it installs anything.

    [Your signing key](guides/signing-key.md)

-   :lucide-radio-tower:{ .lg .middle } **Over USB serial or cellular**

    ---

    Through the COM port on your desk, or through a cellular modem from your Tracegale server.

    [Cellular updates](guides/tracegale.md)

-   :lucide-bug:{ .lg .middle } **See where it crashed**

    ---

    Log messages and crash reports from boards far away, down to the line in your sketch.

    [Logs and crashes](guides/logs-and-crashes.md)

-   :lucide-chart-line:{ .lg .middle } **See what it measures**

    ---

    Your own values as charts. Free memory comes by itself.

    [Metrics](guides/metrics.md)

</div>

## Made for boards you cannot reach

<div class="grid cards three" markdown>

-   **29 seconds**{ .stat }

    for a real update over 4G, on a real Teensy 4.1.

-   **5 minutes**{ .stat }

    is the longest that a version that hangs can run. Then the old one is back. [Try it](exercises/3-freezes.md)

-   **0 closed programs**{ .stat }

    of ours on your PC, only Python scripts that you can read. [What runs?](reference/troubleshooting.md)

</div>

| Works with | |
| --- | --- |
| **Board** | Teensy 4.1 |
| **On your PC** | Arduino IDE 2 on Windows, macOS or Linux |
| **Updates come over** | USB serial, another serial port, a [cellular modem or Ethernet](hardware/index.md), or [your own code](reference/fuota.md) |
| **License** | [Free for everything that is not commercial](reference/license.md) |
