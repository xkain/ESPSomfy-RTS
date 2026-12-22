// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webstatic_h
#define webstatic_h
#include <ESPAsyncWebServer.h>

// Static files: the page, its JS/CSS, the favicon, the factory language and the language
// manifest, compiled into the application (WebAssets.h, included here only), plus the
// shades.cfg/shades.tmp exports read from the filesystem.
namespace WebStatic {
  void registerRoutes(AsyncWebServer &server);
  const uint8_t *defaultLangGz(size_t &len);
  const uint8_t *langManifest(size_t &len);
}
#endif
