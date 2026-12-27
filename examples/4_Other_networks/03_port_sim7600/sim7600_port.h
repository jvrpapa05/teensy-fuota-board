// A fuota_port for the SIM7600. Its TLS commands begin with AT+CCH, and what they do is in
// "SIM7500_SIM7600 Series AT Command Manual", chapter 10.
//
// The hard part of every such modem: the server's data and the modem's own messages come
// through the same wire. Here all input goes through modem_read(), which keeps the two apart.
#pragma once

LOG_MODULE_REGISTER(modem);        // where the LOG_... lines of this tab come from

static char line[128];             // the modem's last message
static uint32_t line_length;
static uint8_t received[6144];     // the server's data that nobody has fetched yet
static uint32_t received_length, data_left;
static bool is_open;

// Takes one byte from the modem. True if `line` is now a whole message.
static bool modem_read(void) {
  if (!MODEM.available()) {
    yield();
    return false;
  }
  char c = MODEM.read();
  if (data_left) {                  // in the middle of the server's data
    if (received_length < sizeof(received)) received[received_length++] = c;
    data_left--;
    return false;
  }
  if (c == '>' && line_length == 0) {  // the modem asks for data
    strcpy(line, ">");
    return true;
  }
  if (c != '\n') {
    if (c != '\r' && line_length < sizeof(line) - 1) line[line_length++] = c;
    return false;
  }
  line[line_length] = '\0';
  line_length = 0;
  int count;
  if (sscanf(line, "+CCHRECV: DATA,0,%d", &count) == 1) {
    data_left = count;              // that many bytes follow
    return false;
  }
  if (!strncmp(line, "+CCH_PEER_CLOSED", 16) || !strcmp(line, "RDY")) is_open = false;
  return line[0] != '\0';
}

// Waits for a message that begins with `expected`. False after ERROR, or when the time is up.
static bool modem_wait_for(const char *expected, uint32_t timeout_ms) {
  uint32_t start = millis();
  while (millis() - start < timeout_ms) {
    if (!modem_read()) continue;
    if (!strncmp(line, expected, strlen(expected))) return true;
    if (!strcmp(line, "ERROR")) return false;
  }
  return false;
}

static bool modem_command(const char *command, const char *expected, uint32_t timeout_ms) {
  MODEM.print(command);
  MODEM.print("\r");
  return modem_wait_for(expected, timeout_ms);
}

// Puts a certificate or key into the modem, as a file.
static bool modem_upload(const char *name, const uint8_t *data, uint32_t length) {
  char command[64];
  snprintf(command, sizeof(command), "AT+CCERTDOWN=\"%s\",%lu", name, (unsigned long)length);
  if (!modem_command(command, ">", 5000)) return false;
  MODEM.write(data, length);
  return modem_wait_for("OK", 10000);
}

static void sim7600_disconnect(void) {
  modem_command("AT+CCHCLOSE=0", "OK", 5000);  // ERROR if it was not open: that is fine
  modem_command("AT+CCHSTOP", "OK", 5000);
  is_open = false;
  received_length = data_left = line_length = 0;
}

static bool sim7600_connect(const char *host, uint16_t port, const struct fuota_credentials *credentials) {
  static const char *const settings[] = {  // of the modem's TLS context 1
    "AT+CSSLCFG=\"sslversion\",1,3",       // TLS 1.2
    "AT+CSSLCFG=\"authmode\",1,2",         // check the server, and show our certificate
    "AT+CSSLCFG=\"enableSNI\",1,1",
    "AT+CSSLCFG=\"ignorelocaltime\",1,1",  // the modem's clock may be wrong
    "AT+CSSLCFG=\"cacert\",1,\"port_ca.der\"",
    "AT+CSSLCFG=\"clientcert\",1,\"port_cert.der\"",
    "AT+CSSLCFG=\"clientkey\",1,\"port_key.der\"",
  };
  char command[300];
  modem_command("ATE0", "OK", 2000);        // no echo
  if (!modem_command("AT", "OK", 2000)) {
    LOG_WRN("no answer");
    return false;
  }
  uint32_t start = millis();
  bool registered = false;                 // in a mobile network, at home (1) or roaming (5)
  while (!registered && millis() - start < 60000) {
    registered = modem_command("AT+CGREG?", "+CGREG:", 2000) && (strstr(line, ",1") || strstr(line, ",5"));
    modem_wait_for("OK", 1000);
  }
  if (!registered) {
    LOG_WRN("no mobile network");
    return false;
  }
  sim7600_disconnect();                     // left over from before
  if (!modem_upload("port_ca.der", credentials->ca, credentials->ca_length) ||
      !modem_upload("port_cert.der", credentials->certificate, credentials->certificate_length) ||
      !modem_upload("port_key.der", credentials->key, credentials->key_length)) return false;
  for (const char *setting : settings) {
    if (!modem_command(setting, "OK", 5000)) return false;
  }
  modem_command("AT+CCHSET=0,0", "OK", 5000);
  if (!modem_command("AT+CCHSTART", "+CCHSTART: 0", 15000)) return false;
  modem_wait_for("OK", 200);                 // it comes before or after that
  if (!modem_command("AT+CCHSSLCFG=0,1", "OK", 5000)) return false;
  is_open = true;                           // until a message says otherwise
  snprintf(command, sizeof(command), "AT+CCHOPEN=0,\"%s\",%u,2,%u", host, port, (unsigned)(20000 + millis() % 40000));
  if (!modem_command(command, "+CCHOPEN: 0,", 60000) || strcmp(line, "+CCHOPEN: 0,0")) is_open = false;
  if (!is_open) LOG_WRN("no secure connection, %s", line);
  return is_open;
}

static bool sim7600_send(const uint8_t *data, uint32_t length) {
  char command[32];
  if (!is_open) return false;
  snprintf(command, sizeof(command), "AT+CCHSEND=0,%lu", (unsigned long)length);
  if (!modem_command(command, ">", 5000)) return false;
  MODEM.write(data, length);
  return modem_wait_for("OK", 15000);
}

static int sim7600_receive(uint8_t *data, uint32_t size) {
  while (MODEM.available()) modem_read();
  if (!received_length) return is_open ? 0 : -1;
  if (size > received_length) size = received_length;
  memcpy(data, received, size);
  received_length -= size;
  memmove(received, received + size, received_length);
  return size;
}

static void sim7600_restart(void) {
  modem_command("AT+CRESET", "OK", 5000);
  is_open = false;
  uint32_t start = millis();
  while (millis() - start < 20000) modem_read();  // it still answers just before it goes down
  for (int i = 0; i < 30 && !modem_command("AT", "OK", 1000); i++) {}
}

static const struct fuota_port sim7600_port = {sim7600_connect, sim7600_send, sim7600_receive, sim7600_disconnect, sim7600_restart, "the SIM7600's own"};
