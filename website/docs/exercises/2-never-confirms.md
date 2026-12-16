---
icon: lucide/undo-2
---

# 2. An update that never confirms

1. Open **Examples > 01.FUOTA > 03_never_confirms** and [send it](index.md). Do not Upload it.
2. Watch the Serial Monitor for 5 minutes, or unplug the board and plug it in again.

!!! success "You see"

    `version 3.0.0, on trial`, with a slow LED. Then the board restarts by itself, and `version 2.0.0` is back.

??? question "Why?"

    Any restart before `FUOTA.confirm()` brings the old version back. A watchdog restarts the board after 5 minutes.

``` mermaid
flowchart LR
    A[New version starts<br/>on trial] --> B{"FUOTA.confirm()<br/>within 5 minutes?"}
    B -- yes --> C[It stays]
    B -- no --> D[The watchdog restarts the board]
    D --> E[The old version is back]
```
