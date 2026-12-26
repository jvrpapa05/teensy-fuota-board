// Your own code and cellular updates, taking turns on one SIM7600.
// Your code here is a ping every 30 seconds. Set it up like 03_tracegale_cellular.
#define FUOTA_VERSION "1.0"  // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_token.h

#define MODEM Serial7          // RX7 is pin 28, TX7 is pin 29
#define PING_INTERVAL_MS 30000

FuotaTracegale tracegale(MODEM, TRACEGALE_CONF);
static uint8_t modemRxBuffer[4096];
static uint32_t pingsSent, pingsAnswered;

// Reads lines from the modem until one begins with `expected`. False after ERROR or the timeout.
static bool modemWaitFor(const char *expected, char *line, size_t size, uint32_t timeoutMs) {
  uint32_t start = millis();
  size_t length = 0;
  while (millis() - start < timeoutMs) {
    if (!MODEM.available()) continue;
    char c = MODEM.read();
    if (c != '\n') {
      if (c != '\r' && length < size - 1) line[length++] = c;
      continue;
    }
    line[length] = '\0';
    length = 0;
    if (strncmp(line, expected, strlen(expected)) == 0) return true;
    if (strstr(line, "ERROR")) return false;
  }
  return false;
}

static void ping(void) {
  char line[80];
  int milliseconds;
  while (MODEM.available()) MODEM.read();  // drops old input
  pingsSent++;
  MODEM.print("AT+CPING=\"8.8.8.8\",1,1,64,1000,10000,255\r");  // one ping, 10 s at most
  // +CPING: 1,ADDRESS,BYTES,MILLISECONDS,TTL and then the summary, +CPING: 3,...
  if (modemWaitFor("+CPING: 1,", line, sizeof(line), 15000) &&
      sscanf(line, "+CPING: 1,%*[^,],%*d,%d", &milliseconds) == 1) {
    pingsAnswered++;
    Serial.printf("ping: %d ms, %lu of %lu answered\n", milliseconds, pingsAnswered, pingsSent);
    modemWaitFor("+CPING: 3,", line, sizeof(line), 5000);
  } else {
    Serial.println("ping: no answer");
  }
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  MODEM.begin(115200);
  MODEM.addMemoryForRead(modemRxBuffer, sizeof(modemRxBuffer));
  tracegale.log = &Serial;
  tracegale.intervalSeconds = 600;
}

void loop() {
  static uint32_t lastPing;
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);

  // Your turn. Be done with the modem when it ends.
  if (millis() - lastPing >= PING_INTERVAL_MS) {
    lastPing = millis();
    ping();
  }

  // Tracegale's turn: some 10 seconds, or longer with an update.
  if (tracegale.due()) tracegale.checkIn();
  if (tracegale.updateReady()) FUOTA.restart();
}
