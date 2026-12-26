/*
 * Teensy 4.1 sketch started by MCUboot from slot0.
 *
 * This is imxrt1062_t41.ld of Teensyduino 1.62.0, changed only where marked FUOTA.
 * On a new Teensyduino, compare that file again and carry its changes over.
 *
 * FLASH starts after MCUboot (256 KB) and the image header (1 KB). The slot is 2 MB;
 * its last 64 KB stay free for the signature and what MCUboot needs to swap.
 * Keep in step with bootloader/flash-layout.dtsi and tools/build-sketch.sh.
 */
MEMORY
{
	ITCM (rx):  ORIGIN = 0x00000000, LENGTH = 512K
	DTCM (rw):  ORIGIN = 0x20000000, LENGTH = 512K
	RAM (rw):   ORIGIN = 0x20200000, LENGTH = 512K
	FLASH (rx): ORIGIN = 0x60040400, LENGTH = 1983K	/* FUOTA */
	ERAM (rw):  ORIGIN = 0x70000000, LENGTH = 32768K
}

ENTRY(fuota_vectors)	/* FUOTA */

SECTIONS
{
	.text.headers : {
		/* FUOTA: MCUboot wants a vector table here. The flash configuration and
		 * boot data for the chip's ROM are in MCUboot's own image instead. */
		KEEP(*(.fuota_vectors))
		. = ALIGN(1024);
	} > FLASH

	.text.code : {
		KEEP(*(.startup))
		*(.flashmem*)
		. = ALIGN(4);
		KEEP(*(.init))
		__preinit_array_start = .;
		KEEP (*(.preinit_array))
		__preinit_array_end = .;
		__init_array_start = .;
		KEEP (*(.init_array))
		__init_array_end = .;
		. = ALIGN(4);
	} > FLASH

	.text.progmem : {
		*(.progmem*)
		. = ALIGN(4);
	} > FLASH

	/* FUOTA: identifies this build, so that Tracegale finds the .elf of a crash. */
	.note.gnu.build-id : {
		fuota_build_id_note = .;
		KEEP(*(.note.gnu.build-id))
		fuota_build_id_note_end = .;
		. = ALIGN(4);
	} > FLASH

	/* FUOTA: the 32 bytes that the MPU keeps free, to trap a NULL pointer, are before this
	 * section instead of in it. With a section at address 0, GDB would take the functions that
	 * the linker left out, which are at 0 in the debug information, for code of the sketch. */
	.text.itcm 32 : {
		*(.fastrun)
		*(.text*)
		. = ALIGN(16);
	} > ITCM  AT> FLASH

	.ARM.exidx : {
		__exidx_start = .;
		*(.ARM.exidx* .ARM.extab.text* .gnu.linkonce.armexidx.*)
		__exidx_end = .;
	} > ITCM  AT> FLASH

	.data : {
		*(.endpoint_queue)   
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(.rodata*)))
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(.data*)))
		KEEP(*(.vectorsram))
	} > DTCM  AT> FLASH

	.bss ALIGN(4) : {
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(.bss*)))
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(COMMON)))
		. = ALIGN(32);
		. = . + 32; /* MPU to trap stack overflow */
	} > DTCM

	.bss.dma (NOLOAD) : {
		*(.hab_log)
		*(.dmabuffers)
		. = ALIGN(32);
	} > RAM

	/* FUOTA: a crash, for after the restart. At the same address in every version, and just
	 * before Teensyduino's CrashReport (0x2027FF80): the chip's ROM uses the first
	 * 32 KB of RAM2. On a board, a restart changed only those (2026-12-17). */
	.fuota_crash 0x2027EF00 (NOLOAD) : {
		*(.fuota_crash)
	} > RAM

	.bss.extram (NOLOAD) : {
		*(SORT_BY_ALIGNMENT(SORT_BY_NAME(.externalram)))
		. = ALIGN(32);
	} > ERAM

	.text.csf : {
		FILL(0xFF)
		. = ALIGN(1024);
		__text_csf_end = .;
	} > FLASH

	_stext = ADDR(.text.itcm);
	_etext = ADDR(.text.itcm) + SIZEOF(.text.itcm) + SIZEOF(.ARM.exidx);
	_stextload = LOADADDR(.text.itcm);

	_sdata = ADDR(.data);
	_edata = ADDR(.data) + SIZEOF(.data);
	_sdataload = LOADADDR(.data);

	_sbss = ADDR(.bss);
	_ebss = ADDR(.bss) + SIZEOF(.bss);

	_heap_start = ADDR(.bss.dma) + SIZEOF(.bss.dma);
	_heap_end = SIZEOF(.fuota_crash) ? ADDR(.fuota_crash) : ORIGIN(RAM) + LENGTH(RAM);	/* FUOTA */

	_extram_start = ADDR(.bss.extram);
	_extram_end = ADDR(.bss.extram) + SIZEOF(.bss.extram);

	_itcm_block_count = (ADDR(.text.itcm) + SIZEOF(.text.itcm) + SIZEOF(.ARM.exidx) + 0x7FFF) >> 15;
	_flexram_bank_config = 0xAAAAAAAA | ((1 << (_itcm_block_count * 2)) - 1);
	_estack = ORIGIN(DTCM) + ((16 - _itcm_block_count) << 15);

	/* FUOTA: LittleFS_Program takes everything below this offset as the program, so
	 * name the end of slot1. It then refuses a size that would reach into the slots. */
	_flashimagelen = 0x440000;
	_teensy_model_identifier = 0x25;

	/DISCARD/ : { *(.flashconfig) *(.ivt) *(.bootdata) *(.csf) }	/* FUOTA */

	.debug_info     0 : { *(.debug_info) }
	.debug_abbrev   0 : { *(.debug_abbrev) }
	.debug_line     0 : { *(.debug_line) }
	.debug_frame    0 : { *(.debug_frame) }
	.debug_str      0 : { *(.debug_str) }
	.debug_loc      0 : { *(.debug_loc) }

}

ASSERT(ADDR(.fuota_crash) + SIZEOF(.fuota_crash) <= 0x2027FF80, "fuota_crash.c: too large for its place")
ASSERT(DEFINED(fuota_vectors), "The sketch must have: #include <FUOTA.h>")
