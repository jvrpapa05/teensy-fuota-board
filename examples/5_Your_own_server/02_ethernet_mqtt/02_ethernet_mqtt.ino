// Your own MQTT server next to Tracegale, over the Teensy 4.1's own Ethernet.
// Every minute it sends the Teensy's temperature to your server, and it switches pin 2 when a message comes. Your connection stays
// open all the time, also while Tracegale downloads an update.
//
// Install the library PubSubClient first: Tools > Manage Libraries.
// It works at once with a public test server, where EVERYBODY can read and send. Then put in yours, with its certificate in
// own_server_ca.h. Set up Tracegale like 01_ethernet: save it, add tracegale.conf, and paste your token.
#define FIRMWARE_VERSION "1.0"    // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include <FuotaTls.h>          // secure connections
#include <NativeEthernet.h>
#include <PubSubClient.h>
#include "own_server_ca.h"
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_board.h

#define OWN_SERVER_HOST "broker.hivemq.com"
#define OWN_SERVER_PORT 8883
#define OWN_SERVER_USER ""     // empty: without
#define OWN_SERVER_PASSWORD ""
#define SEND_INTERVAL_MS 60000
#define PIN_OUTPUT 2           // "1" to fuota-example/<board>/switch turns it on, "0" off

LOG_MODULE_REGISTER(main);     // where the LOG_... lines of this tab come from
TRACEGALE_LOG(Serial);         // shows each step
TRACEGALE_INTERVAL_SECONDS(600);

static EthernetClient tracegale_network, own_network;  // two connections, so two of these
static FuotaTlsClient own_server(own_network, OWN_SERVER_CA);
static PubSubClient mqtt(own_server);
FuotaTracegale tracegale(fuota_tls(tracegale_network), TRACEGALE_CONF);

static char board_name[20], topic_celsius[60], topic_switch[60];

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

// Your server has sent a message.
static void message_received(char *topic, uint8_t *data, unsigned int length) {
  if (strcmp(topic, topic_switch) != 0 || length != 1) return;
  digitalWrite(PIN_OUTPUT, data[0] == '1');
  LOG_DBG("own server: switch %c", data[0]);  // only on the Serial Monitor
}

// Connects again when the connection is gone, but not more than once in 10 seconds.
static bool own_server_ready(void) {
  static uint32_t last_try = -10000;
  if (mqtt.connected()) return true;
  if (millis() - last_try < 10000) return false;
  bool works = OWN_SERVER_USER[0] ? mqtt.connect(board_name, OWN_SERVER_USER, OWN_SERVER_PASSWORD) : mqtt.connect(board_name);
  if (works) works = mqtt.subscribe(topic_switch);
  if (works) LOG_INF("own server: connected");
  else LOG_WRN("own server: no connection, state %d", mqtt.state());
  last_try = millis();
  return works;
}

// Tracegale calls this while it waits for its server. So your connection stays alive during a long download.
static void own_server_loop(void) { mqtt.loop(); }
TRACEGALE_WHILE_WAITING(own_server_loop);

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(PIN_OUTPUT, OUTPUT);
  Serial.begin(115200);
  snprintf(board_name, sizeof(board_name), "teensy-%08lx", HW_OCOTP_MAC0);  // each board needs a name of its own
  snprintf(topic_celsius, sizeof(topic_celsius), "fuota-example/%s/celsius", board_name);
  snprintf(topic_switch, sizeof(topic_switch), "fuota-example/%s/switch", board_name);
  mqtt.setServer(OWN_SERVER_HOST, OWN_SERVER_PORT);
  mqtt.setCallback(message_received);
}

void loop() {
  static uint32_t last_sent = -SEND_INTERVAL_MS;
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);
  if (!network_ready()) return;

  // Your server.
  if (own_server_ready()) {
    mqtt.loop();
    if (millis() - last_sent >= SEND_INTERVAL_MS) {
      char text[10];
      last_sent = millis();
      snprintf(text, sizeof(text), "%.1f", tempmonGetTemp());
      mqtt.publish(topic_celsius, text);
      LOG_DBG("own server: sent %s to %s", text, topic_celsius);
    }
  }

  // Tracegale.
  if (tracegale.due()) tracegale.check_in();
  if (tracegale.update_ready()) FUOTA.restart();
}
