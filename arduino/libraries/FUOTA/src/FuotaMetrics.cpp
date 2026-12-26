// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "FuotaMetrics.h"
#include "fuota_lock.h"

static fuota_metric *first;

static void store(fuota_metric *metric, int32_t value) {
  metric->value = value;
  metric->is_new = true;
  if (metric->is_listed) return;
  metric->is_listed = true;
  metric->next = first;
  first = metric;
}

void fuota_metric_set(fuota_metric *metric, int32_t value) {
  uint32_t before = fuota_lock();
  store(metric, value);
  fuota_unlock(before);
}

void fuota_metric_add(fuota_metric *metric, int32_t value) {
  uint32_t before = fuota_lock();
  int64_t total = (int64_t)metric->value + value;
  if (total > INT32_MAX) total = INT32_MAX;
  if (total < INT32_MIN) total = INT32_MIN;
  store(metric, total);
  fuota_unlock(before);
}

fuota_metric *fuota_metric_first() {
  uint32_t before = fuota_lock();
  fuota_metric *metric = first;
  fuota_unlock(before);
  return metric;
}

bool fuota_metric_take(fuota_metric *metric) {
  uint32_t before = fuota_lock();
  bool take = metric->is_new;
  if (take) {
    metric->sent = metric->value;
    metric->is_new = false;
    metric->is_sending = true;
  }
  fuota_unlock(before);
  return take;
}

// An interrupt may have changed it in the meantime: that belongs to the next report.
void fuota_metric_done(fuota_metric *metric, bool delivered) {
  uint32_t before = fuota_lock();
  if (metric->is_sending) {
    metric->is_sending = false;
    if (!delivered) metric->is_new = true;
    else if (metric->is_counter) metric->value -= metric->sent;
  }
  fuota_unlock(before);
}
