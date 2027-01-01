// Your own web server next to Tracegale, over the Teensy 4.1's own Ethernet.
// Every minute it sends the Teensy's temperature to your server, as JSON over HTTPS.
//
// It works at once with a public test server, which only sends back what it gets. Then put in yours, with its certificate in
// own_server_ca.h. Set up Tracegale like 01_ethernet: save it, add tracegale.conf, and paste your token.
#define FIRMWARE_VERSION "1.0"    // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include <FuotaTls.h>          // secure connections
#include <NativeEthernet.h>
#include "own_server_ca.h"
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_board.h

#define OWN_SERVER_HOST "postman-echo.com"  // without https://
#define OWN_SERVER_PORT 443
#define OWN_SERVER_PATH "/post"
#define SEND_INTERVAL_MS 60000

LOG_MODULE_REGISTER(main);     // where the LOG_... lines of this tab come from
TRACEGALE_LOG(Serial);         // shows each step
TRACEGALE_INTERVAL_SECONDS(600);

static EthernetClient tracegale_network, own_network;  // two connections, so two of these
static FuotaTlsClient own_server(own_network, OWN_SERVER_CA);
FuotaTracegale tracegale(fuota_tls(tracegale_network), TRACEGALE_CONF);

// Gets an address from the router. Again and again, so the cable may come later.
static bool network_ready(void) {
  static bool ready;
  uint8_t mac[6];
  if (ready) {
    Ethernet.maintain();
    return true;
  }
  for (int i = 0; i < 2; i++) mac[i] = HW_OCOTP_MAC1 >> (8 - 8 * i);  // the Teensy's own
  for (int i = 0; i < 4; i++) mac[i + 2] = HW_OCOTP_MAC0 >> (24 - 8 * i);
  ready = Ethernet.begin(mac, 10000);
  if (!ready) LOG_DBG("network: no address. Is the cable in?");  // only on the Serial Monitor
  return ready;
}

// Sends one reading. Returns the server's answer, such as 200, or 0 without one.
static int send_reading(float celsius) {
  char body[40], line[80] = "";
  int length = snprintf(body, sizeof(body), "{\"celsius\":%.1f}", celsius);
  if (!own_server.connect(OWN_SERVER_HOST, OWN_SERVER_PORT)) return 0;
  own_server.printf("POST " OWN_SERVER_PATH " HTTP/1.1\r\nHost: " OWN_SERVER_HOST "\r\nContent-Type: application/json\r\n"
                    "Content-Length: %d\r\nConnection: close\r\n\r\n%s", length, body);
  own_server.setTimeout(10000);
  own_server.readBytesUntil('\n', line, sizeof(line) - 1);  // HTTP/1.1 200 OK
  own_server.stop();
  return strncmp(line, "HTTP/1.", 7) == 0 ? atoi(line + 9) : 0;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  static uint32_t last_sent = -SEND_INTERVAL_MS;
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);
  if (!network_ready()) return;

  // Your server.
  if (millis() - last_sent >= SEND_INTERVAL_MS) {
    last_sent = millis();
    int status = send_reading(tempmonGetTemp());
    if (status / 100 == 2) LOG_DBG("own server: %d", status);  // only on the Serial Monitor
    else LOG_WRN("own server: %d", status);                    // also in the web app
  }

  // Tracegale.
  if (tracegale.due()) tracegale.check_in();
  if (tracegale.update_ready()) FUOTA.restart();
}
