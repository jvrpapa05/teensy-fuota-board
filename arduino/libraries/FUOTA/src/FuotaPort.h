// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Another modem, or Ethernet or Wi-Fi, for FuotaTracegale. You write a few functions:
//
//   static const struct fuota_port my_modem = {my_connect, my_send, my_receive, my_disconnect, my_restart};
//   FuotaTracegale tracegale(my_modem, TRACEGALE_CONF);
//
// Start from Examples > 01.FUOTA > 4_Other_networks > 02_port_template: it also tests them.
// What the bytes mean is the library's business, not yours.
#pragma once
#include <stdbool.h>
#include <stdint.h>

// In DER form, as .der files have them. fuota_pem() makes the text form that some modems want.
struct fuota_credentials {
  const uint8_t *ca, *certificate, *key;  // the server's CA; this board's certificate; its key (PKCS #8)
  uint32_t ca_length, certificate_length, key_length;
};

struct fuota_port {
  // Opens a TLS 1.2 connection. The server must be checked with `ca`, and gets `certificate`.
  // May take a minute. False if it did not work.
  bool (*connect)(const char *host, uint16_t port, const struct fuota_credentials *credentials);

  // Sends all of it, at most 1024 bytes. False if it did not work.
  bool (*send)(const uint8_t *data, uint32_t length);

  // Gets what has come, at most `size` bytes, and returns how many. At once: 0 if nothing is
  // there yet, -1 if the connection is closed.
  int (*receive)(uint8_t *data, uint32_t size);

  // Closes the connection, also one that is already broken.
  void (*disconnect)(void);

  // Restarts the modem, for when an answer never came, and waits until it is ready. Or NULL.
  void (*restart)(void);

  // What does the encryption, with its version, such as "Mbed TLS 4.1.2" or "My modem 1.0". For
  // tls_version() and the Serial Monitor. May be left out.
  const char *tls_version;
};

#ifdef __cplusplus
extern "C" {
#endif
// "-----BEGIN name-----" and so on, with a 0 at the end. Names are "CERTIFICATE" and "PRIVATE KEY".
// Returns the length without the 0, or 0 if `size` is too small. 2048 is enough for each.
uint32_t fuota_pem(const char *name, const uint8_t *der, uint32_t length, char *text, uint32_t size);
#ifdef __cplusplus
}
#endif
