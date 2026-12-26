// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// How much memory the sketch has left, for Tracegale's metrics.
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif
void fuota_stack_begin(void);        // early: what was used before is not seen
uint32_t fuota_stack_low(void);      // the least that was ever free, in bytes
uint32_t fuota_heap_free(void);      // for malloc and new
uint32_t fuota_heap_low(void);       // the least that was ever free
#ifdef __cplusplus
}
#endif
