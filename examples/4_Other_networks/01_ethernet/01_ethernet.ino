// Updates from a Tracegale server over the Teensy 4.1's own Ethernet: no modem, and nothing to
// install. You need PJRC's Ethernet kit and a network cable.
// Set it up like 03_tracegale_cellular: save it, add tracegale.conf, and paste your token.
#define FIRMWARE_VERSION "1.0"    // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include <FuotaTls.h>          // secure connections
#include <NativeEthernet.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_token.h

static EthernetClient network; // for Wi-Fi, the Client of your Wi-Fi library

#define TEST_PORT 0            // 1: try the connection step by step, and say what is wrong

LOG_MODULE_REGISTER(main);     // where the LOG_... lines of this tab come from
TRACEGALE_LOG(Serial);         // shows each step
TRACEGALE_INTERVAL_SECONDS(600);

FuotaTracegale tracegale(fuota_tls(network), TRACEGALE_CONF);

// Gets an address from the router. Again and again, so the cable may come later.
static bool network_ready(void) {
  static bool ready, is_missing;
  uint8_t mac[6];
  if (ready) {
    Ethernet.maintain();
    return true;
  }
  for (int i = 0; i < 2; i++) mac[i] = HW_OCOTP_MAC1 >> (8 - 8 * i);  // the Teensy's own
  for (int i = 0; i < 4; i++) mac[i + 2] = HW_OCOTP_MAC0 >> (24 - 8 * i);
  ready = Ethernet.begin(mac, 10000);
  if (ready) LOG_INF("network: %d.%d.%d.%d", Ethernet.localIP()[0], Ethernet.localIP()[1], Ethernet.localIP()[2], Ethernet.localIP()[3]);
  else if (!is_missing) LOG_WRN("network: no address. Is the cable in?");  // later also in the web app, once
  else LOG_DBG("network: still no address. Is the cable in?");             // only on the Serial Monitor
  is_missing = !ready;
  return ready;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  LOG_INF("started, firmware %s, with FUOTA %s and %s", FUOTA.firmware_version(), FUOTA.library_version(), tracegale.tls_version());
}

void loop() {
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);

  // Your own code.

#if TEST_PORT
  static bool tested;
  if (!tested && network_ready()) tested = tracegale.test_port(Serial);
  delay(1000);
#else
  if (tracegale.due() && network_ready()) tracegale.check_in();
#endif
  if (tracegale.update_ready()) FUOTA.restart();
}
