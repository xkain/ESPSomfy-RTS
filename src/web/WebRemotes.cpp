// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <LittleFS.h>
#include "Utils.h"
#include "FwInfo.h"
#include "Web.h"
#include "WebCommon.h"
#include "WebRemotes.h"

extern Web webServer;

#define REMOTE_PACK_TMP "/remotes/upload.tmp"
#define MAX_REMOTE_PACK_SIZE (24 * 1024)

namespace WebRemotes {
  struct UploadState { bool success = false; bool rejected = false; bool writeFailed = false; bool tooBig = false; uint32_t written = 0; };

  static void handleRemotes(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!LittleFS.exists(REMOTE_PACK_FILE)) {
      request->send(404, _encoding_json, "{\"error\":\"no remote pack\"}");
      return;
    }
    webServer.handleStreamFile(request, "/remotes/pack.json", _encoding_json, false, true);
  }

  static void handleUploadRemotes(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    UploadState *state = (UploadState *)request->_tempObject;
    if(state && state->tooBig) {
      if(!state->rejected) fsRemoveTemp(REMOTE_PACK_TMP);
      char buf[64];
      snprintf(buf, sizeof(buf), "{\"error\":\"remote pack too large\",\"max\":%d}", MAX_REMOTE_PACK_SIZE);
      request->send(413, _encoding_json, buf);
      return;
    }
    if(!state || !state->success) {
      if(state && !state->rejected) fsRemoveTemp(REMOTE_PACK_TMP);
      webServer.sendError(request, 500, "Upload failed");
      return;
    }
    if(!fsLockTake()) {
      webServer.sendError(request, 503, "Filesystem update in progress");
      return;
    }
    File check = LittleFS.open(REMOTE_PACK_TMP, "r");
    bool validGzip = false;
    if(check && check.size() >= 18) {
      validGzip = check.read() == 0x1F && check.read() == 0x8B && check.read() == 0x08;
    }
    if(check) check.close();
    if(!validGzip) {
      Serial.println("uploadRemotes: content rejected -- not a valid gzip stream (header or size)");
      LittleFS.remove(REMOTE_PACK_TMP);
      fsLockGive();
      request->send(400, _encoding_json, "{\"error\":\"invalid gzip content\"}");
      return;
    }
    if(LittleFS.exists(REMOTE_PACK_FILE)) LittleFS.remove(REMOTE_PACK_FILE);
    bool renamed = LittleFS.rename(REMOTE_PACK_TMP, REMOTE_PACK_FILE);
    fsLockGive();
    if(!renamed) {
      Serial.println("uploadRemotes: rename refused by LittleFS");
      request->send(500, _encoding_json, "{\"error\":\"rename failed\"}");
      return;
    }
    Serial.printf("uploadRemotes: pack installed (%u bytes)\n", (unsigned)state->written);
    request->send(200, _encoding_json, "{\"status\":\"ok\"}");
  }

  static void handleUploadRemotesBody(AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
    wdtReset();
    if(index == 0) {
      UploadState *state = (UploadState *)malloc(sizeof(UploadState));
      if(!state) return;
      state->success = false;
      state->writeFailed = false;
      state->written = 0;
      state->tooBig = request->contentLength() > MAX_REMOTE_PACK_SIZE + 2048;
      state->rejected = state->tooBig || fsLocked || !webServer.checkAuth(request, true);
      request->_tempObject = state;
      if(state->rejected) {
        Serial.printf("uploadRemotes: refused (%s)\n", state->tooBig ? "too large" : fsLocked ? "filesystem busy" : "not authenticated");
        return;
      }
      LittleFS.mkdir("/remotes");
      if(!fsUploadLockAcquire(REMOTE_PACK_TMP)) {
        Serial.println("uploadRemotes: cannot open the temporary file (filesystem busy or full)");
        state->rejected = true;
        return;
      }
      request->onDisconnect([]() { fsUploadLockRelease(); });
    }
    UploadState *state = (UploadState *)request->_tempObject;
    if(!state || state->rejected) return;
    if(state->written + len > MAX_REMOTE_PACK_SIZE) state->tooBig = true;
    if(state->tooBig || !fsUploadWrite(data, len)) state->writeFailed = true;
    else state->written += len;
    if(final) {
      state->success = !state->writeFailed;
      fsUploadLockRelease();
    }
  }

  void registerRoutes(AsyncWebServer &server) {
    server.on("/remotes", AsyncHttp::GET, handleRemotes);
    server.on("/uploadRemotes", AsyncHttp::POST, handleUploadRemotes,
      [](AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) { handleUploadRemotesBody(request, filename, index, data, len, final); });
  }
}
