| You need | Where you get it | Where it goes |
| --- | --- | --- |
| **`tracegale.conf`** | Tracegale's web app: **Devices > Enrollment keys > New key** | Into the sketch's folder, next to the `.ino` |
| **Enrollment token**, `tge_...` | On the same page. It is shown only once | Into the tab `tracegale_token.h`, as `TRACEGALE_ENROLL_TOKEN` |
| **API token**, `tg_...`, only for [sending updates from the IDE](../guides/tracegale.md#from-the-ide) | The web app: **your name > Your account > API tokens** | Into the tab `tracegale_token.h`, as `TRACEGALE_API_TOKEN` |

One enrollment token is enough for all your boards and sketches.

**New here?** First [install FUOTA](../start/install.md), and choose **Tools > Board > Teensy with FUOTA > Teensy 4.1 (FUOTA)**. Only then are the examples
in the menu.
