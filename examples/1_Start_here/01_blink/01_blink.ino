// The smallest proof that a sketch runs from slot0: the LED blinks, and USB serial
// shows millis() counting and the address the sketch was started from.
#include <FUOTA.h>

#ifndef BLINK_MS
#define BLINK_MS 500
#endif

FLASHMEM void function_in_flash() {}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
}

void loop() {
  digitalToggle(LED_BUILTIN);
  Serial.printf("millis=%lu, code in flash at %p (%s), FUOTA %s\n", millis(), (void *)function_in_flash,
                (uint32_t)function_in_flash >= 0x60040000 ? "slot0, by MCUboot" : "normal Arduino build",
                FUOTA.library_version());
  delay(BLINK_MS);
}
