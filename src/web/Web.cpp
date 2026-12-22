// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <WiFi.h>
#include <LittleFS.h>
#include <esp_task_wdt.h>
#include <esp_random.h>
#include <Preferences.h>
#include "mbedtls/md.h"
#include "ConfigSettings.h"
#include "ConfigFile.h"
#include "Utils.h"
// ENABLE_DEV_CORS disables the anti-CSRF check and opens the API to any page on the LAN: reserved
// to esp32_dev, the only environment that sets FW_TRACE.
#if defined(ENABLE_DEV_CORS) && !FW_TRACE
#error "ENABLE_DEV_CORS is for the esp32_dev environment only (see platformio.ini)"
#endif
#include "somfy/Somfy.h"
#include "WResp.h"
#include "Web.h"
#include "FwInfo.h"
#include "WebCommon.h"
#include "WebStatic.h"
#include "WebAuth.h"
#include "WebI18n.h"
#include "WebRemotes.h"
#include "WebNetwork.h"
#include "WebSystem.h"
#include "WebShadesRest.h"
#include "WebScenes.h"
#include "WebRadioCommands.h"

extern ConfigSettings settings;
extern Web webServer;

char g_content[WEB_MAX_RESPONSE];

// General responses
const char _response_404[] = "404: Service Not Found";

// Encodings
const char _encoding_text[] = "text/plain";
const char _encoding_html[] = "text/html";
const char _encoding_json[] = "application/json";

// CSP of the root document (index.html) only; assets execute nothing by themselves.
// 'unsafe-inline' is required for scripts and styles: index.html has an inline <script> (theme
// detection before first paint), onclick= attributes and many inline style="". connect-src must
// list every origin the UI contacts by XHR/fetch/WebSocket (WebSocket on port 8080, see
// Sockets.cpp; raw.githubusercontent.com for language packs): the browser blocks any other
// origin silently.
static const char _csp[] PROGMEM =
  "default-src 'self'; script-src 'self' 'unsafe-inline'; "
  "style-src 'self' 'unsafe-inline'; img-src 'self' data:; "
  // xkain.github.io: update catalog, images and release notes (OTA_CATALOG_URL, 00-bootstrap.js).
  // Without it the Firmware page reads nothing: the browser blocks the request ("NetworkError").
  "connect-src 'self' https://xkain.github.io https://raw.githubusercontent.com "
  "ws://*:8080 wss://*:8080; "
  "object-src 'none'; base-uri 'self'; frame-ancestors 'none'";

AsyncWebServer apiServer(8081);
AsyncWebServer server(80);
void Web::startup() {
  Serial.println("Launching web server...");
  this->loadApiSecret();
}
// HMAC payload built in a stack buffer, not by String concatenation: these functions run on every
// authenticated request (Web::checkAuth). Sizes: PIN at most 4 chars, username and password at
// most 32 (char[5]/char[33] in SecuritySettings), plus a 15-char IPv4 address and 2 separators.
bool Web::createAPIPinToken(const IPAddress ipAddress, const char *pin, char *token) {
  char payload[48];
  snprintf(payload, sizeof(payload), "%s:%u.%u.%u.%u", pin, ipAddress[0], ipAddress[1], ipAddress[2], ipAddress[3]);
  return this->createAPIToken(payload, token);
}
bool Web::createAPIPasswordToken(const IPAddress ipAddress, const char *username, const char *password, char *token) {
  char payload[96];
  snprintf(payload, sizeof(payload), "%s:%s:%u.%u.%u.%u", username, password, ipAddress[0], ipAddress[1], ipAddress[2], ipAddress[3]);
  return this->createAPIToken(payload, token);
}
void Web::loadApiSecret() {
  Preferences p;
  p.begin("authkey", false);
  String existing = p.getString("secret", "");
  if(existing.length() == sizeof(this->apiSecret) - 1) {
    strlcpy(this->apiSecret, existing.c_str(), sizeof(this->apiSecret));
  }
  else {
    uint8_t buf[32];
    esp_fill_random(buf, sizeof(buf));
    char *w = this->apiSecret;
    for(uint8_t i = 0; i < sizeof(buf); i++) w += sprintf(w, "%02x", (int)buf[i]);
    p.putString("secret", this->apiSecret);
    Serial.println(F("Generated new API signing secret."));
  }
  p.end();
}
// mbedtls_md_setup() allocates twice on the heap (SHA-256 context and, in HMAC mode, a
// 2*block_size buffer), released only by mbedtls_md_free(): without it every call leaks ~264
// bytes and fragments the largest free block. This runs for every authenticated HTTP request and
// every WebSocket handshake.
// mbedtls_md_init() first: md_free() requires an initialized context, and setup() leaves it
// untouched when it fails.
bool Web::createAPIToken(const char *payload, char *token) {
    byte hmacResult[32];
    mbedtls_md_context_t ctx;
    mbedtls_md_init(&ctx);
    token[0] = '\0';
    if(mbedtls_md_setup(&ctx, mbedtls_md_info_from_type(MBEDTLS_MD_SHA256), 1) != 0) {
        // Heap exhausted: leave `token` EMPTY and report failure. Callers must treat it as not
        // authenticated: the UI sends an empty `apikey:` header while no session is open
        // (10-core-utils.js), which would otherwise match.
        mbedtls_md_free(&ctx);
        return false;
    }
    mbedtls_md_hmac_starts(&ctx, (const unsigned char *)this->apiSecret, strlen(this->apiSecret));
    mbedtls_md_hmac_update(&ctx, (const unsigned char *)payload, strlen(payload));
    mbedtls_md_hmac_finish(&ctx, hmacResult);
    mbedtls_md_free(&ctx);
    char *p = token;
    for(size_t i = 0; i < sizeof(hmacResult); i++) p += sprintf(p, "%02x", (int)hmacResult[i]);
    return true;
}
bool Web::createAPIToken(const IPAddress ipAddress, char *token) {
    // checkAuth() needs this result to tell "token does not match" from "token not computable".
    if(settings.Security.type == security_types::Password) return createAPIPasswordToken(ipAddress, settings.Security.username, settings.Security.password, token);
    else if(settings.Security.type == security_types::PinEntry) return createAPIPinToken(ipAddress, settings.Security.pin, token);
    char payload[24];
    snprintf(payload, sizeof(payload), "%u.%u.%u.%u", ipAddress[0], ipAddress[1], ipAddress[2], ipAddress[3]);
    return createAPIToken(payload, token);
}
// See WebCommon.h.
void asyncBodyHandler(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
  if(total == 0) return;
  // `total` is the Content-Length announced by the client: without a cap, one request could hold a
  // large contiguous block for its whole lifetime, including on /login, unauthenticated by design.
  // Above the cap nothing is allocated, so asyncHasBody() returns false and the handler takes its
  // own "no body" path: onBody callbacks run BEFORE the handler, a response sent from here would be
  // overwritten anyway.
  if(total > ASYNC_MAX_BODY_BYTES) {
    if(index == 0)
      Serial.printf("Body of %s rejected: %u bytes > limit %u\n",
        request->url().c_str(), (unsigned)total, (unsigned)ASYNC_MAX_BODY_BYTES);
    return;
  }
  if(request->_tempObject == nullptr) {
    request->_tempObject = malloc(total + 1);
    if(request->_tempObject == nullptr) return;
    ((char*)request->_tempObject)[total] = '\0';
  }
  // Defensive: the parser normally bounds the chunks to Content-Length, but the buffer size comes
  // from the client.
  if(index + len > total) return;
  memcpy((uint8_t*)request->_tempObject + index, data, len);
}
// See WebCommon.h for these three functions.
static volatile bool g_fsUploadHoldsLock = false;
static File g_fsUploadFile;
bool fsUploadLockAcquire(const char *path) {
  if(fsLocked) return false;
  g_fsUploadFile = LittleFS.open(path, "w");
  if(!g_fsUploadFile) return false;
  fsLocked = true;
  g_fsUploadHoldsLock = true;
  return true;
}
bool fsUploadWrite(const uint8_t *data, size_t len) {
  if(!g_fsUploadHoldsLock || !g_fsUploadFile) return false;
  return g_fsUploadFile.write(data, len) == len;
}
void fsUploadLockRelease() {
  if(!g_fsUploadHoldsLock) return;
  g_fsUploadHoldsLock = false;
  // Close HERE only: the ownership flag is the only thing that knows whether this handle is still
  // ours. A late disconnect callback (see WebCommon.h) finds it false and leaves another upload's
  // file alone.
  if(g_fsUploadFile) g_fsUploadFile.close();
  fsLocked = false;
}
bool fsLockTake() {
  bool expected = false;
  return fsLocked.compare_exchange_strong(expected, true);
}
void fsLockGive() { fsLocked = false; }
void fsRemoveTemp(const char *path) {
  if(!fsLockTake()) return;
  LittleFS.remove(path);
  fsLockGive();
}
bool asyncHasBody(AsyncWebServerRequest *request) {
  return request->_tempObject != nullptr;
}
String asyncGetBody(AsyncWebServerRequest *request) {
  return request->_tempObject ? String((char*)request->_tempObject) : String();
}
static char g_noBody[1] = "";
char *asyncBodyPtr(AsyncWebServerRequest *request) {
  return request->_tempObject ? (char *)request->_tempObject : g_noBody;
}
size_t asyncBodyLen(AsyncWebServerRequest *request) {
  return request->_tempObject ? strlen((char *)request->_tempObject) : 0;
}

// Set by build_data_image.py::_set_build_cache_flag as a CPPDEFINE: 1 on a clean release (?v=
// without "-dev-"), 0 otherwise. Defaults to 0 where the pre-script does not run: never a long
// cache.
#ifndef BUILD_ASSET_CACHE_IMMUTABLE
#define BUILD_ASSET_CACHE_IMMUTABLE 0
#endif

// LittleFS file responses still being sent on async_tcp. AsyncFileResponse keeps its `File` OPEN for
// the whole transfer, so the fsLocked test in handleStreamFile() only covers the moment of the
// request. Without this counter an OTA could write LittleFS on the main task while async_tcp holds
// a read handle open, which trips the internal assert "lfs_mlist_isopen". The counter drops when
// the transfer really ends (response destroyed in AsyncWebServerRequest::_onAck()), not when the
// keep-alive connection closes.
static std::atomic<uint16_t> g_asyncFileReaders{0};

// Subclass only to observe the lifetime of AsyncFileResponse's `File`; behavior unchanged.
// fs::FS fully qualified, NOT `FS`: AsyncFileResponse privately declares `using FS = fs::FS`, which
// hides the global name inside derived classes ("'using FS = class fs::FS' is private").
class TrackedFileResponse : public AsyncFileResponse {
  public:
    TrackedFileResponse(fs::FS &fs, const String &path, const char *contentType)
      : AsyncFileResponse(fs, path, contentType) { g_asyncFileReaders++; }
    ~TrackedFileResponse() { g_asyncFileReaders--; }
};

bool Web::waitForFileReaders(uint32_t timeoutMs) {
  // Call only AFTER setting fsLocked: the lock stops new file responses (handleStreamFile() answers
  // 503), this only drains those in flight; otherwise a steady request stream could keep the
  // counter above zero. Lock-then-drain, no reader-side lock: parallel asset reads stay concurrent.
  uint32_t start = millis();
  while(g_asyncFileReaders > 0) {
    if((uint32_t)(millis() - start) >= timeoutMs) {
      // Deliberately non-blocking past the budget: better to go on than freeze the main task on a
      // transfer that never ends (a client gone without FIN keeps the counter at 1 until TCP timeout).
      Serial.printf("Timed out waiting for file readers (%u still running)\n",
        (unsigned)g_asyncFileReaders);
      return false;
    }
    wdtReset();
    delay(10);
  }
  return true;
}

void Web::handleStreamFile(AsyncWebServerRequest *request, const char *filename, const char *contentType, bool isRootDocument, bool alwaysGzipped, bool immutableVersioned) {
  if(fsLocked) {
    // 503 + Retry-After, not 500: the file exists but is temporarily locked (language install,
    // OTA). index.html then retries instead of taking its dev fallback (see __onAssetError).
    AsyncWebServerResponse *busy = request->beginResponse(503, _encoding_json, "{\"status\":\"ERROR\",\"desc\":\"Filesystem update in progress\"}");
    busy->addHeader("Retry-After", "5");
    request->send(busy);
    return;
  }
  AsyncWebServerResponse *response;
  if(alwaysGzipped) {
    // See Web.h: these files never exist uncompressed, so look up the .gz directly.
    String gzFilename = String(filename) + ".gz";
    if(!LittleFS.exists(gzFilename)) {
      request->send(404, _encoding_text, "404: Not Found");
      return;
    }
    wdtReset();
    // TrackedFileResponse instead of request->beginResponse(LittleFS, ...), which only builds an
    // AsyncFileResponse: same response, counted in g_asyncFileReaders.
    response = new TrackedFileResponse(LittleFS, gzFilename, contentType);
    response->addHeader("Content-Encoding", "gzip");
  }
  else {
    // shades.cfg lives on the cfg partition (CfgStore): /shades.cfg must read it there, everything
    // else is on the main filesystem.
    fs::FS &fs = CfgStore::fsFor(filename);
    if(!fs.exists(filename) && !fs.exists(String(filename) + ".gz")) {
      request->send(404, _encoding_text, "404: Not Found");
      return;
    }
    wdtReset();
    // The fallback to filename+".gz" is done by the AsyncFileResponse constructor itself.
    response = new TrackedFileResponse(fs, filename, contentType);
  }
  this->applyAssetHeaders(response, isRootDocument, immutableVersioned);
  request->send(response);
  wdtReset();
}
void Web::handleEmbeddedAsset(AsyncWebServerRequest *request, const uint8_t *data, size_t len, const char *contentType, bool isRootDocument, bool immutableVersioned) {
  AsyncWebServerResponse *response = request->beginResponse(200, contentType, data, len);
  response->addHeader("Content-Encoding", "gzip");
  this->applyAssetHeaders(response, isRootDocument, immutableVersioned);
  request->send(response);
}
void Web::applyAssetHeaders(AsyncWebServerResponse *response, bool isRootDocument, bool immutableVersioned) {
  if(isRootDocument) {
    // Never cache the document that references the ?v= versioned URLs of the other assets.
    response->addHeader("Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    // String(FPSTR(...)): addHeader() has no const __FlashStringHelper* overload.
    response->addHeader("Content-Security-Policy", String(FPSTR(_csp)));
    response->addHeader("X-Content-Type-Options", "nosniff");
  }
  else if(immutableVersioned && BUILD_ASSET_CACHE_IMMUTABLE) {
    // Clean release only (BUILD_ASSET_CACHE_IMMUTABLE): content at this exact URL never changes.
    response->addHeader("Cache-Control", "max-age=31536000, immutable");
  }
  else {
    // Unversioned assets, or versioned in a dev build: never a long cache (see Web.h).
    response->addHeader("Cache-Control", "no-cache, must-revalidate");
  }
}
void Web::handleNotFound(AsyncWebServerRequest *request) {
  if(request->method() == AsyncHttp::OPTIONS) {
    request->send(200, _encoding_text, "OK");
    return;
  }
  DBG_PRINT(F("404: "));
  DBG_PRINTLN(request->url());
  request->send(404, _encoding_text, "404: Not Found");
}
void Web::sendError(AsyncWebServerRequest *request, int httpCode, const char *desc, const char *errCode) {
  char buf[192];
  if(errCode) snprintf(buf, sizeof(buf), "{\"status\":\"ERROR\",\"code\":\"%s\",\"desc\":\"%s\"}", errCode, desc);
  else snprintf(buf, sizeof(buf), "{\"status\":\"ERROR\",\"desc\":\"%s\"}", desc);
  request->send(httpCode, _encoding_json, buf);
}
void Web::rejectMethod(AsyncWebServerRequest *request) { this->sendError(request, 405, "Invalid Http method"); }
// operator new aborts on failure (LinkTrim.cpp): under a burst of connections a ~2.2 KB
// serialization state is enough to reboot the device. Refuse before allocating.
#define WEB_MIN_HEAP_BYTES 8192
bool Web::refuseIfLowMemory(AsyncWebServerRequest *request) {
  if(ESP.getMaxAllocHeap() >= WEB_MIN_HEAP_BYTES) return false;
  AsyncWebServerResponse *busy = request->beginResponse(503, _encoding_json, "{\"status\":\"ERROR\",\"desc\":\"Device low on memory, please retry.\"}");
  busy->addHeader("Retry-After", "2");
  request->send(busy);
  return true;
}
void Web::handleDeserializationError(AsyncWebServerRequest *request, DeserializationError &err) {
    switch (err.code()) {
    case DeserializationError::InvalidInput:
      webServer.sendError(request, 400, "Invalid JSON payload");
      break;
    case DeserializationError::NoMemory:
      webServer.sendError(request, 500, "Out of memory parsing JSON");
      break;
    default:
      webServer.sendError(request, 400, "General JSON Deserialization failed");
      break;
    }
}
static String hostOf(String authority) {
  int scheme = authority.indexOf("://");
  if(scheme >= 0) authority = authority.substring(scheme + 3);
  int end = authority.indexOf('/');
  if(end >= 0) authority = authority.substring(0, end);
  end = authority.indexOf(':');
  if(end >= 0) authority = authority.substring(0, end);
  authority.toLowerCase();
  return authority;
}
// Without CORS a third-party page cannot read responses but can still SEND a simple request (form,
// image): that is refused here, even with security disabled.
bool Web::fromForeignSite(AsyncWebServerRequest *request) {
#ifdef ENABLE_DEV_CORS
  return false;
#else
  if(request->hasHeader("Sec-Fetch-Site")) return request->header("Sec-Fetch-Site").equalsIgnoreCase("cross-site");
  if(!request->hasHeader("Origin")) return false;
  return hostOf(request->header("Origin")) != hostOf(request->header("Host"));
#endif
}
bool Web::checkAuth(AsyncWebServerRequest *request, bool cfg) {
  if(this->fromForeignSite(request)) return false;
  if(settings.Security.type == security_types::None) return true;
  if(!cfg && (settings.Security.permissions & static_cast<uint8_t>(security_permissions::ConfigOnly)) == 0x01) return true;
  if(!request->hasHeader("apikey")) return false;
  char token[65];
  memset(token, 0x00, sizeof(token));
  // Empty token refused: createAPIToken() leaves it empty when the heap cannot hold the HMAC
  // context, and the UI sends an empty `apikey:` header while no session is open
  // (10-core-utils.js). Without this, low memory would open the API to any client.
  if(!this->createAPIToken(request->client()->remoteIP(), token)) return false;
  if(token[0] == '\0') return false;
  return secureEquals(token, request->header("apikey").c_str());
}
bool Web::isAuthenticated(AsyncWebServerRequest *request, bool cfg) {
  if(this->checkAuth(request, cfg)) return true;
  if(this->fromForeignSite(request)) {
    request->send(403, _encoding_text, "Forbidden");
    return false;
  }
  // A key present but invalid gets the same 401 as a missing one, otherwise the client waits for
  // its timeout instead of asking for authentication again.
  DBG_PRINTF("Not authenticated: %s\n", request->url().c_str());
  request->send(401, _encoding_text, "Unauthorized API Key");
  return false;
}

void Web::begin() {
  Serial.println("Creating Web MicroServices...");
  // CORS is only needed to develop data-dev/ from another origin (e.g. http://localhost:8000).
  // DefaultHeaders is GLOBAL to ESPAsyncWebServer: one call covers server AND apiServer.
#ifdef ENABLE_DEV_CORS
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Origin", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Methods", "*");
  DefaultHeaders::Instance().addHeader("Access-Control-Allow-Headers", "*");
#endif
  // No collectHeaders() needed: AsyncWebServerRequest exposes every header without opt-in.
  apiServer.on("/discovery", AsyncHttp::ANY, WebSystem::handleDiscovery);
  apiServer.on("/rooms", AsyncHttp::ANY, WebShadesRest::handleGetRooms);
  apiServer.on("/shades", AsyncHttp::ANY, WebShadesRest::handleGetShades);
  apiServer.on("/groups", AsyncHttp::ANY, WebShadesRest::handleGetGroups);
  apiServer.on("/schedules", AsyncHttp::ANY, WebShadesRest::handleGetSchedules);
  apiServer.on("/login", AsyncHttp::ANY, WebAuth::handleLogin, nullptr, asyncBodyHandler);
  apiServer.onNotFound([](AsyncWebServerRequest *request) { webServer.handleNotFound(request); });
  apiServer.on("/controller", AsyncHttp::ANY, WebSystem::handleController);
  apiServer.on("/shadeCommand", AsyncHttp::ANY, WebRadioCommands::handleShadeCommand, nullptr, asyncBodyHandler);
  apiServer.on("/groupCommand", AsyncHttp::ANY, WebRadioCommands::handleGroupCommand, nullptr, asyncBodyHandler);
  apiServer.on("/homeCommand", AsyncHttp::ANY, WebRadioCommands::handleHomeCommand, nullptr, asyncBodyHandler);
  apiServer.on("/tiltCommand", AsyncHttp::ANY, WebRadioCommands::handleTiltCommand, nullptr, asyncBodyHandler);
  apiServer.on("/repeatCommand", AsyncHttp::ANY, WebRadioCommands::handleRepeatCommand, nullptr, asyncBodyHandler);
  apiServer.on("/room", AsyncHttp::GET, WebShadesRest::handleRoom);
  apiServer.on("/shade", AsyncHttp::GET, WebShadesRest::handleShade);
  apiServer.on("/group", AsyncHttp::GET, WebShadesRest::handleGroup);
  apiServer.on("/schedule", AsyncHttp::GET, WebShadesRest::handleSchedule);
  apiServer.on("/scenes", AsyncHttp::ANY, WebScenes::handleGetScenes);
  apiServer.on("/scene", AsyncHttp::GET, WebScenes::handleScene);
  apiServer.on("/applyScene", AsyncHttp::ANY, WebScenes::handleApplyScene, nullptr, asyncBodyHandler);
  // /saveSchedule on the API port too: REST clients such as the Home Assistant integration only
  // talk to port 8081.
  apiServer.on("/saveSchedule", AsyncHttp::ANY, WebShadesRest::handleSaveSchedule, nullptr, asyncBodyHandler);
  apiServer.on("/setPositions", AsyncHttp::ANY, WebRadioCommands::handleSetPositions, nullptr, asyncBodyHandler);
  apiServer.on("/setSensor", AsyncHttp::ANY, WebRadioCommands::handleSetSensor, nullptr, asyncBodyHandler);
  apiServer.on("/backup", AsyncHttp::ANY, [](AsyncWebServerRequest *request) { WebSystem::handleBackup(request); });
  apiServer.on("/reboot", AsyncHttp::ANY, WebSystem::handleReboot);

  WebI18n::registerRoutes(server);
  WebRemotes::registerRoutes(server);

  WebStatic::registerRoutes(server);
  WebAuth::registerRoutes(server);
  WebSystem::registerRoutes(server);
  server.onNotFound([](AsyncWebServerRequest *request) { webServer.handleNotFound(request); });
  WebShadesRest::registerRoutes(server);
  WebScenes::registerRoutes(server);
  WebRadioCommands::registerRoutes(server);
  WebNetwork::registerRoutes(server);
}
void Web::openListeners() {
  server.begin();
  apiServer.begin();
}
