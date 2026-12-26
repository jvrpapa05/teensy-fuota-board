// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "FUOTA.h"
#include "fuota_flash.h"

// Teensyduino's own flash functions, which its EEPROM library uses. They run from RAM.
extern "C" {
void eepromemu_flash_write(void *addr, const void *data, uint32_t len);
void eepromemu_flash_erase_sector(void *addr);
void ResetHandler(void);
void fuota_restart(void);
}

FUOTAClass FUOTA;

// MCUboot expects an update one sector into slot1, and needs the last one for itself.
static const uint32_t UPDATE = FUOTA_SLOT1 + FUOTA_SECTOR;
static const uint32_t LAST_SECTOR = FUOTA_SLOT1 + FUOTA_SLOT_SIZE - FUOTA_SECTOR;

bool fuota_erase(uint32_t addr) {
  const uint32_t *p = (const uint32_t *)addr, *end = p + FUOTA_SECTOR / 4;
  while (p < end && *p == 0xFFFFFFFF) p++;
  if (p == end) return true;  // it is empty already
  eepromemu_flash_erase_sector((void *)addr);
  for (p = (const uint32_t *)addr; p < end; p++) {
    if (*p != 0xFFFFFFFF) return false;
  }
  return true;
}

// len must be a multiple of 8: eepromemu_flash_write feeds the rest to the flash controller
// in halfwords and bytes, which is not known to work. Pad with 0xFF, which changes nothing.
bool fuota_program(uint32_t addr, const void *data, uint32_t len) {
  eepromemu_flash_write((void *)addr, data, len);
  return memcmp((const void *)addr, data, len) == 0;
}

bool FUOTAClass::fail(const char *why) {
  problem = why;
  receiving = false;
  return false;
}

uint32_t fuota_layout(const void *record) {
  uint32_t slot_kb;
  if (memcmp(record, "FUOTA layout", 12)) return 2048;
  memcpy(&slot_kb, (const uint8_t *)record + 12, 4);
  return slot_kb;
}

// Never with a sketch for another flash layout: it would look for updates in the wrong place.
bool FUOTAClass::available() {
  return (uint32_t)&ResetHandler >= FUOTA_SLOT0 && fuota_board_slot_kb() == FUOTA_SLOT_KB;
}

bool FUOTAClass::on_trial() {
  return available() && fuota_on_trial(FUOTA_SLOT_KB);
}

bool FUOTAClass::pending() {
  static const uint32_t magic[4] = {FUOTA_MAGIC_0, FUOTA_MAGIC_1, FUOTA_MAGIC_2, FUOTA_MAGIC_3};
  return available() && memcmp((const void *)FUOTA_MAGIC(FUOTA_SLOT1), magic, sizeof(magic)) == 0;
}

const char *FUOTAClass::firmware_version() {
  static char text[16];
  if (!available()) return "?";
  const uint8_t *v = (const uint8_t *)FUOTA_SLOT0 + 20;
  snprintf(text, sizeof(text), "%u.%u.%u", v[0], v[1], v[2] | v[3] << 8);
  return text;
}

bool FUOTAClass::begin(uint32_t size, uint32_t from) {
  problem = "";
  receiving = false;
  if (!available()) return fail("not started by MCUboot");
  // slot1 still holds the version to go back to.
  if (on_trial()) return fail("confirm this version first");
  if (size < 1024 || size > MAX_SIZE) return fail("wrong size");
  // The end first: without it, MCUboot ignores whatever else is in slot1.
  if (!fuota_erase(LAST_SECTOR) || !fuota_erase(FUOTA_SLOT1)) return fail("flash erase failed");
  if (from && (from % FUOTA_SECTOR || from >= size || *(const uint32_t *)UPDATE != FUOTA_IMAGE)) return fail("nothing to continue");
  total = size;
  received = from;
  receiving = true;
  return true;
}

bool FUOTAClass::flush_page() {
  uint32_t len = received % sizeof(page) ? received % sizeof(page) : sizeof(page);
  uint32_t addr = UPDATE + received - len;
  while (len % 8) page[len++] = 0xFF;
  if (addr % FUOTA_SECTOR == 0 && !fuota_erase(addr)) return fail("flash erase failed");
  if (!fuota_program(addr, page, len)) return fail("flash write failed");
  return true;
}

bool FUOTAClass::write(const void *data, uint32_t len) {
  if (!receiving) return *problem ? false : fail("begin() is missing");
  if (len > total - received) return fail("more data than announced");
  const uint8_t *from = (const uint8_t *)data;
  while (len) {
    uint32_t at = received % sizeof(page), n = sizeof(page) - at;
    if (n > len) n = len;
    memcpy(page + at, from, n);
    if (received == 0 && at + n >= 4) {
      uint32_t first;
      memcpy(&first, page, 4);
      if (first != FUOTA_IMAGE) return fail("this is not an update.bin");
    }
    from += n;
    len -= n;
    received += n;
    if ((received % sizeof(page) == 0 || received == total) && !flush_page()) return false;
  }
  return true;
}

bool FUOTAClass::finish() {
  if (!receiving) return *problem ? false : fail("begin() is missing");
  if (received != total) return fail("the update is incomplete");
  if (*(const uint32_t *)UPDATE != FUOTA_IMAGE) return fail("this is not an update.bin");
  if (fuota_layout((const void *)(UPDATE + FUOTA_LAYOUT_UPDATE)) != FUOTA_SLOT_KB) return fail(FUOTA_OTHER_LAYOUT);
  receiving = false;
  // MCUboot checks the signature itself, at the restart.
  const uint32_t magic[4] = {FUOTA_MAGIC_0, FUOTA_MAGIC_1, FUOTA_MAGIC_2, FUOTA_MAGIC_3};
  return fuota_program(FUOTA_MAGIC(FUOTA_SLOT1), magic, sizeof(magic)) || fail("flash write failed");
}

bool FUOTAClass::confirm() {
  if (!on_trial()) return true;
  const uint8_t ok[8] = {1, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF};
  if (!fuota_program(FUOTA_IMAGE_OK(FUOTA_SLOT0), ok, sizeof(ok))) return fail("flash write failed");
  __disable_irq();
  fuota_watchdog(0);
  __enable_irq();
  return true;
}

void fuota_restart(void) {
  __disable_irq();
#if defined(__arm__)  // not in tests/host
  asm volatile("dsb");
#endif
  SCB_AIRCR = 0x05FA0004;
  while (1) ;
}

void FUOTAClass::restart() {
  Serial.flush();
  delay(50);
  USB1_USBCMD = 0;  // let the PC see that the board goes away
  delay(50);
  fuota_restart();
}
