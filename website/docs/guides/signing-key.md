---
icon: lucide/key-round
---

# Your signing key

Every sketch is signed, and a board only installs updates signed with the key it got at its last **Upload**.

| Tools > Signing key | For | Who can make updates |
| --- | --- | --- |
| Development key | Trying things out | **Anyone.** The key is public |
| My own key | Products | Whoever has the key file |

## Where it is

The first build with **My own key** makes the file in your home folder:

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

The environment variable `FUOTA_KEY` can name another place.

## Looking after it

- [ ] A copy in a safe place, such as a password manager
- [ ] The same file on every PC that builds for these boards
- [ ] Not in Git, not in the sketch folder, not in an email

!!! danger "If it is lost"

    Boards in the field refuse every update made with another key. Each one needs a USB cable and **Upload**.

!!! danger "If somebody else gets it"

    They can make updates that your boards install. Make a new key, and Upload to every board.
