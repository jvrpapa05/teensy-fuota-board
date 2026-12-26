// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Where MCUboot enters the sketch.
//
// A normal Arduino build never comes here. It carries fuota_reset() along, about 30
// bytes of flash, and the linker drops the rest.

#include <stdint.h>
#include "imxrt.h"
#include "fuota_flash.h"

extern void ResetHandler(void);	// Teensyduino's own start

// Restart, before anything of the sketch has run.
__attribute__((section(".startup"), noinline, noreturn, used))
void fuota_go_back(void)
{
	__asm__ volatile("dsb");
	SCB_AIRCR = 0x05FA0004;
	while (1) ;
}

// A new version on trial gets the watchdog before any of its own code runs, so that
// MCUboot can bring the old one back whatever is wrong with the new one.
// Like fuota_reset() this runs before RAM is filled: only flash, registers and the stack.
__attribute__((section(".startup"), noinline, used))
void fuota_guard(void)
{
	uint32_t slot_kb = fuota_board_slot_kb();
	if (fuota_on_trial(slot_kb)) {
		// An update for another flash layout: its files could be where the old version is kept.
		// At the restart MCUboot brings that one back.
		if (slot_kb != FUOTA_SLOT_KB) fuota_go_back();
		fuota_watchdog(300);	// FUOTA.TRIAL_SECONDS
	}

	// MCUboot's flash driver leaves "command done" set. Teensyduino's flash functions
	// (EEPROM, LittleFS, ours) would take it for their own, and the first write would fail.
	FLEXSPI_INTR = FLEXSPI_INTR_IPCMDDONE;
}

// MCUboot jumps here with interrupts off. Teensyduino never turns them on, because
// after a normal reset they already are, and would wait for millis() for ever.
//
// Nothing may fire before Teensyduino has its vector table, so stop SysTick and clear
// what is pending first. MCUboot has already done this for the other interrupts.
//
// It must be in flash (.startup): RAM still has to be filled by ResetHandler.
__attribute__((section(".startup"), naked, used))
void fuota_reset(void)
{
	SYST_CSR = 0;
	SCB_ICSR = SCB_ICSR_PENDSTCLR | SCB_ICSR_PENDSVCLR;
	__asm__ volatile(
		"dsb\n"
		"isb\n"
		"bl fuota_guard\n"
		"cpsie i\n"
		"b ResetHandler\n");
}

// What MCUboot reads: the first stack pointer, then the address to jump to.
// ResetHandler sets its own stack after dividing up the RAM; until then use the top of
// the 512 KB that is there however the RAM is divided.
__attribute__((section(".fuota_vectors"), used))
const uint32_t fuota_vectors[2] = {
	0x20280000,
	(uint32_t)&fuota_reset,
};
