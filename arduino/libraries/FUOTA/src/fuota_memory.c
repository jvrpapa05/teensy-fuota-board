// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "fuota_memory.h"

#if defined(__arm__)
#include <malloc.h>

extern unsigned long _ebss, _heap_end;
extern char *__brkval;  // up to here the heap has grown. It does not shrink

static const uint32_t UNUSED = 0xF07AF07A;

// The stack grows down to the variables. Teensyduino locks the 32 bytes above them, so that a
// sketch that needs more crashes.
static uint32_t *stack_end(void) { return (uint32_t *)(((uint32_t)&_ebss & ~31u) + 32); }

void fuota_stack_begin(void) {
  uint32_t top;
  __asm__ volatile("mov %0, sp" : "=r"(top));
  for (volatile uint32_t *p = stack_end(); (uint32_t)p < top - 256; p++) *p = UNUSED;
}

uint32_t fuota_stack_low(void) {
  const volatile uint32_t *p = stack_end();
  uint32_t top;
  __asm__ volatile("mov %0, sp" : "=r"(top));
  while ((uint32_t)p < top && *p == UNUSED) p++;
  return (uint32_t)p - (uint32_t)stack_end();
}

uint32_t fuota_heap_low(void) { return (uint32_t)&_heap_end - (uint32_t)__brkval; }
uint32_t fuota_heap_free(void) { return fuota_heap_low() + mallinfo().fordblks; }
#endif
