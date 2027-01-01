// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// MQTT 3.1.1 or HTTP/1.1 over a fuota_port, as Tracegale wants it: one message, and then its answer. The
// SIM7600's own driver, tracegale/s76_mqtt.c, does the same over its AT commands.
#include "fuota_link.h"
#include "fuota_http.h"
#include <Arduino.h>

static const uint32_t ACK_MS = 15000;
static const uint8_t CONNACK = 0x20, PUBLISH = 0x30, PUBLISH_QOS1 = 0x32, PUBACK = 0x40, SUBSCRIBE = 0x82, SUBACK = 0x90;

class PortLink : public FuotaLink {
public:
  s76_result open(const char *host, uint16_t number, const char *identity, const fuota_credentials &credentials) override {
    this->host = host;
    this->number = number;
    status = 0;
    snprintf(up, sizeof(up), "tg/v1/%s/up", identity);
    snprintf(down, sizeof(down), "tg/v1/%s/down", identity);
    sending = received = position = 0;
    packet = 1;
    connected = port->connect(host, number, &credentials);
    if (!connected) return S76_ERR_CONNECT;
    if (is_http) return S76_OK;  // nothing to say before the first message

    static const uint8_t mqtt311[] = {0, 4, 'M', 'Q', 'T', 'T', 4, 0x02};  // clean session
    uint8_t code = 0;
    put_header(0x10, sizeof(mqtt311) + 2 + 2 + strlen(identity));
    put(mqtt311, sizeof(mqtt311));
    put_number(300);  // keep alive, in seconds
    put_text(identity);
    s76_result r = flush();
    if (r == S76_OK) r = acknowledged(CONNACK, 2, code);
    if (r != S76_OK) return r;
    if (code) return S76_ERR_REFUSED;

    const uint8_t qos = 1;
    put_header(SUBSCRIBE, 2 + 2 + strlen(down) + 1);
    put_number(1);
    put_text(down);
    put(&qos, 1);
    r = flush();
    if (r == S76_OK) r = acknowledged(SUBACK, 3, code);
    return r == S76_OK && code > 2 ? S76_ERR_CONNECT : r;
  }

  s76_result exchange(const uint8_t *message, uint32_t length, uint8_t *answer, uint32_t size, size_t *answer_length,
                      uint32_t timeout) override {
    *answer_length = 0;
    if (!connected) return S76_ERR_CONN_LOST;
    if (is_http) return post(message, length, answer, size, answer_length, timeout);
    packet = packet == 0xFFFF ? 1 : packet + 1;
    put_header(PUBLISH_QOS1, 2 + strlen(up) + 2 + length);
    put_text(up);
    put_number(packet);
    put(message, length);
    s76_result r = flush();
    start = millis();
    limit = timeout;
    // The acknowledgement and the answer can come in either order, and only the answer matters.
    while (r == S76_OK) {
      uint8_t first, number[2], id[2];
      uint32_t left;
      if (!get_header(first, left)) return nothing_came();
      if ((first & 0xF0) != PUBLISH) {
        if (!get(nullptr, 0, left)) return nothing_came();
        continue;
      }
      char topic[sizeof(down)] = "";
      bool numbered = first & 0x06;
      uint32_t head = numbered ? 4 : 2;
      if (left < head) return S76_ERR_BAD_REPLY;
      if (!get(number, 2, 2)) return nothing_came();
      uint32_t topic_length = number[0] << 8 | number[1];
      if (head + topic_length > left) return S76_ERR_BAD_REPLY;
      left -= head + topic_length;
      if (!get((uint8_t *)topic, sizeof(topic) - 1, topic_length) || (numbered && !get(id, 2, 2))) return nothing_came();
      bool ours = topic_length == strlen(down) && !strcmp(topic, down);
      if (!get(answer, ours ? size : 0, left)) return nothing_came();
      if (numbered) {
        put_header(PUBACK, 2);
        put(id, 2);
        r = flush();
      }
      if (!ours || r != S76_OK) continue;
      if (left > size) return S76_ERR_TOO_LARGE;
      *answer_length = left;
      return S76_OK;
    }
    return r;
  }

  void close() override {
    if (connected && !is_http) {
      put_header(0xE0, 0);  // DISCONNECT
      flush();
    }
    port->disconnect();
    connected = false;
  }

private:
  char up[S76_TOPIC_MAX], down[S76_TOPIC_MAX];
  uint8_t out[1024], in[1024];  // gathered, so that a small message is one send()
  uint32_t sending = 0, received = 0, position = 0, start = 0, limit = 0;
  uint16_t packet = 1, number = 0;
  const char *host = "";
  bool connected = false, failed = false;

  s76_result nothing_came() { return connected ? S76_ERR_TIMEOUT : S76_ERR_CONN_LOST; }

  s76_result post(const uint8_t *message, uint32_t length, uint8_t *answer, uint32_t size, size_t *answer_length, uint32_t timeout) {
    char head[FUOTA_HTTP_HEAD_MAX];
    size_t head_length = fuota_http_head(head, sizeof(head), host, number, length);
    if (!head_length) return S76_ERR_CONNECT;
    put(head, head_length);
    put(message, length);
    s76_result r = flush();
    if (r != S76_OK) return r;
    start = millis();
    limit = timeout;
    int got = fuota_http_answer([](void *self) { return ((PortLink *)self)->next(); }, this, answer, size, answer_length);
    if (got == 200) return S76_OK;
    *answer_length = 0;
    if (got == FUOTA_HTTP_NOTHING) return nothing_came();
    status = got > 0 ? got : 0;
    return got == FUOTA_HTTP_TOO_LARGE ? S76_ERR_TOO_LARGE : S76_ERR_BAD_REPLY;
  }

  // --- sending: put...() gathers, flush() tells whether all of it went out ---

  void pass() {
    if (sending && !failed && !port->send(out, sending)) failed = true;
    sending = 0;
  }
  void put(const void *data, uint32_t length) {
    for (const uint8_t *p = (const uint8_t *)data; length--; p++) {
      out[sending++] = *p;
      if (sending == sizeof(out)) pass();
    }
  }
  void put_number(uint16_t n) {
    const uint8_t bytes[] = {(uint8_t)(n >> 8), (uint8_t)n};
    put(bytes, 2);
  }
  void put_text(const char *text) {
    put_number(strlen(text));
    put(text, strlen(text));
  }
  void put_header(uint8_t first, uint32_t length) {
    put(&first, 1);
    do {
      uint8_t part = (length & 0x7F) | (length > 0x7F ? 0x80 : 0);
      put(&part, 1);
      length >>= 7;
    } while (length);
  }
  s76_result flush() {
    pass();
    bool ok = !failed;
    failed = false;
    return ok ? S76_OK : S76_ERR_SEND;
  }

  // --- receiving: false if the time is up or the connection is closed ---

  int next() {
    while (position == received) {
      if (!connected) return -1;
      int n = port->receive(in, sizeof(in));
      if (n < 0 || n > (int)sizeof(in)) {
        connected = false;
        return -1;
      }
      position = 0;
      received = n;
      if (n) break;
      if (millis() - start >= limit) return -1;
      if (while_waiting) while_waiting();
      yield();
    }
    return in[position++];
  }
  // `length` bytes, of which the first `size` are kept.
  bool get(uint8_t *data, uint32_t size, uint32_t length) {
    for (uint32_t i = 0; i < length; i++) {
      int c = next();
      if (c < 0) return false;
      if (i < size) data[i] = c;
    }
    return true;
  }
  bool get_header(uint8_t &first, uint32_t &length) {
    int c = next();
    first = c;
    length = 0;
    for (int shift = 0; c >= 0 && shift < 28; shift += 7) {
      c = next();
      if (c < 0) return false;
      length |= (uint32_t)(c & 0x7F) << shift;
      if (!(c & 0x80)) return true;
    }
    return false;
  }
  // CONNACK or SUBACK: the last byte is the result.
  s76_result acknowledged(uint8_t type, uint32_t size, uint8_t &code) {
    uint8_t first, data[3];
    uint32_t length;
    start = millis();
    limit = ACK_MS;
    if (!get_header(first, length)) return nothing_came();
    if (first != type || length != size) return S76_ERR_BAD_REPLY;
    if (!get(data, sizeof(data), size)) return nothing_came();
    code = data[size - 1];
    return S76_OK;
  }
};

FuotaLink *fuota_port_link(const fuota_port *port) {
  static PortLink link;
  link.port = port;
  return &link;
}

uint32_t fuota_pem(const char *name, const uint8_t *der, uint32_t length, char *text, uint32_t size) {
  static const char digits[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  uint32_t characters = (length + 2) / 3 * 4, lines = (characters + 63) / 64;
  uint32_t needed = strlen("-----BEGIN -----\n-----END -----\n") + 2 * strlen(name) + characters + lines;
  if (needed >= size) return 0;
  char *p = text + sprintf(text, "-----BEGIN %s-----\n", name);
  for (uint32_t i = 0; i < length; i += 3) {
    uint32_t bits = der[i] << 16 | (i + 1 < length ? der[i + 1] << 8 : 0) | (i + 2 < length ? der[i + 2] : 0);
    *p++ = digits[bits >> 18];
    *p++ = digits[bits >> 12 & 63];
    *p++ = i + 1 < length ? digits[bits >> 6 & 63] : '=';
    *p++ = i + 2 < length ? digits[bits & 63] : '=';
    if (i % 48 == 45 || i + 3 >= length) *p++ = '\n';
  }
  p += sprintf(p, "-----END %s-----\n", name);
  return p - text;
}
