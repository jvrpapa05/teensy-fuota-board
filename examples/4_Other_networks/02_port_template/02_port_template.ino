// Updates from a Tracegale server through your own modem or network. Fill in the functions in
// the tab my_port.h. This sketch then tries them one by one, and says which one is wrong.
// Set it up like 03_tracegale_cellular: save it, add tracegale.conf, and paste your token.
#define FUOTA_VERSION "1.0"    // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_token.h
#include "my_port.h"

#define TEST_PORT 1            // 0: when all functions work

FuotaTracegale tracegale(myPort, TRACEGALE_CONF);

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  while (!Serial && millis() < 5000) {}  // for the Serial Monitor
  myBegin();
  tracegale.log = &Serial;
  tracegale.intervalSeconds = 600;
#if TEST_PORT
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
