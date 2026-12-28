// Exercise 8: crashes on purpose at the 10th press of a button, and reports it to Tracegale.
// First choose File > Save As, then set it up like 03_tracegale_cellular.
#define FIRMWARE_VERSION "8.0.0"
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_token.h

// The pins of the PTSA MCB Rev A/B. Change them for another board.
#define PIN_BUTTON      3      // LOW when pressed
#define PIN_MODEM_POWER 23     // LOW is off
#define MODEM           Serial7

LOG_MODULE_REGISTER(main);     // where the LOG_... lines of this tab come from
TRACEGALE_LOG(Serial);         // shows each step
TRACEGALE_INTERVAL_SECONDS(60);

FuotaTracegale tracegale(MODEM, TRACEGALE_CONF);
static uint8_t modem_rx_buffer[4096];
static int *volatile last_reading;  // the mistake: it never gets an address

__attribute__((noinline)) static void save_reading(int *reading) {
  *reading = 234;              // crashes here
}

static void check_button(void) {
  static bool was_pressed;
  static int presses;
  bool pressed = digitalRead(PIN_BUTTON) == LOW;
  if (pressed && !was_pressed) {
    presses++;
    LOG_WRN("button: %d of 10", presses);
    if (presses == 10) save_reading(last_reading);
  }
  was_pressed = pressed;
}

TRACEGALE_WHILE_WAITING(check_button);  // also during a check-in

void setup() {
  digitalWriteFast(PIN_MODEM_POWER, HIGH);  // before pinMode, so that the modem stays on
  pinMode(PIN_MODEM_POWER, OUTPUT);
  pinMode(PIN_BUTTON, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  MODEM.begin(115200);
  MODEM.addMemoryForRead(modem_rx_buffer, sizeof(modem_rx_buffer));
}

void loop() {
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);
  check_button();
  if (tracegale.due()) tracegale.check_in();
  if (tracegale.update_ready()) FUOTA.restart();
}
