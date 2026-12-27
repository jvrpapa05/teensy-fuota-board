---
icon: lucide/key-round
---

# Your signing key

Every sketch is signed, and a board only installs updates signed with the key it got at its last **Upload**.

That key is yours, and nobody else has it. The first build makes it, together with a second one for
[encrypted updates](encrypted-updates.md).

| Tools > Signing key | |
| --- | --- |
| Hide public key | The normal choice |
| Show public key | Each build also prints [the public half](#the-public-half) of your key |

## Where it is

In your home folder:

=== ":fontawesome-brands-windows: Windows"

    ``` text
    C:\Users\YOU\fuota-signing-key.pem
    ```

=== ":fontawesome-brands-apple: macOS"

    ``` text
    /Users/YOU/fuota-signing-key.pem
    ```

=== ":fontawesome-brands-linux: Linux"

    ``` text
    /home/YOU/fuota-signing-key.pem
    ```

### Or in the sketch's folder

If `fuota-signing-key.pem` is next to your `.ino`, that one is used instead. This helps when you have a key for
each product. A new key is never made there: copy it from your home folder.

!!! warning "The key then goes wherever the folder goes"

    Also when you use **Save As**, zip the folder, or put it in Git. Delete the key from the folder before you share it. The
    output of every build reminds you.

### Which one is used

1. The file that the environment variable `FUOTA_KEY` names
2. The one in the sketch's folder
3. The one in your home folder

The output says which: `signing key C:\Users\YOU\fuota-signing-key.pem`. **All versions for a board need the
same key.**

## The public half

A server checks updates with the public half of your key. It is no secret, and no updates can be made with it. Never send the
file `fuota-signing-key.pem` itself: that is the private half.

<div class="steps" markdown>

1. Choose **Tools > Signing key > Show public key**.

    ![The Tools menu, with Show public key marked](../assets/tracegale/signing-key.png){ .shot width="640" }

2. Press **Verify**, and copy the 4 lines from `BEGIN PUBLIC KEY` to `END PUBLIC KEY`.

    ![The output, with the 4 lines of the public key marked](../assets/tracegale/public-key.png){ .shot width="640" }

</div>

## Looking after it

- [ ] A copy of **both** `.pem` files in a safe place, such as a password manager
- [ ] The same files on every PC that builds for these boards
- [ ] Not in Git, not in an email, and not in a sketch folder that you share

!!! danger "If it is lost"

    Boards in the field refuse every update made with another key. Each one needs a USB cable and **Upload**.

!!! danger "If somebody else gets it"

    They can make updates that your boards install. Make a new key, and Upload to every board.

## Boards from before version 0.7.0

Until then, **Tools > Signing key** also offered a development key that everybody has. A board that got its sketch with that key
refuses updates signed with yours: **Upload** to it over USB once.

If the IDE reports an invalid option `fuotakey`, choose the board again under **Tools > Board**.
