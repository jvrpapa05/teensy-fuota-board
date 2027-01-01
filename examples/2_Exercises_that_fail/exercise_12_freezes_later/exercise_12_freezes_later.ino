// EXERCISE 12: an update that works at first, and freezes after it was accepted.
// This sketch fails on purpose. Do not build your product on it, and do not press Upload.
//
// Here the old version does NOT come back, because the board has reached the server and kept the new one. Two things save it:
// a watchdog that restarts a frozen board, and a check-in at the very start, where it can still get a better version.
//
// First choose File > Save As, then set it up like 01_ethernet or 03_tracegale_cellular. Keep a USB cable ready.
// 1. In the web app, put this ONE board into a cohort of its own.
// 2. Here: Sketch > Export Compiled Binary. Upload the two files in the web app, and roll them out to that cohort only.
// 3. The board checks in and keeps the update. 20 seconds later it freezes: the LED stays as it is.
// 4. A minute later the watchdog restarts it. It checks in, freezes, restarts, and so on.
// 5. Send your own sketch in the same way, with a version above 12.0.0. The board gets it at its next start.
#define FIRMWARE_VERSION "12.0.0"
#define USE_ETHERNET 1         // 0: a SIM7600 on Serial7

#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_board.h
#if USE_ETHERNET
#include <FuotaTls.h>
#include <NativeEthernet.h>
static EthernetClient network;
#define CONNECTION fuota_tls(network)
#else
#define CONNECTION Serial7     // RX7 is pin 28, TX7 is pin 29
static uint8_t modem_rx_buffer[4096];
#endif

#define WATCHDOG_SECONDS 60    // up to 128

LOG_MODULE_REGISTER(main);     // where the LOG_... lines of this tab come from
TRACEGALE_LOG(Serial);         // shows each step
TRACEGALE_INTERVAL_SECONDS(60);

FuotaTracegale tracegale(CONNECTION, TRACEGALE_CONF);

// The chip's first watchdog. If nobody feeds it for so long, it restarts the board. FUOTA uses another one, and only until
// an update is confirmed.
static void watchdog_start(void) {
  WDOG1_WMCR = 0;
  WDOG1_WCR = WDOG_WCR_WT(WATCHDOG_SECONDS * 2 - 1) | WDOG_WCR_WDA | WDOG_WCR_SRS | WDOG_WCR_WDE;  // cannot be turned off again
}

static void watchdog_feed(void) {
  __disable_irq();
  WDOG1_WSR = 0x5555;
  WDOG1_WSR = 0xAAAA;
  __enable_irq();
}

TRACEGALE_WHILE_WAITING(watchdog_feed);  // a check-in with an update can take minutes

static void network_start(void) {
#if USE_ETHERNET
  uint8_t mac[6];
  for (int i = 0; i < 2; i++) mac[i] = HW_OCOTP_MAC1 >> (8 - 8 * i);  // the Teensy's own
  for (int i = 0; i < 4; i++) mac[i + 2] = HW_OCOTP_MAC0 >> (24 - 8 * i);
  while (!Ethernet.begin(mac, 10000)) watchdog_feed();
#else
  Serial7.begin(115200);
  Serial7.addMemoryForRead(modem_rx_buffer, sizeof(modem_rx_buffer));
#endif
}

static void check_in(void) {
  tracegale.check_in();                          // also downloads an update
  if (tracegale.update_ready()) FUOTA.restart();  // installs it
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  watchdog_start();
  network_start();
  check_in();  // before your own code, so that a mistake in that cannot keep a better version away
}

void loop() {
  static uint32_t checked_in = millis();
  watchdog_feed();
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);
  if (tracegale.due()) check_in();
  if (!FUOTA.on_trial() && millis() - checked_in > 20000) {
    LOG_WRN("now it freezes, on purpose");
    while (1) ;                // the mistake: nobody feeds the watchdog any more
  }
}
