// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webnetwork_h
#define webnetwork_h
#include <ESPAsyncWebServer.h>

// Network / Wi-Fi / Ethernet / MQTT / general settings: /scanaps, /setgeneral, /setNetwork,
// /testLed, /setIP, /connectwifi, /modulesettings, /networksettings, /connectmqtt, /mqttsettings.
// Registered on the main server (port 80) only, not mirrored on apiServer.
namespace WebNetwork {
  void registerRoutes(AsyncWebServer &server);
}
#endif
