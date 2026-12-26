// Copyright (c) 2026 PHITES, https://innotech.ph. SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "fuota_restart.h"

#if defined(__arm__)
#include "imxrt.h"

static uint32_t reasons;

// The chip adds each new reason to the ones before, until somebody clears them.
void fuota_restart_begin(void) { reasons = SRC_SRSR; }

uint32_t fuota_restart_reason(void) {
  if (reasons & (SRC_SRSR_WDOG_RST_B | SRC_SRSR_WDOG3_RST_B)) return FUOTA_RESTART_WATCHDOG;
  if (reasons & (SRC_SRSR_JTAG_RST_B | SRC_SRSR_JTAG_SW_RST)) return FUOTA_RESTART_DEBUGGER;
  if (reasons & SRC_SRSR_LOCKUP_SYSRESETREQ) return FUOTA_RESTART_SOFTWARE;
  if (reasons & SRC_SRSR_IPP_USER_RESET_B) return FUOTA_RESTART_PIN;
  if (reasons & SRC_SRSR_IPP_RESET_B) return FUOTA_RESTART_POWER_ON;
  return FUOTA_RESTART_UNKNOWN;
}

// Only what was there at the start. Not earlier, so that a sketch can still print CrashReport.
void fuota_restart_reported(void) { SRC_SRSR = reasons; }
#endif
