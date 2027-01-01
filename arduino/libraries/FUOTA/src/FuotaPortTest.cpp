// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// FuotaTracegale::test_port(): tries the functions of a fuota_port one by one, against the real
// server, and says which one is wrong. A sketch that does not call it does not carry it.
#include "FuotaTracegale.h"
#include "fuota_http.h"
#include "tinycrypt/ecc.h"

extern "C" {
#include "tracegale/der.h"
#include "tracegale/identity.h"
}

static Print *console;

static bool result(const char *step, bool ok, const char *hint) {
  console->printf("%-34s %s\r\n", step, ok ? "ok" : "WRONG");
  if (!ok) console->printf("    %s\r\n", hint);
  return ok;
}

bool FuotaTracegale::test_port(Print &out) {
  console = &out;
  uint8_t key[33], pkcs8[KEY_FILE_SIZE], data[64];
  char identity[TG_IDENTITY_MAX + 1];
  uint32_t length = 0;
  if (!link) return result("port", false, "make FuotaTracegale with your fuota_port, not with a serial port");
  if (!start()) return result("settings", false, problem);
  // As the board itself if it has joined the server, or else with the token.
  bool joined = state.cert_len;
  if (joined) {
    memcpy(cert, state.cert, length = state.cert_len);
    memcpy(key, state.key, 32);
  } else if (!(length = enrollment(key))) {
    return result("settings", false, problem);
  }
  if (!key_file(key, pkcs8) || tg_identity_from_cert(cert, length, identity, sizeof(identity)))
    return result("settings", false, "the certificate or the key in tracegale.conf and tracegale_board.h is damaged");
  const fuota_port *p = link->port;
  fuota_credentials credentials = {ca, cert, pkcs8, ca_len, length, sizeof(pkcs8)};
  console->printf("Testing the port with %s:%u, %s\r\n", host, port(), transport == TRACEGALE_HTTPS ? "HTTPS" : "MQTT");

  uint32_t from = millis();
  if (!result("connect()", p->connect(host, port(), &credentials),
              "It returned false. Is the network up? Are the CA, certificate and key in the form the modem wants (DER, or PEM "
              "with fuota_pem())? TLS 1.2, and with the server's name (SNI)?")) return false;
  console->printf("    in %lu ms\r\n", (unsigned long)(millis() - from));

  // The server waits for the board to begin.
  from = millis();
  int n = p->receive(data, sizeof(data));
  uint32_t took = millis() - from;
  if (!result("receive() when nothing has come", !n && took < 500,
              n < 0 ? "It returned -1, which means that the connection is closed. Return 0 while nothing has come."
              : n   ? "It returned data that the server did not send. Is it passing on the modem's own messages?"
                    : "It waited. Return 0 at once: the library does the waiting.")) return false;

  // The shortest thing that the server answers, and how its answer begins.
  static const uint8_t connack[] = {0x20, 2, 0, 0};
  const bool is_http = transport == TRACEGALE_HTTPS;
  const uint8_t *expected = is_http ? (const uint8_t *)"HTTP/1." : connack;
  const uint32_t expected_length = is_http ? 7 : sizeof(connack);
  uint8_t hello[FUOTA_HTTP_HEAD_MAX + 128] = {0x10, (uint8_t)(12 + strlen(identity)), 0, 4, 'M', 'Q', 'T', 'T', 4, 2, 0, 60, 0,
                                      (uint8_t)strlen(identity)};
  uint32_t hello_length = 14 + strlen(identity);
  memcpy(hello + 14, identity, strlen(identity));
  if (is_http && !joined) {  // it may not send a message yet, but ask for a page that is not there
    hello_length = snprintf((char *)hello, sizeof(hello), "GET /v1/m HTTP/1.1\r\nHost: %s\r\n\r\n", host);
  } else if (is_http) {  // the question for an update, which changes nothing. Its zeros show whether send() takes the data for text
    static const uint8_t zeros[FUOTA_BUILD_ID_SIZE] = {};
    tg_writer w;
    begin(w, TG_IMG_CHECK, 3);
    tg_write_text(&w, 0, FUOTA.firmware_version());
    tg_write_bytes(&w, 1, zeros, sizeof(zeros));
    tg_write_text(&w, 2, hardware);
    hello_length = fuota_http_head((char *)hello, sizeof(hello), host, port(), w.len);
    if (!hello_length || hello_length + w.len > sizeof(hello)) return result("settings", false, "the server's or the hardware's name is too long");
    memcpy(hello + hello_length, buffer, w.len);
    hello_length += w.len;
  }
  if (!result("send()", p->send(hello, hello_length), "It returned false.")) return false;
  uint32_t have = 0;
  from = millis();
  for (n = 0; n >= 0 && have < expected_length && millis() - from < 15000;) {
    n = p->receive(data + have, expected_length - have);
    if (n > 0) have += n;
    else yield();
  }
  bool same = have == expected_length && !memcmp(data, expected, expected_length);
  if (!result("receive() the server's answer", same,
              n < 0 ? "The connection was closed. Did send() really send all bytes, and nothing else?"
              : !have ? "Nothing came in 15 s. Did send() really send all bytes?"
                      : is_http ? "It must begin with HTTP/1., and with nothing of the modem's own."
                                : "It must be the 4 bytes 20 02 00 00, and nothing of the modem's own.")) {
    console->print("    It was:");
    for (uint32_t i = 0; i < have && i < 16; i++) console->printf(" %02X", data[i]);
    console->print("\r\n");
    return false;
  }

  p->disconnect();
  if (!result("receive() after disconnect()", p->receive(data, sizeof(data)) < 0, "It must return -1.")) return false;

  // The CA with one bit changed: no longer the server's.
  const uint8_t *point;
  size_t point_length;
  if (tg_der_cert_public_key(ca, ca_len, &point, &point_length)) return result("settings", false, "the CA in tracegale.conf is damaged");
  uint8_t *bit = ca + (point - ca) + point_length - 1;
  *bit ^= 1;
  bool fooled = p->connect(host, port(), &credentials);
  p->disconnect();
  *bit ^= 1;
  if (!result("connect() with a wrong CA", !fooled,
              "It connected to a server that it cannot know. The modem must check the server's certificate with the CA, or anybody "
              "can pretend to be your server.")) return false;

  bool again = p->connect(host, port(), &credentials);
  p->disconnect();
  if (!result("connect() again", again, "The first time it worked. Does disconnect() clean up all that connect() made?")) return false;

  if (p->restart) {
    p->restart();
    again = p->connect(host, port(), &credentials);
    p->disconnect();
    if (!result("connect() after restart()", again, "Does restart() wait until the modem has found its network again?")) return false;
  } else {
    console->print("restart()                          not there, which is allowed\r\n");
  }
  console->print("All is well: your port works.\r\n");
  return true;
}
