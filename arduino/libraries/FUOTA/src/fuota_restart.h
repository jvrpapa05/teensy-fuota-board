// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Why the board started, for Tracegale.
#pragma once
#include <stdint.h>

enum {  // as Tracegale numbers them
  FUOTA_RESTART_UNKNOWN = 0,
  FUOTA_RESTART_POWER_ON = 1,  // also Teensy's button, and Upload
  FUOTA_RESTART_PIN = 2,
  FUOTA_RESTART_SOFTWARE = 3,  // FUOTA.restart(), or Teensyduino after a crash
  FUOTA_RESTART_WATCHDOG = 4,
  FUOTA_RESTART_DEBUGGER = 6,
};

#ifdef __cplusplus
extern "C" {
#endif
void fuota_restart_begin(void);      // early: CrashReport clears it when the sketch prints that
uint32_t fuota_restart_reason(void);
void fuota_restart_reported(void);   // the server knows
#ifdef __cplusplus
}
#endif
