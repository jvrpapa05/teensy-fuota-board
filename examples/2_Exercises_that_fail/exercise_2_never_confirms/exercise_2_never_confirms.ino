// EXERCISE 2: an update that never says it works.
// This sketch fails on purpose. Do not build your product on it.
//
// 1. Upload 02_serial_update first: that is the good version.
// 2. Send this one as an update: Sketch > Export Compiled Binary, then smpmgr.
// 3. After 5 minutes, or as soon as you unplug the board, the good version comes back.
#define FUOTA_VERSION "3.0.0"
#include <FUOTA.h>
#include <FuotaSMP.h>

FuotaSMP smp(Serial);

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  static uint32_t lastBlink, lastReport;

  smp.poll();

  if (millis() - lastBlink >= 1000) {  // slow, to tell it apart
    lastBlink = millis();
    digitalToggle(LED_BUILTIN);
  }
  if (millis() - lastReport >= 2000) {
    lastReport = millis();
    Serial.printf("version %s%s, running for %lu s\n", FUOTA.version(), FUOTA.onTrial() ? ", on trial" : "",
                  millis() / 1000);
  }
  // FUOTA.confirm() is missing, on purpose.
}
