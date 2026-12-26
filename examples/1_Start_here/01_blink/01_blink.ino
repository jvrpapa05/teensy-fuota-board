// The smallest proof that a sketch runs from slot0: the LED blinks, and USB serial
// shows millis() counting and the address the sketch was started from.
#include <FUOTA.h>

#ifndef BLINK_MS
#define BLINK_MS 500
#endif

FLASHMEM void functionInFlash() {}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  digitalToggle(LED_BUILTIN);
  Serial.printf("millis=%lu, code in flash at %p (%s)\n", millis(), (void *)functionInFlash,
                (uint32_t)functionInFlash >= 0x60040000 ? "slot0, by MCUboot" : "normal Arduino build");
  delay(BLINK_MS);
}
