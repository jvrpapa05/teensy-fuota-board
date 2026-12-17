---
icon: lucide/shield-x
---

# 4. An update from somebody else

1. Open your sketch from exercise 1 and change the version to `"5.0.0"`.
2. Choose **Tools > Signing key > Production key**, and [send the update](index.md).
3. Set the key back to the development key.

!!! success "You see"

    `smpmgr` says `Upgrade complete`, because the file did arrive. But the board comes back with `version 2.0.0`.

??? question "Why?"

    MCUboot checks the signature before it installs, and this board only trusts the development key.

!!! note

    The first build with **Production key** made `fuota-signing-key.pem` in your home folder. Keep it for exercise 6.
