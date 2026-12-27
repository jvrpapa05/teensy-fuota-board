// Updates over a cellular network from a Tracegale server, with a SIM7600.
//
// Before the first Upload ("Cellular updates" in the documentation explains it):
//   1. File > Save As.
//   2. Put tracegale.conf into the new folder.
//   3. Paste your token into the tab tracegale_token.h.
#define FIRMWARE_VERSION "1.0"  // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from 2 and 3

#define MODEM Serial7          // RX7 is pin 28, TX7 is pin 29

LOG_MODULE_REGISTER(main);     // where the LOG_... lines of this tab come from

FuotaTracegale tracegale(MODEM, TRACEGALE_CONF);
static uint8_t modem_rx_buffer[4096];

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  MODEM.begin(115200);
  MODEM.addMemoryForRead(modem_rx_buffer, sizeof(modem_rx_buffer));
  tracegale.log = &Serial;            // shows each step
  tracegale.interval_seconds = 600;
  LOG_INF("started, firmware %s", FUOTA.firmware_version());  // also in the web app, after a check-in
}

void loop() {
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);

  // Your own code. It must be done with the modem here.

  if (tracegale.due()) tracegale.check_in();        // also downloads an update
  if (tracegale.update_ready()) FUOTA.restart();    // installs it
}
