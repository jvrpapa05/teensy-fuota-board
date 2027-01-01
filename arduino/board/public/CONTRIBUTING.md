# Contributing

You can help with **bug reports and ideas**. Open an [issue](https://github.com/jvrpapa05/teensy-fuota-board/issues), or write to
[vince@innotech.ph](mailto:vince@innotech.ph).

**We don't accept code or pull requests.** FUOTA is also sold under a commercial license, so all of its code has to be our own, or have a
license that allows this. If you have found the cause of a bug, describe it in words: that helps us just as much.

## A good bug report

- What you did, what you expected, and what happened
- The last lines of the build, with the versions: `FUOTA: built with Teensy ..., FUOTA ...`
- The text of the Serial Monitor, from the start
- Windows, macOS or Linux

**Never send your keys** (`.pem` files) or the tokens in `tracegale_board.h` and `tracegale_upload.h`.

## How our code is written

For those who read it, or change their own copy as the [license](LICENSE.md) allows:

| What | Style | Example |
| --- | --- | --- |
| Functions, variables, struct fields | `snake_case` | `check_in()`, `interval_seconds` |
| `#define`, `enum` values and fixed constants | `SCREAMING_SNAKE_CASE` | `FIRMWARE_VERSION`, `MAX_SIZE` |
| Classes and their files | `PascalCase` | `FuotaTracegale` |
| Names of others | As they are | `digitalWrite()`, `mbedtls_ssl_read()` |

A name says what it is about: `firmware_version()`, not `version()`. `python3 tools/check-style.py` checks the style.
