// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Where MCUboot keeps what. In step with bootloader/flash-layout.dtsi.
#pragma once
#include <stdint.h>

#define FUOTA_SLOT0      0x60040000u
#define FUOTA_SLOT1      0x60240000u
#define FUOTA_SLOT_SIZE  0x00200000u
#define FUOTA_STORAGE    0x60440000u  // FuotaTracegale uses the first two sectors
#define FUOTA_SECTOR     0x1000u
#define FUOTA_IMAGE      0x96F3B83Du  // first word of a signed image

// From the end of a slot. "Good" is 16 bytes of magic; image_ok is 1 once confirmed.
#define FUOTA_MAGIC(slot)     ((slot) + FUOTA_SLOT_SIZE - 16)
#define FUOTA_IMAGE_OK(slot)  ((slot) + FUOTA_SLOT_SIZE - 24)
#define FUOTA_MAGIC_0  0xF395C277u
#define FUOTA_MAGIC_1  0x7FEFD260u
#define FUOTA_MAGIC_2  0x0F505235u
#define FUOTA_MAGIC_3  0x8079B62Cu

#ifdef __cplusplus
// One sector, and up to 256 bytes within one page, in multiples of 8. Both check the result.
bool fuota_erase(uint32_t addr);
bool fuota_program(uint32_t addr, const void *data, uint32_t len);
#endif

// MCUboot has installed the running sketch as an update, and nobody has confirmed it.
static inline __attribute__((always_inline)) int fuota_on_trial(void)
{
	const volatile uint32_t *magic = (const volatile uint32_t *)FUOTA_MAGIC(FUOTA_SLOT0);
	return magic[0] == FUOTA_MAGIC_0 && magic[1] == FUOTA_MAGIC_1 &&
	       magic[2] == FUOTA_MAGIC_2 && magic[3] == FUOTA_MAGIC_3 &&
	       *(const volatile uint8_t *)FUOTA_IMAGE_OK(FUOTA_SLOT0) != 1;
}

#if defined(__arm__)  // tests/host has its own
// Watchdog 3 restarts the board after so many seconds, at most 511; 0 turns it off.
// It runs from its own 32 kHz clock. Call it with interrupts off.
static inline __attribute__((always_inline)) void fuota_watchdog(uint32_t seconds)
{
	// 32-bit commands, divide by 256, 32 kHz clock, may be changed later
	uint32_t cs = (1 << 13) | (1 << 12) | (1 << 8) | (1 << 5) | (seconds ? 1 << 7 : 0);
	uint32_t timeout = seconds ? seconds * 128 : 0xFFFF;
	volatile uint32_t *wdog = &WDOG3_CS;	// CS, CNT, TOVAL, WIN
	uint32_t tmp;
	// Once unlocked it takes new settings for 128 bus clocks only, and before RAM is
	// filled this runs from flash without a cache. So load everything first, and keep
	// the rest within one 32-byte read of flash.
	__asm__ volatile(
		"	.balign 32\n"
		"	str	%[key], [%[w], #4]\n"
		"1:	ldr	%[tmp], [%[w]]\n"
		"	lsls	%[tmp], %[tmp], #20\n"	// bit 11: unlocked
		"	bpl	1b\n"
		"	str	%[zero], [%[w], #12]\n"
		"	str	%[timeout], [%[w], #8]\n"
		"	str	%[cs], [%[w]]\n"
		: [tmp] "=&l" (tmp)
		: [w] "l" (wdog), [key] "l" (0xD928C520), [zero] "l" (0),
		  [timeout] "l" (timeout), [cs] "l" (cs)
		: "cc", "memory");
	for (int i = 0; i < 100000 && !(WDOG3_CS & (1 << 10)); i++) ;	// taken over
}
#endif
