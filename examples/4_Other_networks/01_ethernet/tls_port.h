// A fuota_port over any Arduino Client: `network`, which the sketch defines before this.
// The TLS is mbedTLS 2.12, which comes with Teensy in the library FNET. It is from 2018: good
// for trying this out, but look for a maintained one before you ship a product.
#pragma once
#include <Entropy.h>
#include <fnet.h>
#include "third_party/mbedtls-2.12.0/src/mbedtls/ssl.h"

#define TLS_TIMEOUT_MS 30000

static mbedtls_ssl_context tls;
static mbedtls_ssl_config tlsSettings;
static mbedtls_x509_crt tlsAuthority, tlsCertificate;
static mbedtls_pk_context tlsKey;
static bool tlsInUse;

// What mbedTLS calls: random numbers, and the bytes to and from the network.
static int tlsRandom(void *, unsigned char *out, size_t length) {
  while (length--) *out++ = Entropy.random();
  return 0;
}

static int tlsWrite(void *, const unsigned char *data, size_t length) {
  if (!network.connected()) return MBEDTLS_ERR_SSL_CONN_EOF;
  size_t written = network.write(data, length);
  return written ? (int)written : MBEDTLS_ERR_SSL_WANT_WRITE;
}

static int tlsRead(void *, unsigned char *data, size_t length) {
  int available = network.available();
  if (available <= 0) return network.connected() ? MBEDTLS_ERR_SSL_WANT_READ : MBEDTLS_ERR_SSL_CONN_EOF;
  int count = network.read(data, (size_t)available < length ? available : length);
  return count > 0 ? count : MBEDTLS_ERR_SSL_WANT_READ;
}

static bool tlsMustWait(int result) {
  return result == MBEDTLS_ERR_SSL_WANT_READ || result == MBEDTLS_ERR_SSL_WANT_WRITE;
}

static void tlsDisconnect(void) {
  if (tlsInUse) {
    mbedtls_ssl_close_notify(&tls);
    mbedtls_ssl_free(&tls);
    mbedtls_ssl_config_free(&tlsSettings);
    mbedtls_x509_crt_free(&tlsAuthority);
    mbedtls_x509_crt_free(&tlsCertificate);
    mbedtls_pk_free(&tlsKey);
  }
  tlsInUse = false;
  network.stop();
}

static bool tlsConnect(const char *host, uint16_t port, const struct fuota_credentials *credentials) {
  tlsDisconnect();
  if (!network.connect(host, port)) {
    LOG_WRN("network: cannot reach %s:%u", host, port);
    return false;
  }
  tlsInUse = true;
  mbedtls_ssl_init(&tls);
  mbedtls_ssl_config_init(&tlsSettings);
  mbedtls_x509_crt_init(&tlsAuthority);
  mbedtls_x509_crt_init(&tlsCertificate);
  mbedtls_pk_init(&tlsKey);

  int result = mbedtls_x509_crt_parse_der(&tlsAuthority, credentials->ca, credentials->caLength);
  if (!result) result = mbedtls_x509_crt_parse_der(&tlsCertificate, credentials->certificate, credentials->certificateLength);
  if (!result) result = mbedtls_pk_parse_key(&tlsKey, credentials->key, credentials->keyLength, NULL, 0);
  if (!result) result = mbedtls_ssl_config_defaults(&tlsSettings, MBEDTLS_SSL_IS_CLIENT, MBEDTLS_SSL_TRANSPORT_STREAM, MBEDTLS_SSL_PRESET_DEFAULT);
  if (!result) result = mbedtls_ssl_conf_own_cert(&tlsSettings, &tlsCertificate, &tlsKey);
  if (!result) {
    mbedtls_ssl_conf_min_version(&tlsSettings, MBEDTLS_SSL_MAJOR_VERSION_3, MBEDTLS_SSL_MINOR_VERSION_3);  // TLS 1.2
    mbedtls_ssl_conf_authmode(&tlsSettings, MBEDTLS_SSL_VERIFY_REQUIRED);  // no server but the right one
    mbedtls_ssl_conf_ca_chain(&tlsSettings, &tlsAuthority, NULL);
    mbedtls_ssl_conf_rng(&tlsSettings, tlsRandom, NULL);
    result = mbedtls_ssl_setup(&tls, &tlsSettings);
  }
  if (!result) result = mbedtls_ssl_set_hostname(&tls, host);
  if (!result) {
    mbedtls_ssl_set_bio(&tls, NULL, tlsWrite, tlsRead, NULL);
    uint32_t start = millis();
    do {
      result = mbedtls_ssl_handshake(&tls);
      yield();
    } while (tlsMustWait(result) && millis() - start < TLS_TIMEOUT_MS);
  }
  if (result) {
    LOG_WRN("TLS: no secure connection, mbedTLS says -0x%04X", -result);
    tlsDisconnect();
  }
  return result == 0;
}

static bool tlsSend(const uint8_t *data, uint32_t length) {
  uint32_t start = millis();
  while (length) {
    int written = tlsInUse ? mbedtls_ssl_write(&tls, data, length) : MBEDTLS_ERR_SSL_CONN_EOF;
    if (written > 0) {
      data += written;
      length -= written;
    } else if (!tlsMustWait(written) || millis() - start > TLS_TIMEOUT_MS) {
      return false;
    }
  }
  return true;
}

static int tlsReceive(uint8_t *data, uint32_t size) {
  if (!tlsInUse) return -1;
  int count = mbedtls_ssl_read(&tls, data, size);
  if (count > 0) return count;
  return tlsMustWait(count) ? 0 : -1;
}

static const struct fuota_port tlsPort = {tlsConnect, tlsSend, tlsReceive, tlsDisconnect, NULL};
