// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Your own values for Tracegale, written as in its web app's help:
//
//   TRACEGALE_METRIC_GAUGE_DEFINE(battery_mv);     // a reading: the latest one is sent
//   TRACEGALE_METRIC_COUNTER_DEFINE(door_opened);  // a total: what was added is sent
//
//   TRACEGALE_METRIC_SET(battery_mv, 3712);
//   TRACEGALE_METRIC_ADD(door_opened, 1);
//
// The next tracegale.check_in() sends them. Names are up to 32 letters, digits and _, and
// values are whole numbers: 3712 mV, not 3.712 V. Both also work in an interrupt.
#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#define TRACEGALE_METRIC_GAUGE_DEFINE(name) FUOTA_METRIC_DEFINE(name, false)
#define TRACEGALE_METRIC_COUNTER_DEFINE(name) FUOTA_METRIC_DEFINE(name, true)
#define TRACEGALE_METRIC_DECLARE(name) extern struct fuota_metric tracegale_metric_##name  // to use it in another file
#define TRACEGALE_METRIC_SET(name, value) fuota_metric_set(&tracegale_metric_##name, value)
#define TRACEGALE_METRIC_ADD(name, value) fuota_metric_add(&tracegale_metric_##name, value)

#define FUOTA_METRIC_DEFINE(name, is_counter) \
  static_assert(sizeof(#name) <= 33, "the name of a metric has at most 32 characters"); \
  struct fuota_metric tracegale_metric_##name = {#name, is_counter, false, false, false, 0, 0, 0}

struct fuota_metric {
  const char *name;
  bool is_counter;
  bool is_listed;                // it has had a value
  bool is_new;                   // it has a value that the server does not have
  bool is_sending;               // `sent` is on its way
  int32_t value, sent;
  struct fuota_metric *next;
};

#ifdef __cplusplus
extern "C" {
#endif
void fuota_metric_set(struct fuota_metric *metric, int32_t value);
void fuota_metric_add(struct fuota_metric *metric, int32_t value);

// For FuotaTracegale.
struct fuota_metric *fuota_metric_first(void);
bool fuota_metric_take(struct fuota_metric *metric);           // false: nothing new to send
void fuota_metric_done(struct fuota_metric *metric, bool delivered);
#ifdef __cplusplus
}
#endif
