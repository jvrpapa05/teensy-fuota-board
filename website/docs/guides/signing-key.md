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

### Or in the sketch's folder

If `fuota-signing-key.pem` is next to your `.ino`, **My own key** uses that one instead. This helps when you have a key for
each product. A new key is never made there: copy it from your home folder.

!!! warning "The key then goes wherever the folder goes"

    Also when you use **Save As**, zip the folder, or put it in Git. Delete the key from the folder before you share it. The
    output of every build reminds you.

### Which one is used

1. The file that the environment variable `FUOTA_KEY` names
2. The one in the sketch's folder
3. The one in your home folder

The output says which: `signed with your own key, C:\Users\YOU\fuota-signing-key.pem`. **All versions for a board need the
same key.**

## Looking after it

- [ ] A copy in a safe place, such as a password manager
- [ ] The same file on every PC that builds for these boards
- [ ] Not in Git, not in an email, and not in a sketch folder that you share

!!! danger "If it is lost"

    Boards in the field refuse every update made with another key. Each one needs a USB cable and **Upload**.

!!! danger "If somebody else gets it"

    They can make updates that your boards install. Make a new key, and Upload to every board.
