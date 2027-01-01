// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// What FuotaTracegale needs from a connection that is not its own SIM7600 driver. The calls are
// virtual so that a sketch without a port does not carry the code of one.
#pragma once
#include "FuotaPort.h"

extern "C" {
#include "tracegale/s76_mqtt.h"  // for its results
}

class FuotaLink {
public:
  const fuota_port *port = nullptr;
  void (*while_waiting)() = nullptr;
  bool is_http = false;  // to choose before open()
  int status = 0;        // what an HTTP server answered in place of a message, such as 502

  virtual s76_result open(const char *host, uint16_t number, const char *identity, const fuota_credentials &credentials) = 0;
  virtual s76_result exchange(const uint8_t *message, uint32_t length, uint8_t *answer, uint32_t size, size_t *answer_length,
                              uint32_t timeout) = 0;
  virtual void close() = 0;
};

FuotaLink *fuota_port_link(const fuota_port *port);
