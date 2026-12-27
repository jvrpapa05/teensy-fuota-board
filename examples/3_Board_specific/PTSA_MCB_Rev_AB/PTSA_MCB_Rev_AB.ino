// PTSA MCB Rev A/B: updates over a cellular network, with the board's buttons, LEDs, modem power and screen.
// First choose File > Save As, then set it up like 03_tracegale_cellular.
#define FIRMWARE_VERSION "1.0"  // of your firmware, not of the board; each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_token.h
#include "screen.h"            // SH1106 at 0x3C: SDA is pin 18, SCL is pin 19. May be missing

// Teensy pins, and their nets in the schematic
#define PIN_BUTTON_UPDATE 2    // BUTTON_0, LOW when pressed
#define PIN_BUTTON_USER   3    // BUTTON_1, LOW when pressed
#define PIN_LED_RUNNING   33   // LED_MODE: blinks while the sketch runs
#define PIN_LED_TRACEGALE 37   // LED_RTC_GPS: one blink for a check-in, blinks on during a download
#define PIN_MODEM_POWER   23   // SIM_PWR, LOW is off
#define MODEM             Serial7  // SIM_UART: RX7 is pin 28, TX7 is pin 29

#define CRASH_TEST 0           // 1: the 10th press of the user button crashes the board, to test crash reports

// Where the LOG_... lines of this tab come from. To send LOG_DBG too: LOG_MODULE_REGISTER(main, LOG_LEVEL_DBG);
LOG_MODULE_REGISTER(main);

struct button {
  int pin;
  bool was_pressed;
};

FuotaTracegale tracegale(MODEM, TRACEGALE_CONF);
static uint8_t modem_rx_buffer[4096];
static struct button update_button = {PIN_BUTTON_UPDATE}, user_button = {PIN_BUTTON_USER};
static const char *status = "starting";
static bool modem_ready, check_requested;
static uint32_t user_presses, check_in_start;

// True once per press. The board debounces the buttons in hardware.
static bool button_pressed(struct button *button) {
  bool pressed = digitalRead(button->pin) == LOW;
  bool is_new_press = pressed && !button->was_pressed;
  button->was_pressed = pressed;
  return is_new_press;
}

#if CRASH_TEST
static int *volatile last_reading;  // the mistake: it never gets an address

__attribute__((noinline)) static void save_reading(int *reading) {
  *reading = 234;                // crashes here
}
#endif

// Buttons, LEDs and screen. Also runs during a check-in: keep it quick, and off the modem.
static void run_background_tasks(void) {
  static uint32_t last_screen;
  uint32_t size = tracegale.download_size();  // 0 when there is no download

  digitalWrite(PIN_LED_RUNNING, millis() / 500 % 2);
  if (size) digitalWrite(PIN_LED_TRACEGALE, millis() / 100 % 2);
  else digitalWrite(PIN_LED_TRACEGALE, millis() - check_in_start < 300);

  if (button_pressed(&update_button)) {
    LOG_INF("button: check for an update");
    check_requested = true;
  }
  if (button_pressed(&user_button)) {
    LOG_INF("button: user, %lu", ++user_presses);  // your own code
#if CRASH_TEST
    if (user_presses == 10) save_reading(last_reading);
#endif
  }

  if (millis() - last_screen >= 250) {
    last_screen = millis();
    screen_print(0, "PTSA MCB");
    screen_print(1, "firmware %s", FUOTA.firmware_version());
    screen_print(2, "%s", tracegale.serial());
    if (size) screen_print(3, "downloading %lu%%", 100 * tracegale.downloaded() / size);
    else screen_print(3, "%s", status);
    screen_print(5, "button: %lu", user_presses);
  }
  screen_update();
}

static void delay_with_background_tasks(uint32_t milliseconds) {
  uint32_t start = millis();
  while (millis() - start < milliseconds) run_background_tasks();
}

// The modem needs some 15 seconds after power-on.
static void modem_wait_ready(void) {
  uint32_t start = millis();
  status = "starting modem";
  MODEM.setTimeout(500);
  while (!modem_ready && millis() - start < 60000) {
    run_background_tasks();
    MODEM.print("AT\r");
    modem_ready = MODEM.find("OK");
  }
  if (modem_ready) LOG_INF("modem: ready");
  else LOG_ERR("modem: no answer");
}

static void modem_restart(void) {
  LOG_WRN("modem: off and on");
  modem_ready = false;
  status = "modem off";
  digitalWrite(PIN_MODEM_POWER, LOW);
  delay_with_background_tasks(5000);
  digitalWrite(PIN_MODEM_POWER, HIGH);
  modem_wait_ready();
}

static void check_in(void) {
  static int failures;
  status = "checking in";
  check_in_start = millis();
  run_background_tasks();          // switches the LED on
  bool online = tracegale.check_in();  // also downloads an update
  status = online ? "online" : tracegale.error();
  if (!online) LOG_ERR("check-in: %s", status);
  LOG_DBG("check-in: %lu ms", millis() - check_in_start);
  modem_ready |= online;
  failures = online ? 0 : failures + 1;
  if (failures == 5) {
    failures = 0;
    modem_restart();
  }
  check_requested = false;
}

void setup() {
  digitalWriteFast(PIN_MODEM_POWER, HIGH);  // before pinMode, so that the modem stays on
  pinMode(PIN_MODEM_POWER, OUTPUT);
  pinMode(PIN_LED_RUNNING, OUTPUT);
  pinMode(PIN_LED_TRACEGALE, OUTPUT);
  pinMode(PIN_BUTTON_UPDATE, INPUT);        // the board has pull-ups
  pinMode(PIN_BUTTON_USER, INPUT);

  Serial.begin(115200);
  MODEM.begin(115200);
  MODEM.addMemoryForRead(modem_rx_buffer, sizeof(modem_rx_buffer));
  tracegale.log = &Serial;                  // shows each step
  tracegale.interval_seconds = 600;
  tracegale.while_waiting = run_background_tasks;
  tracegale.restart_modem = modem_restart;
  // LOG_... shows on the Serial Monitor, and in the web app after a check-in.
  LOG_INF("started, firmware %s", FUOTA.firmware_version());
  modem_wait_ready();
}

void loop() {
  run_background_tasks();

  // Your own code. It must be done with the modem here.

  if (tracegale.due() || check_requested) check_in();
  if (tracegale.update_ready()) {
    status = "installing update";
    delay_with_background_tasks(1000);
    FUOTA.restart();
  }
}
