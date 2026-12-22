// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <ESPAsyncWebServer.h>
#include "somfy/Somfy.h"
#ifndef webserver_h
#define webserver_h
class Web {
public:
  void startup();
  void begin();
  // Web Handlers
  bool createAPIToken(const IPAddress ipAddress, char *token);
  bool createAPIToken(const char *payload, char *token);
  bool createAPIPinToken(const IPAddress ipAddress, const char *pin, char *token);
  bool createAPIPasswordToken(const IPAddress ipAddress, const char *username, const char *password, char *token);
  void loadApiSecret();

  // handleStreamFile: filename must NEVER include the .gz suffix.
  // - alwaysGzipped = false (default): AsyncFileResponse serves filename+".gz" itself when
  //   filename alone does not exist.
  // - alwaysGzipped = true: only for files that never exist uncompressed; looks up the .gz
  //   directly instead of a failed exists() then fallback on every request. Not for
  //   shades.cfg/tmp, which may exist uncompressed.
  // Default Cache-Control: no-cache, must-revalidate.
  // - isRootDocument = true: index.html, the only file that references the versioned URLs.
  //   Forces "no-store, no-cache, must-revalidate, max-age=0" and adds CSP and
  //   X-Content-Type-Options.
  // - immutableVersioned = true: index.js/index.css, whose URL carries "?v=<build version>".
  //   "max-age=31536000, immutable" only on a clean release (BUILD_ASSET_CACHE_IMMUTABLE, set by
  //   build_data_image.py): in dev the version may not change, and a long cache serves stale JS/CSS.
  void handleStreamFile(AsyncWebServerRequest *request, const char *filename, const char *contentType, bool isRootDocument = false, bool alwaysGzipped = false, bool immutableVersioned = false);
  // Serves a gzip response from application flash (WebAssets.h): no file is opened, so neither
  // fsLocked nor reader counting. Same headers as handleStreamFile (applyAssetHeaders).
  void handleEmbeddedAsset(AsyncWebServerRequest *request, const uint8_t *data, size_t len, const char *contentType, bool isRootDocument, bool immutableVersioned);
  void applyAssetHeaders(AsyncWebServerResponse *response, bool isRootDocument, bool immutableVersioned);
  void handleNotFound(AsyncWebServerRequest *request);
  void handleDeserializationError(AsyncWebServerRequest *request, DeserializationError &err);
  // JSON error {"status":"ERROR","desc":…} (+ "code" if errCode): one envelope in flash instead of
  // a full literal per call site. Local buffer: g_content may hold a response being written by the
  // same handler.
  void sendError(AsyncWebServerRequest *request, int httpCode, const char *desc, const char *errCode = nullptr);
  void rejectMethod(AsyncWebServerRequest *request);
  bool refuseIfLowMemory(AsyncWebServerRequest *request);
  void openListeners();
  // No "apikey" echo header: the client computes the same deterministic token itself (HMAC of IP
  // and security settings).
  // Same decision as isAuthenticated() but WITHOUT sending a response: required in body/upload
  // callbacks, which run BEFORE the handler. isAuthenticated() wraps it and adds the 401.
  bool checkAuth(AsyncWebServerRequest *request, bool cfg = false);
  bool fromForeignSite(AsyncWebServerRequest *request);
  bool isAuthenticated(AsyncWebServerRequest *request, bool cfg = false);

  // Drains LittleFS file responses still being sent on async_tcp. Call from the main task AFTER
  // setting fsLocked, before writing the filesystem (OTA, language pack); see g_asyncFileReaders in
  // Web.cpp. Returns false when the wait budget runs out; the caller then proceeds anyway.
  bool waitForFileReaders(uint32_t timeoutMs = 2000);

private:
  // HMAC key of the session tokens: random on first boot, persisted in NVS (own namespace). Never
  // expose it in a JSON/MQTT/mDNS response.
  char apiSecret[65] = "";
};
#endif
