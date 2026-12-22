// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webscenes_h
#define webscenes_h
#include <ESPAsyncWebServer.h>

namespace WebScenes {
  void handleGetScenes(AsyncWebServerRequest *request);
  void handleScene(AsyncWebServerRequest *request);
  void handleApplyScene(AsyncWebServerRequest *request);
  void registerRoutes(AsyncWebServer &server);
}
#endif
