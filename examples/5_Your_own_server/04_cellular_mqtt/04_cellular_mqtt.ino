// Your own MQTT server next to Tracegale, taking turns on one SIM7600.
// Every minute it connects, sends the Teensy's temperature, and disconnects, with the modem's own commands.
//
// WITHOUT ENCRYPTION: everybody on the way can read this, and your password. The modem's own MQTT did not work with TLS in our tests. If you
// need that, send over HTTPS as in 03_cellular_http, or use Ethernet.
//
// It works at once with a public test server, where EVERYBODY can read and send. Then put in yours.
// Set up Tracegale like 03_tracegale_cellular: save it, add tracegale.conf, and paste your token.
#define FIRMWARE_VERSION "1.0"  // each build adds a number: 1.0.0, 1.0.1, ...
#include <FUOTA.h>
#include <FuotaTracegale.h>
#include "tracegale_conf.h"    // made by the build, from tracegale.conf and tracegale_board.h

#define MODEM Serial7          // RX7 is pin 28, TX7 is pin 29
#define OWN_SERVER "tcp://broker.hivemq.com:1883"
#define OWN_SERVER_LOGIN ""    // or ",\"your user\",\"your password\""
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

// For a command that reports its result later, as a number. Returns that, where 0 is good, or -1 without one.
static int modem_result(const char *command, const char *expected, uint32_t timeout_ms) {
  return modem_command(command, expected, timeout_ms) ? MODEM.parseInt() : -1;
}

// Ends everything, also what was left open. An ERROR only means that there was nothing to end.
static void mqtt_stop(void) {
  modem_result("AT+CMQTTDISC=0,60", "+CMQTTDISC: 0,", 60000);
  modem_command("AT+CMQTTREL=0", "OK\r\n", 5000);
  modem_result("AT+CMQTTSTOP", "+CMQTTSTOP: ", 10000);
}

// Sends one message. True if the server has it.
static bool mqtt_publish(const char *topic, const char *text) {
  char command[60];
  bool is_sent = false;
  int result = modem_result("AT+CMQTTSTART", "+CMQTTSTART: ", 30000);
  snprintf(command, sizeof(command), "AT+CMQTTACCQ=0,\"teensy-%08lx\",0", HW_OCOTP_MAC0);  // each board needs a name of its own
  if (result == 0 && modem_command(command, "OK\r\n", 5000)) {
    result = modem_result("AT+CMQTTCONNECT=0,\"" OWN_SERVER "\",60,1" OWN_SERVER_LOGIN, "+CMQTTCONNECT: 0,", 60000);
    if (result == 0) {
      snprintf(command, sizeof(command), "AT+CMQTTTOPIC=0,%u", strlen(topic));
      is_sent = modem_send(command, ">", topic);
      snprintf(command, sizeof(command), "AT+CMQTTPAYLOAD=0,%u", strlen(text));
      is_sent = is_sent && modem_send(command, ">", text);
      if (is_sent) result = modem_result("AT+CMQTTPUB=0,1,60", "+CMQTTPUB: 0,", 70000);
      is_sent = is_sent && result == 0;
    }
  }
  mqtt_stop();
  if (!is_sent) LOG_WRN("own server: not sent, result %d", result);  // also in the web app
  return is_sent;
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
    char topic[60], text[10];
    last_sent = millis();
    snprintf(topic, sizeof(topic), "fuota-example/teensy-%08lx/celsius", HW_OCOTP_MAC0);
    snprintf(text, sizeof(text), "%.1f", tempmonGetTemp());
    if (mqtt_publish(topic, text)) LOG_DBG("own server: sent %s to %s", text, topic);  // only on the Serial Monitor
  }

  // Tracegale's turn: some 10 seconds, or longer with an update.
  if (tracegale.due()) tracegale.check_in();
  if (tracegale.update_ready()) FUOTA.restart();
}
