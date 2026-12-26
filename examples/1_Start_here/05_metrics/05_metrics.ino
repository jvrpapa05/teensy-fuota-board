// Your own measurements as charts in the Tracegale web app.
// Set it up like 03_tracegale_cellular. It needs no sensor: it measures the Teensy's own
// temperature, and counts how often you touch pin 2 with a wire from GND.
#define FUOTA_VERSION "1.0"  // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_token.h

#define MODEM Serial7          // RX7 is pin 28, TX7 is pin 29
#define PIN_BUTTON 2           // a button to GND, or a wire
#define MEASURE_INTERVAL_MS 10000

// A gauge is a reading: the latest one is sent. A counter adds up: what was added is sent.
// Values are whole numbers, so the unit is a tenth of a degree: 453 is 45.3 °C.
TRACEGALE_METRIC_GAUGE_DEFINE(cpu_temperature_c10);
TRACEGALE_METRIC_COUNTER_DEFINE(button_presses);

FuotaTracegale tracegale(MODEM, TRACEGALE_CONF);
static uint8_t modemRxBuffer[4096];

// An interrupt, so that no press is missed during a check-in.
static void buttonPressed(void) {
  static uint32_t lastPress;
  if (millis() - lastPress < 50) return;  // the contact bounces
  lastPress = millis();
  TRACEGALE_METRIC_ADD(button_presses, 1);
}

static void measure(void) {
  int temperature = tempmonGetTemp() * 10;
  TRACEGALE_METRIC_SET(cpu_temperature_c10, temperature);
  Serial.printf("temperature: %d.%d C\n", temperature / 10, temperature % 10);
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PIN_BUTTON), buttonPressed, FALLING);
  Serial.begin(115200);
  MODEM.begin(115200);
  MODEM.addMemoryForRead(modemRxBuffer, sizeof(modemRxBuffer));
  tracegale.log = &Serial;
  tracegale.intervalSeconds = 600;  // one point in the chart every 10 minutes
  measure();
}

void loop() {
  static uint32_t lastMeasurement;
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);

  if (millis() - lastMeasurement >= MEASURE_INTERVAL_MS) {
    lastMeasurement = millis();
    measure();
  }

  if (tracegale.due()) tracegale.checkIn();        // sends the metrics too
  if (tracegale.updateReady()) FUOTA.restart();
}
