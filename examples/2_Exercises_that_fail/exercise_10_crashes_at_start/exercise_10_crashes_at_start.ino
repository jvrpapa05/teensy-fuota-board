// EXERCISE 10: an update that crashes at every start.
// This sketch fails on purpose. Do not build your product on it, and do not press Upload.
//
// You need a board on which your own sketch with Tracegale works, and a USB cable, just in case.
// 1. In the web app, put this ONE board into a cohort of its own.
// 2. Here: Sketch > Export Compiled Binary. Upload the two files in the web app, and roll them out to that cohort only.
// 3. The LED goes on for some 8 seconds, and then your own version is back. At its next check-in the web app shows the
//    update as reverted, and the crash under Issues. The board tries it 3 times.
#define FIRMWARE_VERSION "10.0.0"
#include <FUOTA.h>
#include <FuotaTracegale.h>

FuotaTracegale tracegale(Serial7, "");  // never connects. It keeps the crash, which the version that comes back reports
static int *volatile last_reading;      // the mistake: it never gets an address

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);
  *last_reading = 234;                  // crashes here
}

void loop() {}
