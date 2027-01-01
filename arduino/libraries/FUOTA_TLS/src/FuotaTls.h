// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Secure connections (TLS 1.2) for FuotaTracegale, over anything that is an Arduino Client: the
// Teensy's own Ethernet, a Wi-Fi module and so on.
//
//   #include <NativeEthernet.h>
//   #include <FuotaTls.h>
//   static EthernetClient network;
//   FuotaTracegale tracegale(fuota_tls(network), TRACEGALE_CONF);
//
// A modem that makes secure connections by itself does not need this.
#pragma once
#include <Client.h>
#include <FuotaPort.h>
#include <IPAddress.h>

// For FuotaTracegale. It uses one network.
const fuota_port &fuota_tls(Client &network);

// A secure connection of your own, next to Tracegale's or without it:
//
//   static EthernetClient own_network;                 // not the one that Tracegale uses
//   static FuotaTlsClient own_server(own_network, OWN_CA);
//   if (own_server.connect("api.example.com", 443)) own_server.print("GET / HTTP/1.1...");
//
// It is an Arduino Client, so libraries for HTTP and MQTT take it in place of an EthernetClient. Up to 60 KB of RAM while it is
// connected. The server needs TLS 1.2. It must have the name that you give, and a certificate that `ca` has signed. Only the
// date of that is not checked, because a Teensy does not always know what day it is.
class FuotaTlsClient : public Client {
public:
  // ca: who has signed the server's certificate, as text with its "-----BEGIN CERTIFICATE-----". There may be several.
  FuotaTlsClient(Client &network, const char *ca) : network(network), ca(ca) {}
  ~FuotaTlsClient() { stop(); }

  int connect(const char *host, uint16_t port) override;  // 1 if it worked. Takes a second or so
  int connect(IPAddress, uint16_t) override { return 0; }  // without a name the server cannot be checked
  size_t write(uint8_t byte) override { return write(&byte, 1); }
  size_t write(const uint8_t *data, size_t length) override;  // 0 if it did not work, and then the connection is closed
  int available() override;
  int read() override;
  int read(uint8_t *data, size_t size) override;
  int peek() override;
  void flush() override { network.flush(); }
  void stop() override;
  uint8_t connected() override;
  operator bool() override { return session; }
  using Print::write;

private:
  FuotaTlsClient(const FuotaTlsClient &) = delete;
  Client &network;
  const char *ca;
  struct fuota_tls_session *session = nullptr;  // while it is connected
  int next = -1;                                // the byte that available() or peek() has taken already
};
