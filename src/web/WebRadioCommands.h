// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webradiocommands_h
#define webradiocommands_h
#include <ESPAsyncWebServer.h>

// Somfy RF routes: commands, positions, sensor, pairing, linked remotes, repeaters, listeners,
// frequency scan, radio settings.
// The handlers declared below are also mounted as-is on apiServer (port 8081) by Web::begin(),
// in addition to registerRoutes() on the main server.
namespace WebRadioCommands {
  void handleShadeCommand(AsyncWebServerRequest *request);
  void handleGroupCommand(AsyncWebServerRequest *request);
  void handleTiltCommand(AsyncWebServerRequest *request);
  void handleRepeatCommand(AsyncWebServerRequest *request);
  void handleSetPositions(AsyncWebServerRequest *request);
  void handleSetSensor(AsyncWebServerRequest *request);
  void handleHomeCommand(AsyncWebServerRequest *request);
  void registerRoutes(AsyncWebServer &server);
}
#endif
