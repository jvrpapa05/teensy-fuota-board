---
icon: lucide/key-round
---

# 6. The production key

!!! danger "Before a product leaves your desk"

    The development key is public: anyone can make updates for a board that trusts it.

1. Choose **Tools > Signing key > Production key**.
2. Back up `fuota-signing-key.pem` from your home folder. [Why that matters](../guides/signing-key.md).
3. Press **Upload** once. This erases the board and gives it your key.
4. Raise the version and [send an update](index.md), with **Production key** still chosen.

!!! success "You see"

    Your update is installed. One made with the development key no longer is.
