// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// What is left of a crash, for FuotaTracegale: registers and the top of the stack, kept in
// RAM that a restart does not clear. Power loss does clear it.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define FUOTA_BUILD_ID_SIZE 20
#define FUOTA_CRASH_SIZE 4096

struct fuota_crash {
	uint32_t magic, length, count;
	uint32_t cfsr, address, pc, lr;			// why, at which data, and where
	uint8_t build_id[FUOTA_BUILD_ID_SIZE];	// of the sketch that crashed
	uint8_t data[FUOTA_CRASH_SIZE];			// a Zephyr coredump, as Tracegale decodes it
	uint32_t check;
};

void fuota_crash_begin(void);					// from now on, keep crashes
const struct fuota_crash *fuota_crash_kept(void);	// NULL if there is none
void fuota_crash_forget(void);
const uint8_t *fuota_build_id(void);			// FUOTA_BUILD_ID_SIZE bytes, or NULL if built without

#ifdef __cplusplus
}
#endif
