// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
// Host stand-in for src/ConfigSettings.h, which pulls in NVS, WiFi and ArduinoJson.
#ifndef NATIVE_STUB_CONFIGSETTINGS_H
#define NATIVE_STUB_CONFIGSETTINGS_H
#include <Arduino.h>

struct ConfigSettings {
  bool enableDebugLogs = false;
};
#endif
