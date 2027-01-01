// A finished port to learn from: the SIM7600, with nothing but AT commands. The library has a
// driver of its own for this modem, so use 03_tracegale_cellular if you only want updates.
// Set it up like 03_tracegale_cellular: save it, add tracegale.conf, and paste your token.
#define FIRMWARE_VERSION "1.0"    // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_board.h

#define MODEM Serial7          // RX7 is pin 28, TX7 is pin 29
#include "sim7600_port.h"

#define TEST_PORT 0            // 1: try the functions one by one

TRACEGALE_LOG(Serial);         // shows each step
TRACEGALE_INTERVAL_SECONDS(600);

FuotaTracegale tracegale(sim7600_port, TRACEGALE_CONF);
static uint8_t modem_rx_buffer[4096];

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  MODEM.begin(115200);
  MODEM.addMemoryForRead(modem_rx_buffer, sizeof(modem_rx_buffer));
#if TEST_PORT
  while (!Serial && millis() < 5000) {}  // for the Serial Monitor
  tracegale.test_port(Serial);
#endif
}

void loop() {
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);
#if !TEST_PORT
  if (tracegale.due()) tracegale.check_in();
  if (tracegale.update_ready()) FUOTA.restart();
#endif
}
