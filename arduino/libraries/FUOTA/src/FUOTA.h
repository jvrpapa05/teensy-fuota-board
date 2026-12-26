// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Lets a Teensy 4.1 sketch be started and updated by MCUboot.
//
//   FUOTA.begin(size); FUOTA.write(data, len); ... FUOTA.finish(); FUOTA.restart();
//   FUOTA.confirm();   // in the new version, once it has shown that it works
//
// `size` and the data are those of update.bin, by whatever way they arrive. After an
// update the new sketch is on trial: unless it calls confirm() within TRIAL_SECONDS,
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
#include "fuota_flash.h"

#define FUOTA_LIBRARY_VERSION "development"  // tools/build-package.sh puts the real one here

class FUOTAClass {
public:
  static const uint32_t MAX_SIZE = FUOTA_SLOT_SIZE - 0x10000;  // the rest is MCUboot's
  static const uint32_t TRIAL_SECONDS = 300;

  // All of these return false if it did not work; error() then says why.
  bool begin(uint32_t size, uint32_t from = 0);  // an update of so many bytes follows. `from`
                                                 // continues one, at a multiple of 4096
  bool write(const void *data, uint32_t len);    // its next bytes, any number
  bool finish();                                 // it is complete: install at the next restart
  bool confirm();                                // keep this version

  void restart();
  bool on_trial();                               // this version is not confirmed yet
  bool pending();                                // an update will be installed at the restart
  bool available();                              // started by MCUboot, so updates can work
  uint32_t written() { return received; }
  const char *firmware_version();                // your sketch's, like "1.0.0"
  const char *library_version() { return FUOTA_LIBRARY_VERSION; }  // FUOTA's own
  const char *error() { return problem; }

private:
  bool fail(const char *why);
  bool flush_page();
  uint32_t total = 0, received = 0;
  bool receiving = false;
  const char *problem = "";
  uint8_t page[256];
};

extern FUOTAClass FUOTA;
