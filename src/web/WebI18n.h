// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webi18n_h
#define webi18n_h
#include <ESPAsyncWebServer.h>

// Languages (i18n): /lang, /langDefault, /setLang, /setPendingLang, /setOnboardingDone,
// /getInstalledLangs, /getAvailableLangs, /deleteLang, /uploadLang.
// Registered on the main server (port 80) only, not mirrored on apiServer.
namespace WebI18n {
  void registerRoutes(AsyncWebServer &server);
  void activateFlashLang();
}
#endif
