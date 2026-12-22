// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef sysdiag_h
#define sysdiag_h
#include <Arduino.h>

#define WDT_TIMEOUT_SEC 15

enum class prevent_cause_t : uint8_t { none = 0, time = 1, heap = 2 };
struct prevent_info_t {
  prevent_cause_t cause;
  uint16_t kb;
  uint32_t epoch;
  uint16_t count;
};

namespace SysDiag {
  void begin();
  const char *resetReason();
  void notePreventive(prevent_cause_t cause, uint16_t kb);
  prevent_cause_t bootPreventive();
  bool lastPreventive(prevent_info_t &out);
  void readCrash();
  size_t crashJSON(char *out, size_t len);
  void eraseCrash();
}
#endif
