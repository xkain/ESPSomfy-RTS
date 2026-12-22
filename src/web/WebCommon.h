// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef webcommon_h
#define webcommon_h
#include <ESPAsyncWebServer.h>

// Constants shared by the Web* route modules. Defined once in Web.cpp; modules declare them
// extern here instead of duplicating the literals.

// HTTP methods for AsyncWebServerRequest::method(): the bitmasks WebRequest.cpp sets. Kept explicit
// so they do not depend on include order: if <WebServer.h> precedes ESPAsyncWebServer.h, HTTP_GET /
// HTTP_POST become its sequential integers and direct comparisons fail.
namespace AsyncHttp {
  constexpr WebRequestMethodComposite GET      = 0b00000001;
  constexpr WebRequestMethodComposite POST     = 0b00000010;
  constexpr WebRequestMethodComposite DELETE_  = 0b00000100;
  constexpr WebRequestMethodComposite PUT      = 0b00001000;
  constexpr WebRequestMethodComposite PATCH    = 0b00010000;
  constexpr WebRequestMethodComposite HEAD     = 0b00100000;
  constexpr WebRequestMethodComposite OPTIONS  = 0b01000000;
  constexpr WebRequestMethodComposite ANY      = 0b01111111;
}
extern const char _response_404[];
extern const char _encoding_text[];
extern const char _encoding_html[];
extern const char _encoding_json[];

// Shared JSON serialization buffer, reused request after request. Defined in Web.cpp.
//
// INVARIANT: only written from ESPAsyncWebServer handlers, which all run on the single async_tcp
// task and are therefore serialized. Never write it from loopTask: async_tcp is pinned to core 0
// and loopTask to core 1, they truly run in parallel. handleLogin() and handleSaveSecurity() put a
// valid API key in this buffer, so interleaving would also leak it.
//
// Writers: WebAuth.cpp and WebShadesRest.cpp (error paths), all on async_tcp.
#define WEB_MAX_RESPONSE 4096
extern char g_content[WEB_MAX_RESPONSE];

// Factory language of this environment, compiled into the application (build_data_image.py):
// fallback of WebI18n::handleLang(), never removable nor replaceable by a pack. Must stay aligned
// with _embedded_lang_for_env().
#if defined(HARDWARE_BOX_ETH) || defined(HARDWARE_BOX_WIFI)
#define DEFAULT_EMBEDDED_LANG "fr"
#else
#define DEFAULT_EMBEDDED_LANG "en"
#endif

// --- Raw request body for Async routes with a JSON payload ---
// request->arg("body") is only filled for application/x-www-form-urlencoded or "key=value"
// text/plain bodies (ESPAsyncWebServer WebRequest.cpp). Any other Content-Type, application/json
// included (what the front end sends), only reaches the handler's onBody callback, which is NULL
// unless passed to server.on(). So every Async route reading a JSON body must register
// asyncBodyHandler as onBody: server.on(uri, method, onRequest, nullptr, asyncBodyHandler).
// It accumulates bytes in request->_tempObject (malloc'd + NUL terminator, released by free() in
// ~AsyncWebServerRequest()): never store a non-trivially destructible type (String, std::string)
// there, its destructor would never run. No effect on bodiless requests (total is 0).
// The body is capped at ASYNC_MAX_BODY_BYTES: otherwise the client's Content-Length dictates the
// size of a CONTIGUOUS heap allocation.
#define ASYNC_MAX_BODY_BYTES 8192
void asyncBodyHandler(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);

// --- Owned filesystem lock for chunked uploads ---
// Chunked LittleFS writers set fsLocked and arm request->onDisconnect() as a safety net, since a
// dropped transfer would otherwise hold the lock until reboot. But onDisconnect fires when the
// CONNECTION closes, not the request: on a keep-alive connection that can be minutes after the
// upload, when another operation may own the lock. Releasing it then lets two LittleFS writes
// overlap, which trips the "lfs_mlist_isopen" assert. So release only acts if the lock is still
// held by the upload that took it; both sides are idempotent and safe in any order. Only one
// upload can hold it at a time (handlers refuse to start while fsLocked is set).
// The destination file is opened ONCE and owned here, not reopened per TCP packet (~1.4 KB), which
// would lengthen the time fsLocked is held (scheduling and Somfy registry frozen).
// The handle lives HERE and not in request->_tempObject: that buffer is released with a raw free()
// in ~AsyncWebServerRequest(), so an fs::File (holding a std::shared_ptr<FileImpl>) would never be
// destroyed and the LittleFS handle would stay open. Closing belongs to fsUploadLockRelease(),
// under the same ownership condition as the lock release.
bool fsUploadLockAcquire(const char *path);
bool fsUploadWrite(const uint8_t *data, size_t len);
void fsUploadLockRelease();
// Short lock for a one-off LittleFS write (remove, rename, backup) from async_tcp: false if another
// writer holds it; give it back with fsLockGive() as soon as the operation is done.
bool fsLockTake();
void fsLockGive();
// Removes an upload's temporary file under the lock; lock busy = the file belongs to its holder.
void fsRemoveTemp(const char *path);
bool asyncHasBody(AsyncWebServerRequest *request);
String asyncGetBody(AsyncWebServerRequest *request);
// Body captured by asyncBodyHandler, for deserializeJson(doc, ptr, len): in-place zero-copy parse,
// sharing the NDJSON deserializer instantiation instead of two more for String.
// The buffer is MODIFIED by the parse: log the body before parsing.
char *asyncBodyPtr(AsyncWebServerRequest *request);
size_t asyncBodyLen(AsyncWebServerRequest *request);

#endif
