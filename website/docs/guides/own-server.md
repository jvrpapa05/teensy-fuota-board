---
icon: lucide/cloud-upload
description: Send readings to your own web or MQTT server from the same sketch that gets updates from Tracegale.
---

# Your own server

Your sketch can talk to a server of your own, and still get its updates from [Tracegale](tracegale.md). There are four examples:

| | Ethernet | Cellular |
| --- | --- | --- |
| **HTTP**: send a reading now and then | `01_ethernet_http`, over HTTPS | `03_cellular_http`, over HTTPS |
| **MQTT**: also get commands at any time | `02_ethernet_mqtt`, with TLS. Stays connected | `04_cellular_mqtt`, **not encrypted**. Connects for each message |

With Ethernet, your connection and Tracegale's are open at the same time. A modem is shared: first you, then Tracegale. The two cellular examples use the
commands of [this modem](../hardware/sim7600.md).

!!! info "Not on a real board yet"

    Those with Ethernet are tested on a PC, over the internet, with the same free servers as below. The cellular ones only with a simulated modem. If one does not work on your
    board, [tell us](https://github.com/jvrpapa05/teensy-fuota-board/issues).

## Try it

Each example works at once with a public test server. So you see it work before you change anything.

--8<-- "includes/tracegale-needs.md"

<div class="steps" markdown>

1. Only for `02_ethernet_mqtt`: choose **Tools > Manage Libraries**, search for `PubSubClient`, and install the one by Nick O'Leary.

    ![The Library Manager, with PubSubClient and its Install button marked](../assets/own-server/library.png){ .shot width="640" }

1. Open **File > Examples > 01.FUOTA > 5_Your_own_server**, and choose one.

    ![The File menu, with the four examples in 5_Your_own_server](../assets/own-server/example.png){ .shot width="640" }

1. Choose **File > Save As**. Until then it is only a temporary copy.

    ![The File menu, with Save As marked](../assets/tracegale/save-as.png){ .shot width="560" }

--8<-- "includes/tracegale-get-token.md"

--8<-- "includes/tracegale-add-token.md"

--8<-- "includes/tracegale-upload.md"

</div>

!!! success "It worked if"

    The Serial Monitor shows a line like one of these every minute:

    ``` text
    DBG: main: own server: 200
    DBG: main: own server: sent 45.3 to fuota-example/teensy-001bc9fa/celsius
    ```

## See it arrive

Free test pages in your browser show what your board sends. No account, and nothing to install.

=== "HTTP"

    <div class="steps" markdown>

    1. Open [webhook.site](https://webhook.site). It makes a page only for you, and shows its address as **Your unique URL**.

    1. Put it into the sketch, and upload. The long number is the one of your page.

        ``` cpp title="01_ethernet_http"
        #define OWN_SERVER_HOST "webhook.site"  // without https://
        #define OWN_SERVER_PORT 443
        #define OWN_SERVER_PATH "/1b9d6bcd-bbfd-4b2d-9b5d-ab8dfbbd4bed"
        ```

        ``` cpp title="03_cellular_http"
        #define OWN_SERVER_URL "https://webhook.site/1b9d6bcd-bbfd-4b2d-9b5d-ab8dfbbd4bed"
        ```

    1. Each reading appears on the page, up to 50 of them.

        ![webhook.site, with the page's address and a reading of 45.3 marked](../assets/own-server/http-page.png){ .shot width="640" }

    </div>

    !!! warning "Keep the address to yourself"

        Everybody who has it can open the page. It also shows your board's internet address, and about where it is.

=== "MQTT"

    <div class="steps" markdown>

    1. Open [HiveMQ's web client](https://www.hivemq.com/demos/websocket-client/), and choose **Connect**. If the dot does not turn green, choose it again.

        ![The web client, with its button Connect marked](../assets/own-server/mqtt-connect.png){ .shot width="640" }

    1. Choose **Add New Topic Subscription**. As **Topic**, copy the one that the Serial Monitor shows after `own server: sent 45.3 to`. Then choose **Subscribe**.

        ![The topic of a board, and the button Subscribe, marked](../assets/own-server/mqtt-subscribe.png){ .shot width="640" }

    1. The readings appear under **Messages**, one each minute.

    1. Only with `02_ethernet_mqtt`: under **Publish**, take the same topic, but with `switch` at its end, and the message `1`. Choose **Publish**: pin 2 of the board goes on. `0` turns
       it off.

        ![The topic that ends with switch, the message 1, and the button Publish, marked](../assets/own-server/mqtt-page.png){ .shot width="640" }

    </div>

    !!! warning "Everybody can read and send here"

        It is a public test server. Send nothing that matters, and connect nothing to pin 2 that could do harm.

## Use your own server

<div class="steps" markdown>

1. Change the lines with `OWN_SERVER` at the top of the sketch.

    ![The top of the sketch, with the lines for the own server marked](../assets/own-server/settings.png){ .shot width="640" }

1. Is your server's certificate from **Let's Encrypt**? Then you are done: the examples have its root certificate already. In `02_ethernet_mqtt`, take out the second one: it is only for
   the test server.

1. If not, put the right one into the tab `own_server_ca.h`. Open your server in Chrome or Edge, and click the icon left of the address. Choose **Connection is secure > Certificate is valid >
   Details**. Choose the topmost name there, then **Export**, and save it as *Base64-encoded ASCII, single certificate*. Open that file with a text editor, and copy all of it into the tab.

    ![The tab own_server_ca.h, with the place for the certificate marked](../assets/own-server/certificate.png){ .shot width="640" }

</div>

??? question "Why does it need a certificate?"

    With it, the board knows that it talks to **your** server, and not to somebody in between. Your sketch then needs an update before that certificate ends. The one of Let's Encrypt
    is good until June 2035.

??? failure "It says `no secure connection, Mbed TLS says -0x2700`"

    The certificate in `own_server_ca.h` is not the one that signed your server's, or your server has another name than `OWN_SERVER_HOST`.

??? failure "It says `no secure connection, Mbed TLS says -0x7780`"

    Your server refused. It may want TLS 1.3 only: this library has TLS 1.2. Or it wants a certificate from your board.

??? failure "`own server: 715`, with the modem"

    The modem could not make a secure connection: a wrong certificate, or a wrong name of the server. SIMCom's own numbers begin at 700.

??? question "Why is MQTT over cellular not encrypted?"

    The modem has its own MQTT, but with TLS it failed on ours with every server (`+CMQTTCONNECT: 0,32`). Without TLS it works. To send something that matters, use `03_cellular_http`.

## In your own Ethernet sketch

`FuotaTlsClient` is an Arduino `Client`, so most libraries take it in place of an `EthernetClient`:

``` cpp
#include <FuotaTls.h>
#include <NativeEthernet.h>

static EthernetClient own_network;                            // (1)!
static FuotaTlsClient own_server(own_network, OWN_SERVER_CA);

if (own_server.connect("api.example.com", 443)) {
  own_server.print("GET / HTTP/1.1\r\nHost: api.example.com\r\nConnection: close\r\n\r\n");
}
```

1.  Not the one that Tracegale uses: each connection needs its own.

It always checks the server. It uses up to 60 KB of memory while it is connected, and does not check the certificate's dates, because a Teensy does not always know what day it is.

!!! tip "Stay connected during an update"

    A check-in can take minutes. Let Tracegale call your code meanwhile, as `02_ethernet_mqtt` does:

    ``` cpp
    static void own_server_loop(void) { mqtt.loop(); }
    TRACEGALE_WHILE_WAITING(own_server_loop);
    ```
