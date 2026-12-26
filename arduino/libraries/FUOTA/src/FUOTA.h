// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Lets a Teensy 4.1 sketch be started and updated by MCUboot.
//
//   FUOTA.begin(size); FUOTA.write(data, len); ... FUOTA.finish(); FUOTA.restart();
//   FUOTA.confirm();   // in the new version, once it has shown that it works
//
// `size` and the data are those of update.bin, by whatever way they arrive. After an
// update the new sketch is on trial: unless it calls confirm() within trialSeconds,
// also if it hangs, the board restarts and MCUboot brings the old one back.
//
// While flash is erased or written (up to about 0.4 s for each 4 KB) interrupts are off.
// Have the sender wait for an answer after each piece, or input is lost.
//
// FuotaSMP.h does the receiving for the standard MCUboot tools, over USB or a UART.
#pragma once

#if !defined(ARDUINO_TEENSY41)
#error "FUOTA supports only the Teensy 4.1"
#endif

#include <Arduino.h>

class FUOTAClass {
public:
  static const uint32_t maxSize = 0x1F0000;
  static const uint32_t trialSeconds = 300;

  // All of these return false if it did not work; error() then says why.
  bool begin(uint32_t size, uint32_t from = 0);  // an update of so many bytes follows. `from`
                                                 // continues one, at a multiple of 4096
  bool write(const void *data, uint32_t len);    // its next bytes, any number
  bool finish();                                 // it is complete: install at the next restart
  bool confirm();                                // keep this version

  void restart();
  bool onTrial();                                // this version is not confirmed yet
  bool pending();                                // an update will be installed at the restart
  bool available();                              // started by MCUboot, so updates can work
  uint32_t written() { return received; }
  const char *version();                         // of this sketch, like "1.0.0"
  const char *error() { return problem; }

private:
  bool fail(const char *why);
  bool flushPage();
  uint32_t total = 0, received = 0;
  bool receiving = false;
  const char *problem = "";
  uint8_t page[256];
};

extern FUOTAClass FUOTA;
