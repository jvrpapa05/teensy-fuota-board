// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Lets the standard MCUboot tools, such as smpmgr, update the sketch over an Arduino
// Stream: USB serial or a UART. They speak SMP, the protocol of mcumgr.
//
//   FuotaSMP smp(Serial);
//   void loop() { smp.poll(); ... }
//
//   smpmgr --port COM5 upgrade update.bin
//
// Understood: image upload, image list, test and confirm, echo, reset. The sketch may
// print on the same stream between calls of poll(), but what comes in belongs to SMP.
#pragma once
#include "FUOTA.h"

class FuotaSMP {
public:
  FuotaSMP(Stream &stream) : io(stream) {}
  void poll();  // never waits for input

private:
  static const uint32_t PACKET_SIZE = 4096;  // largest request, told to the tool
  void line_done();
  void request();
  uint32_t os_group(const uint8_t *body, uint32_t len, uint8_t *out, uint32_t space);
  uint32_t image_group(const uint8_t *body, uint32_t len, uint8_t *out, uint32_t space);
  void respond(uint32_t len);

  Stream &io;
  char line[160];
  uint32_t line_len = 0;
  uint8_t packet[PACKET_SIZE + 4 + 4];  // with length and checksum
  uint32_t packet_len = 0;
  bool in_packet = false, restart_after = false;
};
