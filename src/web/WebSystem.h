// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef websystem_h
#define websystem_h
#include <ESPAsyncWebServer.h>
#include <atomic>

// System, firmware, backup and discovery routes. registerRoutes() registers on the main server:
// /upnp.xml, /controller, /backup, /restore, /rebootInstall, /updateInstall, /updateShadeConfig,
// /log, /crash, /reboot, /factoryReset.
// The handlers below are exported because Web::begin() mirrors them on apiServer (8081):
// /controller, /backup and /reboot in addition to the main server, /discovery only there.
namespace WebSystem {
  void handleDiscovery(AsyncWebServerRequest *request);
  void handleController(AsyncWebServerRequest *request);
  void handleBackup(AsyncWebServerRequest *request, bool attach = false);
  void handleReboot(AsyncWebServerRequest *request);
  void registerRoutes(AsyncWebServer &server);
  extern std::atomic<bool> installUploading;
}
#endif
