// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// For what interrupts may use too: nothing interrupts between the two.
#pragma once
#include <stdint.h>

static inline uint32_t fuota_lock(void) {
  uint32_t before = 0;
#if defined(__arm__)  // not in tests/host
  __asm__ volatile("mrs %0, primask\ncpsid i" : "=r"(before)::"memory");
#endif
  return before;
}

static inline void fuota_unlock(uint32_t before) {
#if defined(__arm__)
  __asm__ volatile("msr primask, %0" ::"r"(before) : "memory");
#else
  (void)before;
#endif
}
