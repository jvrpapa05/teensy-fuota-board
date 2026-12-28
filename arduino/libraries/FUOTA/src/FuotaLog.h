// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Log messages for the Serial Monitor and Tracegale, written as in Zephyr:
//
//   LOG_ERR("SD card failed: %d", error);
//   LOG_WRN("rain gauge slow: %d ms", milliseconds);
//   LOG_INF("sensor started");
//   LOG_DBG("raw value %d", value);
//
// They wait in RAM for the next tracegale.check_in(). When the 4 KB are full, the oldest go.
//
// One line in a tab (.ino, .h, .cpp or .c) names the module that its messages come from:
//
//   LOG_MODULE_REGISTER(modem);                 // shows all, and sends up to TRACEGALE_LOG_LEVEL()
//   LOG_MODULE_REGISTER(modem, LOG_LEVEL_WRN);  // shows and sends warnings and errors, and no others
//
// Unlike in Zephyr it may be in several headers of one sketch, so LOG_MODULE_DECLARE() is the same. Inside a function
// (not in .c files) it is for this function only.
#pragma once
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>

#define LOG_LEVEL_NONE 0
#define LOG_LEVEL_ERR 1
#define LOG_LEVEL_WRN 2
#define LOG_LEVEL_INF 3
#define LOG_LEVEL_DBG 4

#define LOG_ERR(...) fuota_log_in(__FILE_NAME__, __func__, LOG_LEVEL_ERR, __VA_ARGS__)
#define LOG_WRN(...) fuota_log_in(__FILE_NAME__, __func__, LOG_LEVEL_WRN, __VA_ARGS__)
#define LOG_INF(...) fuota_log_in(__FILE_NAME__, __func__, LOG_LEVEL_INF, __VA_ARGS__)
#define LOG_DBG(...) fuota_log_in(__FILE_NAME__, __func__, LOG_LEVEL_DBG, __VA_ARGS__)

#define LOG_MODULE_REGISTER(name, ...) FUOTA_LOG_MODULE(#name, __COUNTER__, ##__VA_ARGS__, FUOTA_LOG_LEVEL_OF_SKETCH, 0)
#define LOG_MODULE_DECLARE(name, ...) LOG_MODULE_REGISTER(name, ##__VA_ARGS__)

#ifdef __cplusplus
extern "C" {
#endif

// At most 119 characters of plain text are kept; others than ASCII become '?'.
void fuota_log(uint8_t level, const char *format, ...) __attribute__((format(printf, 2, 3)));
// The same, with the module that is registered in this function or file.
void fuota_log_in(const char *file, const char *function, uint8_t level, const char *format, ...) __attribute__((format(printf, 4, 5)));

// All tabs that end with .ino, and the headers, are one file for the compiler. So a module is found by its tab's name.
struct fuota_log_module {
  const char *file, *function, *name;  // no function: for the whole file
  uint8_t level;
  struct fuota_log_module *next;
};
void fuota_log_add_module(struct fuota_log_module *module);

#ifdef __cplusplus
}
struct fuota_log_registration {
  fuota_log_registration(struct fuota_log_module *module) { fuota_log_add_module(module); }
};
#endif

#define FUOTA_LOG_LEVEL_OF_SKETCH 255
#define FUOTA_LOG_MODULE(name, number, level, ...) FUOTA_LOG_MODULE_NUMBER(name, number, level)
#ifdef __cplusplus  // also inside a function, as Zephyr wants it in headers
#define FUOTA_LOG_MODULE_NUMBER(name, number, level)                                                          \
  static_assert(sizeof(name) > 1 && sizeof(name) <= 33, "the name of a log module has 1 to 32 characters");   \
  static struct fuota_log_module fuota_log_module_##number = {__FILE_NAME__, __FUNCTION__, name, level, 0};   \
  static const struct fuota_log_registration fuota_log_registration_##number(&fuota_log_module_##number)
#else
#define FUOTA_LOG_MODULE_NUMBER(name, number, level)                                                          \
  static_assert(sizeof(name) > 1 && sizeof(name) <= 33, "the name of a log module has 1 to 32 characters");   \
  static struct fuota_log_module fuota_log_module_##number = {__FILE_NAME__, "", name, level, 0};             \
  __attribute__((constructor)) static void fuota_log_add_##number(void) {                                     \
    fuota_log_add_module(&fuota_log_module_##number);                                                         \
  }                                                                                                           \
  void fuota_log_add_module(struct fuota_log_module *module)
#endif

#ifdef __cplusplus
extern "C" {
#endif

// For FuotaTracegale.
struct fuota_log_record {
  uint32_t number;
  const char *module;
  uint64_t uptime;
  uint8_t level, length;
  char text[120];
};
extern uint8_t fuota_log_level;                       // up to this level they are kept
uint64_t fuota_uptime(void);                          // in ms; does not start again after 49 days
bool fuota_log_next(uint32_t *position, struct fuota_log_record *record);  // from position 0 on
void fuota_log_remove(uint32_t last_number, uint32_t dropped);
uint32_t fuota_log_dropped(void);

#ifdef __cplusplus
}
#endif
