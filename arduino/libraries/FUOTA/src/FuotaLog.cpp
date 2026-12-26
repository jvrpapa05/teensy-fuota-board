#include "FuotaLog.h"
#include <Arduino.h>
#include <stdarg.h>

static const uint32_t HEAD = offsetof(fuota_log_record, text);

uint8_t fuota_log_level = LOG_LEVEL_INF;
static uint8_t records[4096];  // one after the other, each only as long as its text
static uint32_t used, nextNumber, dropped;

// LOG_... may be called in an interrupt.
static uint32_t lock() {
  uint32_t before = 0;
#if defined(__arm__)  // not in tests/host
  asm volatile("mrs %0, primask\ncpsid i" : "=r"(before)::"memory");
#endif
  return before;
}

static void unlock(uint32_t before) {
#if defined(__arm__)
  asm volatile("msr primask, %0" ::"r"(before) : "memory");
#endif
}

static uint32_t sizeAt(uint32_t position) { return HEAD + records[position + offsetof(fuota_log_record, length)]; }

static void removeFirst() {
  uint32_t size = sizeAt(0);
  used -= size;
  memmove(records, records + size, used);
}

uint64_t fuota_uptime() {
  static uint32_t last, wraps;
  uint32_t before = lock(), now = millis();
  if (now < last) wraps++;
  last = now;
  uint64_t uptime = (uint64_t)wraps << 32 | now;
  unlock(before);
  return uptime;
}

void fuota_log(uint8_t level, const char *format, ...) {
  static const char *const names[] = {"", "ERR", "WRN", "INF", "DBG"};
  fuota_log_record record;
  va_list arguments;
  va_start(arguments, format);
  int length = vsnprintf(record.text, sizeof(record.text), format, arguments);
  va_end(arguments);
  if (length < 0) return;
  if (length > (int)sizeof(record.text) - 1) length = sizeof(record.text) - 1;
  for (int i = 0; i < length; i++) {
    if (record.text[i] < ' ' || record.text[i] > '~') record.text[i] = '?';
  }
  bool inInterrupt = false;
#if defined(__arm__)
  uint32_t exception;
  asm volatile("mrs %0, ipsr" : "=r"(exception));
  inInterrupt = exception;
#endif
  if (!inInterrupt) {
    char line[sizeof(record.text) + 8];
    Serial.write((const uint8_t *)line, snprintf(line, sizeof(line), "%s: %.*s\r\n", names[level], length, record.text));
  }
  if (level > fuota_log_level) return;

  record.level = level;
  record.length = length;
  record.uptime = fuota_uptime();
  uint32_t before = lock();
  record.number = nextNumber++;
  while (used + HEAD + length > sizeof(records)) {
    removeFirst();
    dropped++;
  }
  memcpy(records + used, &record, HEAD + length);
  used += HEAD + length;
  unlock(before);
}

bool fuota_log_next(uint32_t *position, fuota_log_record *record) {
  uint32_t before = lock();
  bool there = *position < used;
  if (there) {
    uint32_t size = sizeAt(*position);
    memcpy(record, records + *position, size);
    *position += size;
  }
  unlock(before);
  return there;
}

void fuota_log_remove(uint32_t lastNumber, uint32_t droppedReported) {
  uint32_t before = lock(), number;
  while (used) {
    memcpy(&number, records, sizeof(number));
    if (number > lastNumber) break;
    removeFirst();
  }
  dropped -= droppedReported;
  unlock(before);
}

uint32_t fuota_log_dropped() { return dropped; }
