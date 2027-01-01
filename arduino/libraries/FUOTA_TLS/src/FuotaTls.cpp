// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "FuotaTls.h"
#include <Arduino.h>
#include <Entropy.h>
#include <FuotaLog.h>
#include "mbedtls/crypto.h"
#include "mbedtls/ssl.h"

LOG_MODULE_REGISTER(tls);

#ifndef FUOTA_TLS_TIMEOUT_MS
#define FUOTA_TLS_TIMEOUT_MS 30000
#endif

// One connection, from its network to what Mbed TLS needs for it.
struct fuota_tls_session {
  Client *network;
  mbedtls_ssl_context tls;
  mbedtls_ssl_config settings;
  mbedtls_x509_crt authority, certificate;
  mbedtls_pk_context private_key;
};

// Mbed TLS takes its random numbers here: from the chip's hardware generator.
extern "C" psa_status_t mbedtls_psa_external_get_random(mbedtls_psa_external_random_context_t *, uint8_t *out, size_t size, size_t *made) {
  *made = size;
  while (size--) *out++ = Entropy.random();
  return PSA_SUCCESS;
}

// --- the bytes to and from the network ---

static int write_network(void *session, const unsigned char *data, size_t length) {
  Client *network = ((fuota_tls_session *)session)->network;
  if (!network->connected()) return MBEDTLS_ERR_SSL_CONN_EOF;
  size_t written = network->write(data, length);
  return written ? (int)written : MBEDTLS_ERR_SSL_WANT_WRITE;
}

static int read_network(void *session, unsigned char *data, size_t length) {
  Client *network = ((fuota_tls_session *)session)->network;
  int available = network->available();
  if (available <= 0) return network->connected() ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_SSL_CONN_EOF;
  int count = network->read(data, (size_t)available < length ? available : length);
  return count > 0 ? count : MBEDTLS_ERR_SSL_WANT_READ;
}

static bool must_wait(int result) { return result == MBEDTLS_ERR_SSL_WANT_READ || result == MBEDTLS_ERR_SSL_WANT_WRITE; }

// --- a connection ---

static void end(fuota_tls_session *s) {
  mbedtls_ssl_close_notify(&s->tls);
  mbedtls_ssl_free(&s->tls);
  mbedtls_ssl_config_free(&s->settings);
  mbedtls_x509_crt_free(&s->authority);
  mbedtls_x509_crt_free(&s->certificate);
  mbedtls_pk_free(&s->private_key);
  s->network->stop();
  free(s);
}

// All certificates in a text, each between its two lines with -----.
static int read_authorities(mbedtls_x509_crt *chain, const char *text) {
  static const char begin[] = "-----BEGIN CERTIFICATE-----", finish[] = "-----END CERTIFICATE-----";
  int count = 0;
  while ((text = strstr(text, begin))) {
    text += strlen(begin);
    const char *last = strstr(text, finish);
    if (!last) return MBEDTLS_ERR_X509_INVALID_FORMAT;
    uint8_t *der = (uint8_t *)malloc((last - text) * 3 / 4 + 3);
    if (!der) return MBEDTLS_ERR_X509_ALLOC_FAILED;
    uint32_t bits = 0, have = 0, length = 0;
    for (; text < last; text++) {
      char c = *text;
      int v = c >= 'A' && c <= 'Z' ? c - 'A' : c >= 'a' && c <= 'z' ? c - 'a' + 26 : c >= '0' && c <= '9' ? c - '0' + 52 : c == '+' ? 62 : c == '/' ? 63 : -1;
      if (v < 0) continue;  // the ends of lines, and = at the end
      bits = bits << 6 | v;
      have += 6;
      if (have >= 8) {
        have -= 8;
        der[length++] = bits >> have;
      }
    }
    int result = mbedtls_x509_crt_parse_der(chain, der, length);
    free(der);
    if (result) return result;
    count++;
  }
  return count ? 0 : MBEDTLS_ERR_X509_INVALID_FORMAT;
}

// With the three of Tracegale, or with a text of authorities.
static int prepare(fuota_tls_session *s, const char *host, const fuota_credentials *credentials, const char *authorities) {
  mbedtls_ssl_init(&s->tls);
  mbedtls_ssl_config_init(&s->settings);
  mbedtls_x509_crt_init(&s->authority);
  mbedtls_x509_crt_init(&s->certificate);
  mbedtls_pk_init(&s->private_key);
  Entropy.Initialize();  // no random numbers without this
  if (psa_crypto_init() != PSA_SUCCESS) return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
  int result = credentials ? mbedtls_x509_crt_parse_der(&s->authority, credentials->ca, credentials->ca_length)
                           : read_authorities(&s->authority, authorities);
  if (!result) result = mbedtls_ssl_config_defaults(&s->settings, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
  if (credentials) {
    static const int with_ecdsa[] = {MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_256_GCM_SHA384, MBEDTLS_TLS_ECDHE_ECDSA_WITH_AES_128_GCM_SHA256, 0};
    mbedtls_ssl_conf_ciphersuites(&s->settings, with_ecdsa);  // all that Tracegale needs. RSA is for a sketch's own servers
    if (!result) result = mbedtls_x509_crt_parse_der(&s->certificate, credentials->certificate, credentials->certificate_length);
    if (!result) result = mbedtls_pk_parse_key(&s->private_key, credentials->key, credentials->key_length, nullptr, 0);
    if (!result) result = mbedtls_ssl_conf_own_cert(&s->settings, &s->certificate, &s->private_key);
  }
  if (result) return result;
  mbedtls_ssl_conf_authmode(&s->settings, MBEDTLS_SSL_VERIFY_REQUIRED);  // no server but the right one
  mbedtls_ssl_conf_ca_chain(&s->settings, &s->authority, nullptr);
  result = mbedtls_ssl_setup(&s->tls, &s->settings);
  if (!result) result = mbedtls_ssl_set_hostname(&s->tls, host);
  mbedtls_ssl_set_bio(&s->tls, s, write_network, read_network, nullptr);
  return result;
}

static fuota_tls_session *begin(Client &network, const char *host, uint16_t port, const fuota_credentials *credentials, const char *authorities) {
  if (!network.connect(host, port)) {
    LOG_WRN("cannot reach %s:%u", host, port);
    return nullptr;
  }
  fuota_tls_session *s = (fuota_tls_session *)malloc(sizeof(*s));
  if (!s) {
    LOG_WRN("no secure connection: no memory");
    network.stop();
    return nullptr;
  }
  s->network = &network;
  int result = prepare(s, host, credentials, authorities);
  if (!result) {
    uint32_t start = millis();
    do {
      result = mbedtls_ssl_handshake(&s->tls);
      yield();
    } while (must_wait(result) && millis() - start < FUOTA_TLS_TIMEOUT_MS);
  }
  if (!result) return s;
  LOG_WRN("no secure connection, Mbed TLS says -0x%04X", -result);
  end(s);
  return nullptr;
}

static bool send_all(fuota_tls_session *s, const uint8_t *data, uint32_t length) {
  uint32_t start = millis();
  while (length) {
    int written = s ? mbedtls_ssl_write(&s->tls, data, length) : MBEDTLS_ERR_SSL_CONN_EOF;
    if (written > 0) {
      data += written;
      length -= written;
    } else if (!must_wait(written) || millis() - start > FUOTA_TLS_TIMEOUT_MS) {
      return false;
    }
  }
  return true;
}

// 0 if nothing is there yet, -1 if the connection is closed.
static int receive_some(fuota_tls_session *s, uint8_t *data, uint32_t size) {
  if (!s) return -1;
  int count = mbedtls_ssl_read(&s->tls, data, size);
  if (count > 0) return count;
  return must_wait(count) ? 0 : -1;
}

// --- the functions of Tracegale's port ---

static Client *tracegale_network;
static fuota_tls_session *tracegale_session;

static void disconnect() {
  if (tracegale_session) end(tracegale_session);
  else tracegale_network->stop();
  tracegale_session = nullptr;
}

static bool connect(const char *host, uint16_t port, const fuota_credentials *credentials) {
  disconnect();
  tracegale_session = begin(*tracegale_network, host, port, credentials, nullptr);
  return tracegale_session;
}

static bool send(const uint8_t *data, uint32_t length) { return send_all(tracegale_session, data, length); }

static int receive(uint8_t *data, uint32_t size) { return receive_some(tracegale_session, data, size); }

const fuota_port &fuota_tls(Client &client) {
  static const fuota_port port = {connect, send, receive, disconnect, nullptr, MBEDTLS_VERSION_STRING_FULL};
  tracegale_network = &client;
  return port;
}

// --- a connection of the sketch's own ---

int FuotaTlsClient::connect(const char *host, uint16_t port) {
  stop();
  session = begin(network, host, port, nullptr, ca);
  return session != nullptr;
}

size_t FuotaTlsClient::write(const uint8_t *data, size_t length) {
  if (send_all(session, data, length)) return length;
  stop();
  return 0;
}

void FuotaTlsClient::stop() {
  if (session) end(session);
  session = nullptr;
  next = -1;
}

int FuotaTlsClient::peek() {
  uint8_t byte;
  if (next < 0) {
    int count = receive_some(session, &byte, 1);
    if (count > 0) next = byte;
    else if (count < 0) stop();
  }
  return next;
}

int FuotaTlsClient::available() { return peek() < 0 ? 0 : 1 + mbedtls_ssl_get_bytes_avail(&session->tls); }

uint8_t FuotaTlsClient::connected() { return peek() >= 0 || session; }

int FuotaTlsClient::read() {
  int byte = peek();
  next = -1;
  return byte;
}

int FuotaTlsClient::read(uint8_t *data, size_t size) {
  if (!size || peek() < 0) return 0;
  data[0] = next;
  next = -1;
  size_t ready = mbedtls_ssl_get_bytes_avail(&session->tls);  // what has come already, without waiting for more
  if (ready > size - 1) ready = size - 1;
  int count = ready ? receive_some(session, data + 1, ready) : 0;
  return 1 + (count > 0 ? count : 0);
}
