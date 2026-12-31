// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
// Host stand-in for the CC1101 driver: a fixed RSSI, no radio.
#ifndef NATIVE_STUB_CC1101_H
#define NATIVE_STUB_CC1101_H
struct CC1101Stub {
  int rssi = -60;
  int getRssi() { return rssi; }
};
inline CC1101Stub ELECHOUSE_cc1101;
#endif
