// A fuota_port over any Arduino Client: `network`, which the sketch defines before this.
// With Teensy's own mbedTLS 2.12, from the library FNET. It is from 2018 and gets no more security
// fixes. Use fuota_tls() from FuotaTls.h instead, unless you really cannot.
#pragma once
#include <Entropy.h>
#include <fnet.h>
#include "third_party/mbedtls-2.12.0/src/mbedtls/ssl.h"

#define TLS_TIMEOUT_MS 30000

LOG_MODULE_REGISTER(tls);

static mbedtls_ssl_context tls;
static mbedtls_ssl_config tls_settings;
static mbedtls_x509_crt tls_authority, tls_certificate;
static mbedtls_pk_context tls_key;
static bool tls_in_use;

// What mbedTLS calls: random numbers, and the bytes to and from the network.
static int tls_random(void *, unsigned char *out, size_t length) {
  while (length--) *out++ = Entropy.random();
  return 0;
}

static int tls_write(void *, const unsigned char *data, size_t length) {
  if (!network.connected()) return MBEDTLS_ERR_SSL_CONN_EOF;
  size_t written = network.write(data, length);
  return written ? (int)written : MBEDTLS_ERR_SSL_WANT_WRITE;
}

static int tls_read(void *, unsigned char *data, size_t length) {
  int available = network.available();
  if (available <= 0) return network.connected() ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_SSL_CONN_EOF;
  int count = network.read(data, (size_t)available < length ? available : length);
  return count > 0 ? count : MBEDTLS_ERR_SSL_WANT_READ;
}

static bool tls_must_wait(int result) {
  return result == MBEDTLS_ERR_SSL_WANT_READ || result == MBEDTLS_ERR_SSL_WANT_WRITE;
}

static void tls_disconnect(void) {
  if (tls_in_use) {
    mbedtls_ssl_close_notify(&tls);
    mbedtls_ssl_free(&tls);
    mbedtls_ssl_config_free(&tls_settings);
    mbedtls_x509_crt_free(&tls_authority);
    mbedtls_x509_crt_free(&tls_certificate);
    mbedtls_pk_free(&tls_key);
  }
  tls_in_use = false;
  network.stop();
}

static bool tls_connect(const char *host, uint16_t port, const struct fuota_credentials *credentials) {
  tls_disconnect();
  if (!network.connect(host, port)) {
    LOG_WRN("cannot reach %s:%u", host, port);
    return false;
  }
  tls_in_use = true;
  mbedtls_ssl_init(&tls);
  mbedtls_ssl_config_init(&tls_settings);
  mbedtls_x509_crt_init(&tls_authority);
  mbedtls_x509_crt_init(&tls_certificate);
  mbedtls_pk_init(&tls_key);

  int result = mbedtls_x509_crt_parse_der(&tls_authority, credentials->ca, credentials->ca_length);
  if (!result) result = mbedtls_x509_crt_parse_der(&tls_certificate, credentials->certificate, credentials->certificate_length);
  if (!result) result = mbedtls_pk_parse_key(&tls_key, credentials->key, credentials->key_length, NULL, 0);
  if (!result) result = mbedtls_ssl_config_defaults(&tls_settings, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
  if (!result) result = mbedtls_ssl_conf_own_cert(&tls_settings, &tls_certificate, &tls_key);
  if (!result) {
    mbedtls_ssl_conf_min_version(&tls_settings, MBEDTLS_SSL_MAJOR_VERSION_3, MBEDTLS_SSL_MINOR_VERSION_3);  // TLS 1.2
    mbedtls_ssl_conf_authmode(&tls_settings, MBEDTLS_SSL_VERIFY_REQUIRED);  // no server but the right one
    mbedtls_ssl_conf_ca_chain(&tls_settings, &tls_authority, NULL);
    mbedtls_ssl_conf_rng(&tls_settings, tls_random, NULL);
    result = mbedtls_ssl_setup(&tls, &tls_settings);
  }
  if (!result) result = mbedtls_ssl_set_hostname(&tls, host);
  if (!result) {
    mbedtls_ssl_set_bio(&tls, NULL, tls_write, tls_read, NULL);
    uint32_t start = millis();
    do {
      result = mbedtls_ssl_handshake(&tls);
      yield();
    } while (tls_must_wait(result) && millis() - start < TLS_TIMEOUT_MS);
  }
  if (result) {
    LOG_WRN("no secure connection, mbedTLS says -0x%04X", -result);
    tls_disconnect();
  }
  return result == 0;
}

static bool tls_send(const uint8_t *data, uint32_t length) {
  uint32_t start = millis();
  while (length) {
    int written = tls_in_use ? mbedtls_ssl_write(&tls, data, length) : MBEDTLS_ERR_SSL_CONN_EOF;
    if (written > 0) {
      data += written;
      length -= written;
    } else if (!tls_must_wait(written) || millis() - start > TLS_TIMEOUT_MS) {
      return false;
    }
  }
  return true;
}

static int tls_receive(uint8_t *data, uint32_t size) {
  if (!tls_in_use) return -1;
  int count = mbedtls_ssl_read(&tls, data, size);
  if (count > 0) return count;
  return tls_must_wait(count) ? 0 : -1;
}

static const struct fuota_port tls_port = {tls_connect, tls_send, tls_receive, tls_disconnect, NULL, "Teensy's mbedTLS 2.12, from 2018"};
