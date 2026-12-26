// A finished port to learn from: the SIM7600, with nothing but AT commands. The library has a
// driver of its own for this modem, so use 03_tracegale_cellular if you only want updates.
// Set it up like 03_tracegale_cellular: save it, add tracegale.conf, and paste your token.
#define FUOTA_VERSION "1.0"    // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_token.h

#define MODEM Serial7          // RX7 is pin 28, TX7 is pin 29
#include "sim7600_port.h"

#define TEST_PORT 0            // 1: try the functions one by one

FuotaTracegale tracegale(sim7600Port, TRACEGALE_CONF);
static uint8_t modemRxBuffer[4096];

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  MODEM.begin(115200);
  MODEM.addMemoryForRead(modemRxBuffer, sizeof(modemRxBuffer));
  tracegale.log = &Serial;
  tracegale.intervalSeconds = 600;
#if TEST_PORT
  while (!Serial && millis() < 5000) {}  // for the Serial Monitor
  tracegale.testPort(Serial);
#endif
}

void loop() {
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);
#if !TEST_PORT
  if (tracegale.due()) tracegale.checkIn();
  if (tracegale.updateReady()) FUOTA.restart();
#endif
}
