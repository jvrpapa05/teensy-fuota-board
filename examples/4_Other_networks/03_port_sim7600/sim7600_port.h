// A fuota_port for the SIM7600. Its TLS commands begin with AT+CCH, and what they do is in
// "SIM7500_SIM7600 Series AT Command Manual", chapter 10.
//
// The hard part of every such modem: the server's data and the modem's own messages come
// through the same wire. Here all input goes through modemRead(), which keeps the two apart.
#pragma once

static char line[128];             // the modem's last message
static uint32_t lineLength;
static uint8_t received[6144];     // the server's data that nobody has fetched yet
static uint32_t receivedLength, dataLeft;
static bool isOpen;

// Takes one byte from the modem. True if `line` is now a whole message.
static bool modemRead(void) {
  if (!MODEM.available()) {
    yield();
    return false;
  }
  char c = MODEM.read();
  if (dataLeft) {                  // in the middle of the server's data
    if (receivedLength < sizeof(received)) received[receivedLength++] = c;
    dataLeft--;
    return false;
  }
  if (c == '>' && lineLength == 0) {  // the modem asks for data
    strcpy(line, ">");
    return true;
  }
  if (c != '\n') {
    if (c != '\r' && lineLength < sizeof(line) - 1) line[lineLength++] = c;
    return false;
  }
  line[lineLength] = '\0';
  lineLength = 0;
  int count;
  if (sscanf(line, "+CCHRECV: DATA,0,%d", &count) == 1) {
    dataLeft = count;              // that many bytes follow
    return false;
  }
  if (!strncmp(line, "+CCH_PEER_CLOSED", 16) || !strcmp(line, "RDY")) isOpen = false;
  return line[0] != '\0';
}

// Waits for a message that begins with `expected`. False after ERROR, or when the time is up.
static bool modemWaitFor(const char *expected, uint32_t timeoutMs) {
  uint32_t start = millis();
  while (millis() - start < timeoutMs) {
    if (!modemRead()) continue;
    if (!strncmp(line, expected, strlen(expected))) return true;
    if (!strcmp(line, "ERROR")) return false;
  }
  return false;
}

static bool modemCommand(const char *command, const char *expected, uint32_t timeoutMs) {
  MODEM.print(command);
  MODEM.print("\r");
  return modemWaitFor(expected, timeoutMs);
}

// Puts a certificate or key into the modem, as a file.
static bool modemUpload(const char *name, const uint8_t *data, uint32_t length) {
  char command[64];
  snprintf(command, sizeof(command), "AT+CCERTDOWN=\"%s\",%lu", name, (unsigned long)length);
  if (!modemCommand(command, ">", 5000)) return false;
  MODEM.write(data, length);
  return modemWaitFor("OK", 10000);
}

static void sim7600Disconnect(void) {
  modemCommand("AT+CCHCLOSE=0", "OK", 5000);  // ERROR if it was not open: that is fine
  modemCommand("AT+CCHSTOP", "OK", 5000);
  isOpen = false;
  receivedLength = dataLeft = lineLength = 0;
}

static bool sim7600Connect(const char *host, uint16_t port, const struct fuota_credentials *credentials) {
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
  modemCommand("ATE0", "OK", 2000);        // no echo
  if (!modemCommand("AT", "OK", 2000)) {
    LOG_WRN("modem: no answer");
    return false;
  }
  uint32_t start = millis();
  bool registered = false;                 // in a mobile network, at home (1) or roaming (5)
  while (!registered && millis() - start < 60000) {
    registered = modemCommand("AT+CGREG?", "+CGREG:", 2000) && (strstr(line, ",1") || strstr(line, ",5"));
    modemWaitFor("OK", 1000);
  }
  if (!registered) {
    LOG_WRN("modem: no mobile network");
    return false;
  }
  sim7600Disconnect();                     // left over from before
  if (!modemUpload("port_ca.der", credentials->ca, credentials->caLength) ||
      !modemUpload("port_cert.der", credentials->certificate, credentials->certificateLength) ||
      !modemUpload("port_key.der", credentials->key, credentials->keyLength)) return false;
  for (const char *setting : settings) {
    if (!modemCommand(setting, "OK", 5000)) return false;
  }
  modemCommand("AT+CCHSET=0,0", "OK", 5000);
  if (!modemCommand("AT+CCHSTART", "+CCHSTART: 0", 15000)) return false;
  modemWaitFor("OK", 200);                 // it comes before or after that
  if (!modemCommand("AT+CCHSSLCFG=0,1", "OK", 5000)) return false;
  isOpen = true;                           // until a message says otherwise
  snprintf(command, sizeof(command), "AT+CCHOPEN=0,\"%s\",%u,2,%u", host, port, (unsigned)(20000 + millis() % 40000));
  if (!modemCommand(command, "+CCHOPEN: 0,", 60000) || strcmp(line, "+CCHOPEN: 0,0")) isOpen = false;
  if (!isOpen) LOG_WRN("modem: no secure connection, %s", line);
  return isOpen;
}

static bool sim7600Send(const uint8_t *data, uint32_t length) {
  char command[32];
  if (!isOpen) return false;
  snprintf(command, sizeof(command), "AT+CCHSEND=0,%lu", (unsigned long)length);
  if (!modemCommand(command, ">", 5000)) return false;
  MODEM.write(data, length);
  return modemWaitFor("OK", 15000);
}

static int sim7600Receive(uint8_t *data, uint32_t size) {
  while (MODEM.available()) modemRead();
  if (!receivedLength) return isOpen ? 0 : -1;
  if (size > receivedLength) size = receivedLength;
  memcpy(data, received, size);
  receivedLength -= size;
  memmove(received, received + size, receivedLength);
  return size;
}

static void sim7600Restart(void) {
  modemCommand("AT+CRESET", "OK", 5000);
  isOpen = false;
  uint32_t start = millis();
  while (millis() - start < 20000) modemRead();  // it still answers just before it goes down
  for (int i = 0; i < 30 && !modemCommand("AT", "OK", 1000); i++) {}
}

static const struct fuota_port sim7600Port = {sim7600Connect, sim7600Send, sim7600Receive, sim7600Disconnect, sim7600Restart};
