// Your own web server next to Tracegale, taking turns on one SIM7600.
// Every minute it sends the Teensy's temperature to your server, as JSON over HTTPS, with the modem's own commands.
//
// It works at once with a public test server, which only sends back what it gets. Then put in yours, with its certificate in
// own_server_ca.h. Set up Tracegale like 03_tracegale_cellular: save it, add tracegale.conf, and paste your token.
#define FIRMWARE_VERSION "1.0"  // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "own_server_ca.h"
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_board.h

#define MODEM Serial7          // RX7 is pin 28, TX7 is pin 29
#define OWN_SERVER_URL "https://postman-echo.com/post"
#define SEND_INTERVAL_MS 60000

LOG_MODULE_REGISTER(main);     // where the LOG_... lines of this tab come from
TRACEGALE_LOG(Serial);         // shows each step
TRACEGALE_INTERVAL_SECONDS(600);

FuotaTracegale tracegale(MODEM, TRACEGALE_CONF);
static uint8_t modem_rx_buffer[4096];

// Sends a command, and reads until the modem says `expected`. False after ERROR, or when nothing comes.
static bool modem_command(const char *command, const char *expected, uint32_t timeout_ms) {
  delay(50);  // the end of the last answer
  while (MODEM.available()) MODEM.read();
  MODEM.print(command);
  MODEM.print("\r");
  MODEM.setTimeout(timeout_ms);
  return MODEM.findUntil(expected, "ERROR");
}

// The same for a command that wants data: the modem asks for it with `prompt`.
static bool modem_send(const char *command, const char *prompt, const char *data) {
  if (!modem_command(command, prompt, 10000)) return false;
  MODEM.print(data);
  return MODEM.findUntil("OK\r\n", "ERROR");
}

// The modem keeps the certificate in its own memory. Once after each start is enough.
static bool send_certificate(void) {
  char command[50];
  modem_command("AT+CCERTDELE=\"own_ca.pem\"", "OK\r\n", 5000);  // an ERROR only means that there was none
  snprintf(command, sizeof(command), "AT+CCERTDOWN=\"own_ca.pem\",%u", sizeof(OWN_SERVER_CA) - 1);
  return modem_send(command, ">", OWN_SERVER_CA);
}

// Sends one reading. Returns the server's answer, such as 200, or 0 without one. The modem's own errors are from 700 on.
static int send_reading(float celsius) {
  static bool has_certificate;
  char body[40], command[40];
  int status = 0;
  snprintf(body, sizeof(body), "{\"celsius\":%.1f}", celsius);
  snprintf(command, sizeof(command), "AT+HTTPDATA=%u,10000", strlen(body));
  if (!has_certificate) has_certificate = send_certificate();
  modem_command("AT+HTTPTERM", "OK\r\n", 5000);  // what was left open. An ERROR only means that there was nothing
  // TLS 1.2, and only with the right server. Use TLS context 0: Tracegale needs 1.
  if (has_certificate && modem_command("AT+CSSLCFG=\"sslversion\",0,3", "OK\r\n", 5000) &&
      modem_command("AT+CSSLCFG=\"cacert\",0,\"own_ca.pem\"", "OK\r\n", 5000) &&
      modem_command("AT+CSSLCFG=\"authmode\",0,1", "OK\r\n", 5000) &&
      modem_command("AT+CSSLCFG=\"enableSNI\",0,1", "OK\r\n", 5000) &&
      modem_command("AT+HTTPINIT", "OK\r\n", 30000) &&
      modem_command("AT+HTTPPARA=\"URL\",\"" OWN_SERVER_URL "\"", "OK\r\n", 5000) &&
      modem_command("AT+HTTPPARA=\"CONTENT\",\"application/json\"", "OK\r\n", 5000) &&
      modem_send(command, "DOWNLOAD\r\n", body) &&
      modem_command("AT+HTTPACTION=1", "+HTTPACTION: 1,", 130000)) {
    status = MODEM.parseInt();  // +HTTPACTION: 1,STATUS,LENGTH
  }
  modem_command("AT+HTTPTERM", "OK\r\n", 5000);
  return status;
}

void setup() {
  pinMode(LED_BUILTIN, OUTPUT);
  Serial.begin(115200);
  MODEM.begin(115200);
  MODEM.addMemoryForRead(modem_rx_buffer, sizeof(modem_rx_buffer));
}

void loop() {
  static uint32_t last_sent;
  digitalWrite(LED_BUILTIN, millis() / 500 % 2);

  // Your server's turn. Be done with the modem when it ends.
  if (millis() - last_sent >= SEND_INTERVAL_MS) {
    last_sent = millis();
    int status = send_reading(tempmonGetTemp());
    if (status / 100 == 2) LOG_DBG("own server: %d", status);  // only on the Serial Monitor
    else LOG_WRN("own server: %d", status);                    // also in the web app
  }

  // Tracegale's turn: some 10 seconds, or longer with an update.
  if (tracegale.due()) tracegale.check_in();
  if (tracegale.update_ready()) FUOTA.restart();
}
