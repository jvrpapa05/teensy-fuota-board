// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "FuotaLog.h"
#include "fuota_lock.h"
#include <Arduino.h>
#include <stdarg.h>

static const uint32_t HEAD = offsetof(fuota_log_record, text);

uint8_t fuota_log_level = LOG_LEVEL_INF;
// LOG_... may be called in an interrupt, so all of these are used between fuota_lock() and fuota_unlock().
static uint8_t records[4096];  // one after the other, each only as long as its text
static uint32_t used, next_number, dropped;

static uint32_t size_at(uint32_t position) { return HEAD + records[position + offsetof(fuota_log_record, length)]; }

static void remove_first() {
  uint32_t size = size_at(0);
  used -= size;
  memmove(records, records + size, used);
}

static fuota_log_module *modules;

void fuota_log_add_module(fuota_log_module *module) {
  if (strchr(module->function, ' ')) module->function = "";  // outside of functions the compiler says "top level"
  uint32_t before = fuota_lock();
  module->next = modules;
  modules = module;
  fuota_unlock(before);
}

static bool is_same(const char *a, const char *b) { return a == b || !strcmp(a, b); }

static const fuota_log_module *module_of(const char *file, const char *function) {
  const fuota_log_module *of_file = nullptr;
  for (const fuota_log_module *m = modules; m; m = m->next) {
    if (!is_same(m->file, file)) continue;
    if (is_same(m->function, function)) return m;
    if (!*m->function) of_file = m;
  }
  return of_file;
}

uint64_t fuota_uptime() {
  static uint32_t last, wraps;
  uint32_t before = fuota_lock(), now = millis();
  if (now < last) wraps++;
  last = now;
  uint64_t uptime = (uint64_t)wraps << 32 | now;
  fuota_unlock(before);
  return uptime;
}

static void add(const fuota_log_module *module, uint8_t level, const char *format, va_list arguments) {
  static const char *const names[] = {"", "ERR", "WRN", "INF", "DBG"};
  fuota_log_record record;
  const bool has_level = module && module->level != FUOTA_LOG_LEVEL_OF_SKETCH;
  if (has_level && level > module->level) return;  // as in Zephyr: neither shown nor sent
  int length = vsnprintf(record.text, sizeof(record.text), format, arguments);
  if (length < 0) return;
  if (length > (int)sizeof(record.text) - 1) length = sizeof(record.text) - 1;
  for (int i = 0; i < length; i++) {
    if (record.text[i] < ' ' || record.text[i] > '~') record.text[i] = '?';
  }
  bool in_interrupt = false;
#if defined(__arm__)
  uint32_t exception;
  asm volatile("mrs %0, ipsr" : "=r"(exception));
  in_interrupt = exception;
#endif
  if (!in_interrupt) {
    char line[sizeof(record.text) + 8 + 34];
    Serial.write((const uint8_t *)line, snprintf(line, sizeof(line), "%s: %s%s%.*s\r\n", names[level], module ? module->name : "",
                                                 module ? ": " : "", length, record.text));
  }
  if (fuota_log_level == LOG_LEVEL_NONE || (!has_level && level > fuota_log_level)) return;  // shown, but not sent

  record.module = module ? module->name : "sketch";
  record.level = level;
  record.length = length;
  record.uptime = fuota_uptime();
  uint32_t before = fuota_lock();
  record.number = next_number++;
  while (used + HEAD + length > sizeof(records)) {
    remove_first();
    dropped++;
  }
  memcpy(records + used, &record, HEAD + length);
  used += HEAD + length;
  fuota_unlock(before);
}

void fuota_log(uint8_t level, const char *format, ...) {
  va_list arguments;
  va_start(arguments, format);
  add(nullptr, level, format, arguments);
  va_end(arguments);
}

void fuota_log_in(const char *file, const char *function, uint8_t level, const char *format, ...) {
  va_list arguments;
  va_start(arguments, format);
  add(module_of(file, function), level, format, arguments);
  va_end(arguments);
}

bool fuota_log_next(uint32_t *position, fuota_log_record *record) {
  uint32_t before = fuota_lock();
  bool there = *position < used;
  if (there) {
    uint32_t size = size_at(*position);
    memcpy(record, records + *position, size);
    *position += size;
  }
  fuota_unlock(before);
  return there;
}

void fuota_log_remove(uint32_t last_number, uint32_t dropped_reported) {
  uint32_t before = fuota_lock(), number;
  while (used) {
    memcpy(&number, records, sizeof(number));
    if (number > last_number) break;
    remove_first();
  }
  dropped -= dropped_reported;
  fuota_unlock(before);
}

uint32_t fuota_log_dropped() { return dropped; }
