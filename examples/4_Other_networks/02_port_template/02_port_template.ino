// Updates from a Tracegale server through your own modem or network. Fill in the functions in
// the tab my_port.h. This sketch then tries them one by one, and says which one is wrong.
// Set it up like 03_tracegale_cellular: save it, add tracegale.conf, and paste your token.
#define FIRMWARE_VERSION "1.0"    // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_board.h
#include "my_port.h"

#define TEST_PORT 1            // 0: when all functions work

TRACEGALE_LOG(Serial);         // shows each step
TRACEGALE_INTERVAL_SECONDS(600);

FuotaTracegale tracegale(my_port, TRACEGALE_CONF);

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  while (!Serial && millis() < 5000) {}  // for the Serial Monitor
  my_begin();
#if TEST_PORT
  Serial.printf("FUOTA %s, encryption: %s\n", FUOTA.library_version(), tracegale.tls_version());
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
