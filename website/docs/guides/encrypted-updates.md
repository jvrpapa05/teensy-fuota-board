---
icon: lucide/lock
description: Update files that only your own boards can read, with a second key.
---

# Encrypted updates

Every update is **signed**: nobody but you can make one. But whoever gets the file can look into it, at your program and at the
Tracegale token in it. An **encrypted** update can only be read by your boards.

| Tools > Updates | The update file |
| --- | --- |
| **Signed** | Can be read by whoever has it. This is the normal choice |
| **Signed and encrypted** | Only your boards can read it |

Boards take both kinds, in any order.

!!! info "New in 0.16.0, with a new bootloader"

    So far it has only run in our simulator, with power cuts and all. The first test on a real board is under way. Try it on one board
    before you Upload to many: a bootloader cannot be changed by an update.

## Turn it on

<div class="steps" markdown>

1. Back up `fuota-encryption-key.pem`. It is in your home folder, next to [your signing key](signing-key.md#where-it-is).

    ??? question "I do not have this file"

        You made your signing key with a version before 0.16.0. Choose **Tools > Updates > Make an encryption key**, press **Verify** once,
        and choose another entry afterwards.

2. **Upload** to every board once with FUOTA 0.16.0 or newer. That puts the key into it.
3. Choose **Tools > Updates > Signed and encrypted**, and export your update as always.

</div>

!!! success "It worked if"

    The build says `the update is ENCRYPTED`, and Tracegale shows **Encrypted** on the release's page.

!!! warning "Do the Upload before a board goes to a place that is hard to reach"

    Even if you do not encrypt yet. Only an Upload over USB can put the key into a board, an update cannot.

## The two keys

| | Signing key | Encryption key |
| --- | --- | --- |
| File | `fuota-signing-key.pem` | `fuota-encryption-key.pem` |
| **If it is lost** | No more updates, only Upload | No more *encrypted* updates. Signed ones still work |
| **If somebody gets it** | They can make updates for your boards | They can read your encrypted updates |

For all versions of a board, use the same two files. The build stops if the encryption key is missing. It never makes another
one by itself, because your boards could not read what it encrypts.

## What it does not protect

- **A board in somebody's hands.** The key is in the flash of every board, and somebody with the right tools can read it there.
- **The `.hex` and `.elf` files.** They are not encrypted, and the `.hex` also has the key in it. Do not send them around.

??? failure "It says that this board does not have the key for it"

    The board had no Upload with FUOTA 0.16.0 or newer, or one with another encryption key. Send it an update that is only **Signed**, or
    **Upload** to it once.

??? question "How does it work?"

    As [MCUboot does it](https://docs.mcuboot.com/encrypted_images.html): AES-128 with a new key for each build, and that key is
    locked with your encryption key (ECIES-P256). MCUboot decrypts the update while it installs it. The old version, kept in slot1 for going back,
    is encrypted again.
