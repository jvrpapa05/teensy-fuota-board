---
hide:
  - navigation
  - toc
---

# Firmware updates for Teensy 4.1

<p class="hero-lead">Keep working in the Arduino IDE. Press Upload once, and from then on your board takes new versions of
your sketch by itself. A version that does not work is replaced by the old one.</p>

[Get started](start/install.md){ .md-button .md-button--primary } [Do the exercises](exercises/index.md){ .md-button }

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

-   :lucide-radio-tower:{ .lg .middle } **Over USB or 4G**

    ---

    With a cable on your desk, or through a SIM7600 from your Tracegale server.

    [Updates over 4G](guides/tracegale.md)

</div>
