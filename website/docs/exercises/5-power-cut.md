---
icon: lucide/plug-zap
---

# 5. A power cut

1. In your sketch, set the version to `"6.0.0"` and `BLINK_MS` to `50`. [Send the update](index.md).
2. As soon as `smpmgr` says `Upgrade complete`, unplug the board. Wait 5 seconds and plug it in.

!!! success "You see"

    The board starts, with `firmware 6.0.0` or with `firmware 2.0.0`. Never a dead board.

??? question "Why two possible results?"

    MCUboot remembers how far it was and goes on from there. You get 2.0.0 if you unplugged after 6.0.0 had started but
    before it confirmed: that counts as a failed trial, as in [exercise 2](2-never-confirms.md).
