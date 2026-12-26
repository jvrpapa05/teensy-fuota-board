// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Log messages for the Serial Monitor and Tracegale, written as in Zephyr:
//
//   LOG_ERR("SD card failed: %d", error);
//   LOG_WRN("rain gauge slow: %d ms", milliseconds);
//   LOG_INF("sensor started");
//   LOG_DBG("raw value %d", value);
//
// They wait in RAM for the next tracegale.check_in(). When the 4 KB are full, the oldest go.
#pragma once
#include <stdint.h>

#define LOG_LEVEL_NONE 0
#define LOG_LEVEL_ERR 1
#define LOG_LEVEL_WRN 2
#define LOG_LEVEL_INF 3
#define LOG_LEVEL_DBG 4

#define LOG_ERR(...) fuota_log(LOG_LEVEL_ERR, __VA_ARGS__)
#define LOG_WRN(...) fuota_log(LOG_LEVEL_WRN, __VA_ARGS__)
#define LOG_INF(...) fuota_log(LOG_LEVEL_INF, __VA_ARGS__)
#define LOG_DBG(...) fuota_log(LOG_LEVEL_DBG, __VA_ARGS__)

// At most 120 characters of plain text are kept; others than ASCII become '?'.
void fuota_log(uint8_t level, const char *format, ...) __attribute__((format(printf, 2, 3)));

// For FuotaTracegale.
struct fuota_log_record {
  uint32_t number;
  uint64_t uptime;
  uint8_t level, length;
  char text[120];
};
extern uint8_t fuota_log_level;                       // up to this level they are kept
uint64_t fuota_uptime();                              // in ms; does not start again after 49 days
bool fuota_log_next(uint32_t *position, struct fuota_log_record *record);  // from position 0 on
void fuota_log_remove(uint32_t last_number, uint32_t dropped);
uint32_t fuota_log_dropped();
