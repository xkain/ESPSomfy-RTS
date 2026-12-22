// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include "Web.h"
#include "WebCommon.h"
#include "WebStatic.h"
#include "WebAssets.h"

extern Web webServer;

namespace WebStatic {
  // The UI (index.html, index.js, index.css, favicon.svg) is compiled into the firmware, gzipped
  // (build_data_image.py::_write_web_assets_header), so it cannot diverge from the firmware.
  // Only index.js/index.css are versioned: their URL carries "?v=<build version>"
  // (build_data_image.py::resolve_build_version), hence a long cache, on a clean release only
  // (see Web.h).
  static const WebAsset *findAsset(const char *path) {
    for(size_t i = 0; i < WEB_ASSET_COUNT; i++) {
      if(strcmp(WEB_ASSETS[i].path, path) == 0) return &WEB_ASSETS[i];
    }
    return nullptr;
  }
  static void serveAsset(AsyncWebServerRequest *request, const char *path, bool isRootDocument) {
    const WebAsset *a = findAsset(path);
    if(!a) { request->send(404, _encoding_text, "404: Not Found"); return; }
    webServer.handleEmbeddedAsset(request, a->data, a->len, a->contentType, isRootDocument, a->versioned);
  }

  const uint8_t *defaultLangGz(size_t &len) { len = sizeof(WEB_LANG_DEFAULT_GZ); return WEB_LANG_DEFAULT_GZ; }
  const uint8_t *langManifest(size_t &len) { len = sizeof(WEB_LANG_MANIFEST); return WEB_LANG_MANIFEST; }

  void registerRoutes(AsyncWebServer &server) {
    server.on("/", [](AsyncWebServerRequest *request) { serveAsset(request, "/index.html", true); });
    server.on("/index.js", [](AsyncWebServerRequest *request) { serveAsset(request, "/index.js", false); });
    server.on("/index.css", [](AsyncWebServerRequest *request) { serveAsset(request, "/index.css", false); });
    server.on("/favicon.svg", [](AsyncWebServerRequest *request) { serveAsset(request, "/favicon.svg", false); });
    server.on("/manifest.json", [](AsyncWebServerRequest *request) {
      AsyncWebServerResponse *response = request->beginResponse(200, _encoding_json, WEB_LANG_MANIFEST, sizeof(WEB_LANG_MANIFEST));
      webServer.applyAssetHeaders(response, false, false);
      request->send(response);
    });
    // Filesystem files: shades.cfg/tmp (diagnostics, never gzipped).
    server.on("/shades.cfg", [](AsyncWebServerRequest *request) {
      if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
      if(!webServer.isAuthenticated(request, true)) return;
      webServer.handleStreamFile(request, "/shades.cfg", _encoding_text);
    });
    server.on("/shades.tmp", [](AsyncWebServerRequest *request) {
      if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
      if(!webServer.isAuthenticated(request, true)) return;
      webServer.handleStreamFile(request, "/shades.tmp", _encoding_text);
    });
    // No bitmap image route: the UI only uses SVG, all inline in the index.html sprite. A future
    // image goes into EMBEDDED_ROUTES (build_data_image.py), not the filesystem.
  }
}
