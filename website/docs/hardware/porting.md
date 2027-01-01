---
icon: lucide/plug
description: Use FUOTA with your own modem or network by writing five small functions.
---

# Another modem or network

You write five small functions, and the library does the rest: joining the server, updates, logs, crash reports and metrics.

!!! question "Do you need this?"

    - **No Tracegale server?** Then you need no port. Get the file in your own way and give it to [`FUOTA`](../reference/fuota.md).
    - **Ethernet?** There is [an example](ethernet.md) that needs no port of yours. For Wi-Fi it is a good start.

## What your modem must be able to do

Open a **TLS 1.2** connection, **check the server** with a CA, and show a **client certificate**. Many cellular modems can: look
for "SSL" and "client certificate" in the AT command manual. Its own MQTT or HTTP commands are not needed.

## Write it

--8<-- "includes/tracegale-needs.md"

<div class="steps" markdown>

1. Open **File > Examples > 01.FUOTA > 4_Other_networks > 02_port_template**.

    ![The File menu, with the example 02_port_template marked](../assets/porting/example.png){ .shot width="640" }

1. Choose **File > Save As**. Until then it is only a temporary copy.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

--8<-- "includes/tracegale-get-token.md"

--8<-- "includes/tracegale-add-token.md"

1. Fill in the functions in the tab `my_port.h`:

    | | |
    | --- | --- |
    | `my_connect` | Opens the secure connection |
    | `my_send` | Sends bytes |
    | `my_receive` | Gives back what has come, without waiting |
    | `my_disconnect` | Closes it |
    | `my_restart` | Restarts the modem. May be left out |
    | `"My modem 1.0"` | What does the encryption, for [`tls_version()`](../reference/tracegale.md#versions). May be left out |

1. **Upload** it, and open the Serial Monitor. The sketch tries your functions one by one:

    ``` text
    FUOTA 0.18.0, encryption: My modem 1.0
    Testing the port with tracegale.example.com:8883, MQTT
    connect()                          ok
    receive() when nothing has come    ok
    send()                             ok
    receive() the server's answer      WRONG
        It must be the 4 bytes 20 02 00 00, and nothing of the modem's own.
    ```

1. When it says `All is well: your port works.`, set `#define TEST_PORT 0`. Now it asks for updates.

</div>

!!! tip "A finished one to learn from"

    **03_port_sim7600** does it for the SIM7600 with nothing but AT commands. The hard part of most modems is there too: the server's
    data and the modem's own messages come through the same wire.

??? question "Why does it try a wrong CA?"

    A modem that does not check the server connects to anybody who pretends to be it. The test changes one bit of the CA and
    expects your `my_connect` to refuse.

??? question "My modem wants the certificates as text"

    `fuota_pem()` makes the form that begins with `-----BEGIN CERTIFICATE-----`. The template shows how.

**It works?** We would like to add your modem to the list: write to [vince@innotech.ph](mailto:vince@innotech.ph).
