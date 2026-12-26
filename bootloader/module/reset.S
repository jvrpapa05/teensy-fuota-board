// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
/*
 * The first code of MCUboot, before it uses any RAM.
 *
 * Teensyduino divides the chip's 512 KB of FlexRAM anew, and leaves nothing at 0x20280000,
 * where MCUboot has its stack. A restart by software or by the watchdog does not reset
 * that, only power-on does, so MCUboot would hang. Go back to the division in the fuses.
 */
#include <zephyr/toolchain.h>
#include <zephyr/linker/sections.h>

_ASM_FILE_PROLOGUE

GTEXT(soc_early_reset_hook)

SECTION_FUNC(TEXT, soc_early_reset_hook)
	ldr	r0, =0x400AC040		/* IOMUXC_GPR_GPR16 */
	ldr	r1, [r0]
	bic	r1, r1, #4		/* FLEXRAM_BANK_CFG_SEL: 0 is the fuses */
	str	r1, [r0]
	dsb
	isb
	bx	lr
