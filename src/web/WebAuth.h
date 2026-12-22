// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webauth_h
#define webauth_h
#include <ESPAsyncWebServer.h>

// Authentication and session context: /login, /loginContext, /getSecurity, /saveSecurity.
// handleLogin is exported because Web::begin() also mirrors it on apiServer (port 8081).
namespace WebAuth {
  void handleLogin(AsyncWebServerRequest *request);
  void registerRoutes(AsyncWebServer &server);
}
#endif
