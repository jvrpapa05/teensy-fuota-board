// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Keeps a crash, then lets Teensyduino's own handler go on: it makes its CrashReport, waits
// 8 seconds, and restarts the board.

#include <stddef.h>
#include <string.h>
#include "imxrt.h"
#include "fuota_crash.h"

#define MAGIC 0x31435546	// "FUC1"
#define RAM1_START 0x20000000

extern void unused_interrupt_vector(void);	// Teensyduino's handler
extern unsigned long _estack;
extern const uint8_t fuota_build_id_note[], fuota_build_id_note_end[];	// from the linker script

// Near the end of RAM2, in all versions: the chip's ROM, MCUboot and Teensyduino's start leave
// it alone. The ROM uses the first 32 KB.
__attribute__((section(".fuota_crash"), used)) static struct fuota_crash kept;

// Not the sketch's stack: that may be what is full.
__attribute__((used)) static uint32_t handler_stack[128];
static uint32_t length;

static uint32_t check(void)
{
	const uint8_t *p = (const uint8_t *)&kept;
	uint32_t hash = 2166136261u;	// FNV-1a
	for (uint32_t i = 0; i < offsetof(struct fuota_crash, data) + kept.length; i++) hash = (hash ^ p[i]) * 16777619u;
	return hash;
}

static bool valid(void)
{
	return kept.magic == MAGIC && kept.length <= sizeof(kept.data) && kept.check == check();
}

static void add(const void *data, uint32_t size)
{
	memcpy(kept.data + length, data, size);
	length += size;
}

static void add_memory(const void *start, uint32_t size)
{
	struct __attribute__((packed)) { char id; uint16_t version; uint32_t start, end; } header =
		{'M', 1, (uint32_t)start, (uint32_t)start + size};
	add(&header, sizeof(header));
	add(start, size);
}

// frame: r0-r3, r12, lr, pc, xpsr, as the CPU saved them. saved: r4-r11.
__attribute__((used)) static void keep(const uint32_t *frame, const uint32_t *saved, uint32_t exc_return)
{
	static struct { uint32_t count, time; } mark;
	struct __attribute__((packed)) {
		char file_id[2]; uint16_t file_version, cpu; uint8_t pointer_bits, flag; uint32_t reason;
		char id; uint16_t version, size;
		uint32_t reg[19];
	} head = {{'Z', 'E'}, 2, 3, 5, 0, 0, 'A', 3, sizeof(head.reg), {0}};
	uint32_t at = (uint32_t)frame, end = (uint32_t)&_estack;

	mark.count = kept.magic == MAGIC ? kept.count + 1 : 1;
	mark.time = ARM_DWT_CYCCNT;
	length = 0;
	if (at >= RAM1_START && at + 32 <= end) {
		memcpy(head.reg, frame, 32);
		at += exc_return & 0x10 ? 32 : 104;			// with the FPU's registers
		if (frame[7] & 0x200) at += 4;				// the CPU had aligned it
	}
	head.reg[8] = at;
	memcpy(&head.reg[9], saved, 32);
	add(&head, sizeof(head));
	if (at >= RAM1_START && at < end) {
		uint32_t room = sizeof(kept.data) - length - 2 * 11 - sizeof(mark);
		add_memory((const void *)at, end - at < room ? end - at : room);
	}
	add_memory(&mark, sizeof(mark));	// so that no two crashes are the same: the server counts them by their hash

	kept.magic = MAGIC;
	kept.length = length;
	kept.count = mark.count;
	kept.cfsr = SCB_CFSR;
	kept.address = SCB_CFSR & 0x8000 ? SCB_BFAR : SCB_CFSR & 0x80 ? SCB_MMFAR : 0;
	kept.pc = head.reg[6];
	kept.lr = head.reg[5];
	memset(kept.build_id, 0, sizeof(kept.build_id));
	if (fuota_build_id()) memcpy(kept.build_id, fuota_build_id(), sizeof(kept.build_id));
	kept.check = check();
	arm_dcache_flush(&kept, sizeof(kept));
}

__attribute__((naked)) static void crashed(void)
{
	__asm__ volatile(
		"cpsid i\n"
		"mov r0, sp\n"				// Teensyduino uses no other stack
		"ldr r1, =handler_stack + 512\n"
		"mov sp, r1\n"
		"push {r0, lr}\n"
		"push {r4-r11}\n"
		"mov r1, sp\n"
		"mov r2, lr\n"
		"bl keep\n"
		"pop {r4-r11}\n"
		"pop {r0, lr}\n"
		"mov sp, r0\n"
		"b unused_interrupt_vector\n");
}

void fuota_crash_begin(void)
{
	for (int i = 3; i <= 6; i++) _VectorsRam[i] = crashed;	// hard, memory, bus and usage fault
	__asm__ volatile("dsb");
}

const struct fuota_crash *fuota_crash_kept(void) { return valid() ? &kept : NULL; }

void fuota_crash_forget(void)
{
	kept.length = 0;	// the count goes on
	kept.check = 0;
	arm_dcache_flush(&kept, sizeof(kept));
}

const uint8_t *fuota_build_id(void)
{
	return fuota_build_id_note_end - fuota_build_id_note == 16 + FUOTA_BUILD_ID_SIZE ? fuota_build_id_note + 16 : NULL;
}
