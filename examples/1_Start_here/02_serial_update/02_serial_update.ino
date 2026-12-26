// Blink that can be updated over USB serial with the standard MCUboot tool smpmgr.
#define FIRMWARE_VERSION "1.0.0"  // raise it for every update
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
  static uint32_t last_blink, last_report;

  smp.poll();

  if (millis() - last_blink >= BLINK_MS) {
    last_blink = millis();
    digitalToggle(LED_BUILTIN);
  }
  if (millis() - last_report >= 2000) {
    last_report = millis();
    Serial.printf("firmware %s, with FUOTA %s%s\n", FUOTA.firmware_version(), FUOTA.library_version(),
                  FUOTA.on_trial() ? ", on trial" : "");
  }

  // A real sketch confirms when it has done its job once, such as reaching its server.
  if (millis() > 10000 && FUOTA.on_trial() && FUOTA.confirm()) {
    Serial.println("confirmed: this version stays");
  }
}
