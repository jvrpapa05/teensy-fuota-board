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

static Client *network;
static bool is_in_use;
static mbedtls_ssl_context tls;
static mbedtls_ssl_config settings;
static mbedtls_x509_crt authority, certificate;
static mbedtls_pk_context private_key;

// Mbed TLS takes its random numbers here: from the chip's hardware generator.
extern "C" psa_status_t mbedtls_psa_external_get_random(mbedtls_psa_external_random_context_t *, uint8_t *out, size_t size, size_t *made) {
  *made = size;
  while (size--) *out++ = Entropy.random();
  return PSA_SUCCESS;
}

// --- the bytes to and from the network ---

static int write_network(void *, const unsigned char *data, size_t length) {
  if (!network->connected()) return MBEDTLS_ERR_SSL_CONN_EOF;
  size_t written = network->write(data, length);
  return written ? (int)written : MBEDTLS_ERR_SSL_WANT_WRITE;
}

static int read_network(void *, unsigned char *data, size_t length) {
  int available = network->available();
  if (available <= 0) return network->connected() ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_SSL_CONN_EOF;
  int count = network->read(data, (size_t)available < length ? available : length);
  return count > 0 ? count : MBEDTLS_ERR_SSL_WANT_READ;
}

static bool must_wait(int result) { return result == MBEDTLS_ERR_SSL_WANT_READ || result == MBEDTLS_ERR_SSL_WANT_WRITE; }

// --- the functions of the port ---

static void disconnect() {
  if (is_in_use) {
    mbedtls_ssl_close_notify(&tls);
    mbedtls_ssl_free(&tls);
    mbedtls_ssl_config_free(&settings);
    mbedtls_x509_crt_free(&authority);
    mbedtls_x509_crt_free(&certificate);
    mbedtls_pk_free(&private_key);
  }
  is_in_use = false;
  network->stop();
}

static int prepare(const char *host, const fuota_credentials *credentials) {
  mbedtls_ssl_init(&tls);
  mbedtls_ssl_config_init(&settings);
  mbedtls_x509_crt_init(&authority);
  mbedtls_x509_crt_init(&certificate);
  mbedtls_pk_init(&private_key);
  Entropy.Initialize();  // no random numbers without this
  if (psa_crypto_init() != PSA_SUCCESS) return MBEDTLS_ERR_SSL_INTERNAL_ERROR;
  int result = mbedtls_x509_crt_parse_der(&authority, credentials->ca, credentials->ca_length);
  if (!result) result = mbedtls_x509_crt_parse_der(&certificate, credentials->certificate, credentials->certificate_length);
  if (!result) result = mbedtls_pk_parse_key(&private_key, credentials->key, credentials->key_length, nullptr, 0);
  if (!result) result = mbedtls_ssl_config_defaults(&settings, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
  if (!result) result = mbedtls_ssl_conf_own_cert(&settings, &certificate, &private_key);
  if (result) return result;
  mbedtls_ssl_conf_authmode(&settings, MBEDTLS_SSL_VERIFY_REQUIRED);  // no server but the right one
  mbedtls_ssl_conf_ca_chain(&settings, &authority, nullptr);
  result = mbedtls_ssl_setup(&tls, &settings);
  if (!result) result = mbedtls_ssl_set_hostname(&tls, host);
  mbedtls_ssl_set_bio(&tls, nullptr, write_network, read_network, nullptr);
  return result;
}

static bool connect(const char *host, uint16_t port, const fuota_credentials *credentials) {
  disconnect();
  if (!network->connect(host, port)) {
    LOG_WRN("cannot reach %s:%u", host, port);
    return false;
  }
  is_in_use = true;
  int result = prepare(host, credentials);
  if (!result) {
    uint32_t start = millis();
    do {
      result = mbedtls_ssl_handshake(&tls);
      yield();
    } while (must_wait(result) && millis() - start < FUOTA_TLS_TIMEOUT_MS);
  }
  if (result) {
    LOG_WRN("no secure connection, Mbed TLS says -0x%04X", -result);
    disconnect();
  }
  return !result;
}

static bool send(const uint8_t *data, uint32_t length) {
  uint32_t start = millis();
  while (length) {
    int written = is_in_use ? mbedtls_ssl_write(&tls, data, length) : MBEDTLS_ERR_SSL_CONN_EOF;
    if (written > 0) {
      data += written;
      length -= written;
    } else if (!must_wait(written) || millis() - start > FUOTA_TLS_TIMEOUT_MS) {
      return false;
    }
  }
  return true;
}

static int receive(uint8_t *data, uint32_t size) {
  if (!is_in_use) return -1;
  int count = mbedtls_ssl_read(&tls, data, size);
  if (count > 0) return count;
  return must_wait(count) ? 0 : -1;
}

const fuota_port &fuota_tls(Client &client) {
  static const fuota_port port = {connect, send, receive, disconnect, nullptr, MBEDTLS_VERSION_STRING_FULL};
  network = &client;
  return port;
}
