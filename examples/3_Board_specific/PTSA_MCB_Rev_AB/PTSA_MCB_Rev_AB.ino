// PTSA MCB Rev A/B: updates over a cellular network, with the board's buttons, LEDs, modem power and screen.
// First choose File > Save As, then set it up like 03_tracegale_cellular.
#define FUOTA_VERSION "1.0"  // of your firmware, not of the board; each build adds a number: 1.0.0, 1.0.1, ...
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

struct button {
  int pin;
  bool wasPressed;
};

FuotaTracegale tracegale(MODEM, TRACEGALE_CONF);
static uint8_t modemRxBuffer[4096];
static struct button updateButton = {PIN_BUTTON_UPDATE}, userButton = {PIN_BUTTON_USER};
static const char *status = "starting";
static bool modemReady, checkRequested;
static uint32_t userPresses, checkInStart;

// True once per press. The board debounces the buttons in hardware.
static bool buttonPressed(struct button *button) {
  bool pressed = digitalRead(button->pin) == LOW;
  bool isNewPress = pressed && !button->wasPressed;
  button->wasPressed = pressed;
  return isNewPress;
}

#if CRASH_TEST
static int *volatile lastReading;  // the mistake: it never gets an address

__attribute__((noinline)) static void saveReading(int *reading) {
  *reading = 234;                // crashes here
}
#endif

// Buttons, LEDs and screen. Also runs during a check-in: keep it quick, and off the modem.
static void runBackgroundTasks(void) {
  static uint32_t lastScreen;
  uint32_t size = tracegale.downloadSize();  // 0 when there is no download

  digitalWrite(PIN_LED_RUNNING, millis() / 500 % 2);
  if (size) digitalWrite(PIN_LED_TRACEGALE, millis() / 100 % 2);
  else digitalWrite(PIN_LED_TRACEGALE, millis() - checkInStart < 300);

  if (buttonPressed(&updateButton)) {
    LOG_INF("button: check for an update");
    checkRequested = true;
  }
  if (buttonPressed(&userButton)) {
    LOG_INF("button: user, %lu", ++userPresses);  // your own code
#if CRASH_TEST
    if (userPresses == 10) saveReading(lastReading);
#endif
  }

  if (millis() - lastScreen >= 250) {
    lastScreen = millis();
    screenPrint(0, "PTSA MCB");
    screenPrint(1, "firmware %s", FUOTA.version());
    screenPrint(2, "%s", tracegale.serial());
    if (size) screenPrint(3, "downloading %lu%%", 100 * tracegale.downloaded() / size);
    else screenPrint(3, "%s", status);
    screenPrint(5, "button: %lu", userPresses);
  }
  screenUpdate();
}

static void delayWithBackgroundTasks(uint32_t milliseconds) {
  uint32_t start = millis();
  while (millis() - start < milliseconds) runBackgroundTasks();
}

// The modem needs some 15 seconds after power-on.
static void modemWaitReady(void) {
  uint32_t start = millis();
  status = "starting modem";
  MODEM.setTimeout(500);
  while (!modemReady && millis() - start < 60000) {
    runBackgroundTasks();
    MODEM.print("AT\r");
    modemReady = MODEM.find("OK");
  }
  if (modemReady) LOG_INF("modem: ready");
  else LOG_ERR("modem: no answer");
}

static void modemRestart(void) {
  LOG_WRN("modem: off and on");
  modemReady = false;
  status = "modem off";
  digitalWrite(PIN_MODEM_POWER, LOW);
  delayWithBackgroundTasks(5000);
  digitalWrite(PIN_MODEM_POWER, HIGH);
  modemWaitReady();
}

static void checkIn(void) {
  static int failures;
  status = "checking in";
  checkInStart = millis();
  runBackgroundTasks();          // switches the LED on
  bool online = tracegale.checkIn();  // also downloads an update
  status = online ? "online" : tracegale.error();
  if (!online) LOG_ERR("check-in: %s", status);
  LOG_DBG("check-in: %lu ms", millis() - checkInStart);
  modemReady |= online;
  failures = online ? 0 : failures + 1;
  if (failures == 5) {
    failures = 0;
    modemRestart();
  }
  checkRequested = false;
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
  MODEM.addMemoryForRead(modemRxBuffer, sizeof(modemRxBuffer));
  tracegale.log = &Serial;                  // shows each step
  tracegale.intervalSeconds = 600;
  tracegale.whileWaiting = runBackgroundTasks;
  tracegale.restartModem = modemRestart;
  // LOG_... shows on the Serial Monitor, and in the web app after a check-in. LOG_DBG only
  // with tracegale.logLevel = LOG_LEVEL_DBG;
  LOG_INF("started, firmware %s", FUOTA.version());
  modemWaitReady();
}

void loop() {
  runBackgroundTasks();

  // Your own code. It must be done with the modem here.

  if (tracegale.due() || checkRequested) checkIn();
  if (tracegale.updateReady()) {
    status = "installing update";
    delayWithBackgroundTasks(1000);
    FUOTA.restart();
  }
}
