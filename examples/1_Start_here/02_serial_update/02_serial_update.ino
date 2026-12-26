// Blink that can be updated over USB serial with the standard MCUboot tool smpmgr.
#define FUOTA_VERSION "1.0.0"  // raise it for every update
#include <FUOTA.h>
#include <FuotaSMP.h>

#ifndef BLINK_MS
#define BLINK_MS 500  // change it, build with a higher version, and send the new update.bin
#endif

FuotaSMP smp(Serial);

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  static uint32_t lastBlink, lastReport;

  smp.poll();

  if (millis() - lastBlink >= BLINK_MS) {
    lastBlink = millis();
    digitalToggle(LED_BUILTIN);
  }
  if (millis() - lastReport >= 2000) {
    lastReport = millis();
    Serial.printf("version %s%s\n", FUOTA.version(), FUOTA.onTrial() ? ", on trial" : "");
  }

  // A real sketch confirms when it has done its job once, such as reaching its server.
  if (millis() > 10000 && FUOTA.onTrial() && FUOTA.confirm()) {
    Serial.println("confirmed: this version stays");
  }
}
