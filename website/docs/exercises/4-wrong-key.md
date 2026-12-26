---
icon: lucide/shield-x
---

# 4. An update from somebody else

1. Download [update-from-somebody-else.bin](update-from-somebody-else.bin). It is `02_serial_update`, version 5.0.0, signed with
   another key.
2. Send it:

    ``` sh
    smpmgr --port COM5 upgrade update-from-somebody-else.bin
    ```

!!! success "You see"

    `smpmgr` says `Upgrade complete`, because the file did arrive. But the board comes back with `firmware 2.0.0`.

??? question "Why?"

    MCUboot checks the signature before it installs, and this board only trusts your key.
