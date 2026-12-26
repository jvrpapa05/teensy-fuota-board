// EXERCISE 3: an update that hangs.
// This sketch fails on purpose. Do not build your product on it.
//
// 1. Upload 02_serial_update first: that is the good version.
// 2. Send this one as an update: Sketch > Export Compiled Binary, then smpmgr.
// 3. The LED stays on and nothing else happens. After 5 minutes the good version comes back.
#define FIRMWARE_VERSION "4.0.0"
#include <FUOTA.h>

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  while (1) ;
}

void loop() {}
