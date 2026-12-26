// EXERCISE 2: an update that never says it works.
// This sketch fails on purpose. Do not build your product on it.
//
// 1. Upload 02_serial_update first: that is the good version.
// 2. Send this one as an update: Sketch > Export Compiled Binary, then smpmgr.
// 3. After 5 minutes, or as soon as you unplug the board, the good version comes back.
#define FIRMWARE_VERSION "3.0.0"
#include <FUOTA.h>
#include <FuotaSMP.h>

FuotaSMP smp(Serial);

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  static uint32_t last_blink, last_report;

  smp.poll();

  if (millis() - last_blink >= 1000) {  // slow, to tell it apart
    last_blink = millis();
    digitalToggle(LED_BUILTIN);
  }
  if (millis() - last_report >= 2000) {
    last_report = millis();
    Serial.printf("firmware %s, with FUOTA %s%s, running for %lu s\n", FUOTA.firmware_version(), FUOTA.library_version(),
                  FUOTA.on_trial() ? ", on trial" : "", millis() / 1000);
  }
  // FUOTA.confirm() is missing, on purpose.
}
