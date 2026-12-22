// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <LittleFS.h>
#include <esp_task_wdt.h>
#include "Utils.h"
#include "ConfigSettings.h"
#include "WResp.h"
#include "Web.h"
#include "FwInfo.h"
#include "WebCommon.h"
#include "WebI18n.h"
#include "WebStatic.h"

extern ConfigSettings settings;
extern Web webServer;

#define MAX_LANG_CATALOG_ENTRIES 24
// Factory language included although it lives in the application: at most two packs on the
// spiffs partition (256 KB), where a replacement holds the old and new versions side by side.
#define MAX_INSTALLED_LANGS 3

namespace WebI18n {
  // Strict check for every endpoint taking a language code (handleSetLang, handleDeleteLang,
  // handleUploadLang): the code builds a LittleFS path, so only alphanumerics and '-' within the
  // field size are accepted (no path injection such as "../../secret").
  static bool isValidLangCode(const String &code) {
    if(code.length() == 0 || code.length() >= sizeof(settings.language)) return false;
    for(size_t i = 0; i < code.length(); i++) {
      char c = code.charAt(i);
      if(!isalnum((unsigned char)c) && c != '-') return false;
    }
    return true;
  }

  static bool isFactoryLang(const String &code) { return code == DEFAULT_EMBEDDED_LANG; }

  // Pack file name ("de.json.gz") to its code, empty string if it is not a pack. A file named
  // after the factory language is ignored: the application copy is always served.
  static String packCode(File &entry) {
    if(entry.isDirectory()) return String();
    String name = entry.name();
    int slash = name.lastIndexOf('/');
    if(slash >= 0) name = name.substring(slash + 1);
    if(!name.endsWith(".json.gz")) return String();
    String code = name.substring(0, name.length() - strlen(".json.gz"));
    return isFactoryLang(code) ? String() : code;
  }

  static void sendFactoryLang(AsyncWebServerRequest *request) {
    size_t len;
    const uint8_t *data = WebStatic::defaultLangGz(len);
    webServer.handleEmbeddedAsset(request, data, len, _encoding_json, false, false);
  }

  // An installed language can always be replaced. One pass over the directory, no
  // LittleFS.exists(): it logs an error for every missing file.
  static bool langSlotAvailable(const String &code) {
    if(isFactoryLang(code)) return true;
    uint8_t count = 1;
    bool present = false;
    File dir = LittleFS.open("/locale");
    if(dir && dir.isDirectory()) {
      File entry = dir.openNextFile();
      while(entry) {
        String c = packCode(entry);
        if(c.length()) {
          count++;
          if(c == code) present = true;
        }
        entry.close();
        entry = dir.openNextFile();
      }
      dir.close();
    }
    return present || count < MAX_INSTALLED_LANGS;
  }

  static void sendLangLimit(AsyncWebServerRequest *request) {
    char buf[64];
    snprintf(buf, sizeof(buf), "{\"error\":\"lang limit reached\",\"max\":%d}", MAX_INSTALLED_LANGS);
    request->send(409, _encoding_json, buf);
  }

  static void handleLang(AsyncWebServerRequest *request) {
    if (request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    // Missing pack (never downloaded, or erased by a reset): fall back to the factory language
    // instead of an error. handleStreamFile() takes the path without .gz and adds the suffix.
    if(strcmp(settings.language, DEFAULT_EMBEDDED_LANG) != 0) {
      char filename[32];
      snprintf(filename, sizeof(filename), "/locale/%s.json", settings.language);
      if(LittleFS.exists(String(filename) + ".gz")) {
        webServer.handleStreamFile(request, filename, _encoding_json, false, true);
        return;
      }
    }
    sendFactoryLang(request);
  }

  static void handleLangDefault(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(strcmp(settings.language, DEFAULT_EMBEDDED_LANG) == 0) { request->send(204); return; }
    sendFactoryLang(request);
  }

  static void handleSetLang(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    // cfg=false, for the same reasons as handleSetOnboardingDone() below: the language is chosen
    // from the language manager, reachable in "config only" mode before any login; requiring an
    // API key there would answer 401 on a legitimate screen. Full security still requires
    // authentication. Each call writes NVS (settings.save()), hence the check.
    if(!webServer.isAuthenticated(request, false)) return;
    if(!request->hasArg("lang")) {
      request->send(400, _encoding_json, "{\"error\":\"missing lang\"}");
      return;
    }
    String lang = request->arg("lang");
    if(!isValidLangCode(lang)) {
      request->send(400, _encoding_json, "{\"error\":\"invalid lang\"}");
      return;
    }
    strlcpy(settings.language, lang.c_str(), sizeof(settings.language));
    if(settings.pendingLang[0] != '\0') settings.pendingLang[0] = '\0';
    settings.save();
    request->send(200, _encoding_json, "{\"status\":\"ok\"}");
  }

  static void handleSetPendingLang(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    // Same reasoning as handleSetLang() above: the pending language is set in AP mode, before any
    // login, hence cfg=false; it also writes NVS on every call.
    if(!webServer.isAuthenticated(request, false)) return;
    if(request->hasArg("clear")) {
      settings.pendingLang[0] = '\0';
      settings.save();
      request->send(200, _encoding_json, "{\"status\":\"ok\"}");
      return;
    }
    if(!request->hasArg("code")) {
      request->send(400, _encoding_json, "{\"error\":\"missing code\"}");
      return;
    }
    String code = request->arg("code");
    if(!isValidLangCode(code)) {
      request->send(400, _encoding_json, "{\"error\":\"invalid code\"}");
      return;
    }
    if(!langSlotAvailable(code)) { sendLangLimit(request); return; }
    strlcpy(settings.pendingLang, code.c_str(), sizeof(settings.pendingLang));
    settings.save();
    request->send(200, _encoding_json, "{\"status\":\"ok\"}");
  }

  static void handleSetOnboardingDone(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    // cfg=false: this flag is only UI state (show the first-run wizard or not). In "config only"
    // mode the wizard shows BEFORE any login (showAuthenticatedShellOrWizard() and Security.init()),
    // so requiring an API key would answer 401 to "Skip" and bring the wizard back on next boot.
    // Full security is still required (Web::isAuthenticated). Each call writes NVS.
    if(!webServer.isAuthenticated(request, false)) return;
    if(!request->hasArg("done")) {
      request->send(400, _encoding_json, "{\"error\":\"missing done\"}");
      return;
    }
    settings.onboardingDone = request->arg("done").toInt() != 0;
    settings.save();
    request->send(200, _encoding_json, "{\"status\":\"ok\"}");
  }

  static void handleDeleteLang(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    if(!request->hasArg("code")) {
      request->send(400, _encoding_json, "{\"error\":\"missing code\"}");
      return;
    }
    String code = request->arg("code");
    if(!isValidLangCode(code)) {
      request->send(400, _encoding_json, "{\"error\":\"invalid code\"}");
      return;
    }
    if(isFactoryLang(code)) {
      request->send(400, _encoding_json, "{\"error\":\"cannot delete default fallback language\"}");
      return;
    }
    if(code == settings.language) {
      request->send(400, _encoding_json, "{\"error\":\"cannot delete active language\"}");
      return;
    }
    char path[32];
    snprintf(path, sizeof(path), "/locale/%s.json.gz", code.c_str());
    if(!LittleFS.exists(path)) {
      request->send(404, _encoding_json, "{\"error\":\"not installed\"}");
      return;
    }
    if(!fsLockTake()) {
      webServer.sendError(request, 503, "Filesystem update in progress");
      return;
    }
    LittleFS.remove(path);
    fsLockGive();
    request->send(200, _encoding_json, "{\"status\":\"ok\"}");
  }

  static void handleGetInstalledLangs(AsyncWebServerRequest *request) {
    if (request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginArray();
    resp.addElem(DEFAULT_EMBEDDED_LANG);
    File dir = LittleFS.open("/locale");
    if (dir && dir.isDirectory()) {
        File entry = dir.openNextFile();
        while (entry) {
            String code = packCode(entry);
            if (code.length()) resp.addElem(code.c_str());
            entry.close();
            entry = dir.openNextFile();
        }
        dir.close();
    }
    resp.endArray();
    resp.endResponse();
  }

  static void handleGetAvailableLangs(AsyncWebServerRequest *request) {
    if (request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;

    struct LangCatalogEntry { char code[8]; bool installed; bool downloadable; };
    LangCatalogEntry entries[MAX_LANG_CATALOG_ENTRIES];
    strlcpy(entries[0].code, DEFAULT_EMBEDDED_LANG, sizeof(entries[0].code));
    entries[0].installed = true;
    entries[0].downloadable = false;
    uint8_t count = 1;

    File dir = LittleFS.open("/locale");
    if (dir && dir.isDirectory()) {
        File entry = dir.openNextFile();
        while (entry) {
            String code = packCode(entry);
            if (code.length() && count < MAX_LANG_CATALOG_ENTRIES) {
                strlcpy(entries[count].code, code.c_str(), sizeof(entries[count].code));
                entries[count].installed = true;
                entries[count].downloadable = false;
                count++;
            }
            entry.close();
            entry = dir.openNextFile();
        }
        dir.close();
    }

    {
        size_t mlen;
        const uint8_t *mdata = WebStatic::langManifest(mlen);
        DynamicJsonDocument doc(2048);
        DeserializationError err = deserializeJson(doc, (const char *)mdata, mlen);
        if (!err && doc.containsKey("langs")) {
            JsonObject langs = doc["langs"].as<JsonObject>();
            for (JsonPair kv : langs) {
                const char *code = kv.key().c_str();
                bool found = false;
                for (uint8_t j = 0; j < count; j++) {
                    if (strcmp(entries[j].code, code) == 0) { entries[j].downloadable = true; found = true; break; }
                }
                if (!found && count < MAX_LANG_CATALOG_ENTRIES) {
                    strlcpy(entries[count].code, code, sizeof(entries[count].code));
                    entries[count].installed = false;
                    entries[count].downloadable = true;
                    count++;
                }
            }
        }
    }

    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginArray();
    for (uint8_t i = 0; i < count; i++) {
        resp.beginObject();
        resp.addElem("code", entries[i].code);
        resp.addElem("installed", entries[i].installed);
        resp.addElem("downloadable", entries[i].downloadable);
        resp.endObject();
    }
    resp.endArray();
    resp.endResponse();
  }

  // /uploadLang: same per-request upload pattern as WebSystem::handleRestore (see UploadState
  // there): state in request->_tempObject, freed by the AsyncWebServerRequest destructor.
  // `rejected`: set by handleUploadLangBody() when the upload is refused at start (nothing
  // written); handleUploadLang() then answers "Upload failed", and `fsRemoveTemp(tempPath)`
  // stays a safe no-op on a file never created.
  // `writeFailed`: the result of EVERY LittleFS write must be kept, or a short or refused write
  // truncates the file unnoticed while `success` still ends true; the truncated .json.gz would
  // then be served by /lang with `Content-Encoding: gzip` and the browser fails to decode it.
  struct UploadState { bool success = false; bool rejected = false; bool writeFailed = false; bool full = false; bool factory = false; uint32_t written = 0; };

  static void handleUploadLang(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }

    // No LittleFS.remove() on this path, unlike the failures below: the temporary file is shared
    // between requests, and an UNauthenticated caller must not destroy another client's upload.
    if(!webServer.isAuthenticated(request, true)) return;

    const char *tempPath = "/locale/upload.json.gz.tmp";
    UploadState *state = (UploadState *)request->_tempObject;
    if(state && state->full) { sendLangLimit(request); return; }
    if(state && state->factory) {
      request->send(400, _encoding_json, "{\"error\":\"factory language is built in\"}");
      return;
    }
    if(!state || !state->success) {
      // Rejected = never written: the temporary file then belongs to another upload in progress.
      if(state && !state->rejected) fsRemoveTemp(tempPath);
      webServer.sendError(request, 500, "Upload failed");
      return;
    }
    if(!request->hasArg("code")) {
      fsRemoveTemp(tempPath);
      request->send(400, _encoding_json, "{\"error\":\"missing code\"}");
      return;
    }
    String code = request->arg("code");
    if(!isValidLangCode(code)) {
      fsRemoveTemp(tempPath);
      request->send(400, _encoding_json, "{\"error\":\"invalid code\"}");
      return;
    }
    if(!fsLockTake()) {
      webServer.sendError(request, 503, "Filesystem update in progress");
      return;
    }

    // The two magic bytes alone are not enough: a truncated file with an intact header would be
    // renamed to /locale/<code>.json.gz and served by /lang with `Content-Encoding: gzip`, failing
    // on EVERY load. Also check the compression method (0x08 = deflate, the only one gzip defines)
    // and a plausible size: 18 bytes is the minimum valid gzip stream (10 header + 8 CRC32/ISIZE).
    // This does NOT prove stream integrity (a cut at 90 % still passes): the real guard is
    // `state->writeFailed` and the missing `final` chunk when the connection drops.
    File check = LittleFS.open(tempPath, "r");
    bool validGzip = false;
    if(check && check.size() >= 18) {
      validGzip = check.read() == 0x1F && check.read() == 0x8B && check.read() == 0x08;
    }
    if(check) check.close();
    if(!validGzip) {
      Serial.println("uploadLang: content rejected -- not a valid gzip stream (header or size)");
      LittleFS.remove(tempPath);
      fsLockGive();
      request->send(400, _encoding_json, "{\"error\":\"invalid gzip content\"}");
      return;
    }

    char finalPath[32];
    snprintf(finalPath, sizeof(finalPath), "/locale/%s.json.gz", code.c_str());
    if(LittleFS.exists(finalPath)) LittleFS.remove(finalPath);
    bool renamed = LittleFS.rename(tempPath, finalPath);
    fsLockGive();
    if(!renamed) {
      Serial.printf("uploadLang: rename to %s refused by LittleFS\n", finalPath);
      request->send(500, _encoding_json, "{\"error\":\"rename failed\"}");
      return;
    }
    Serial.printf("uploadLang: %s installed\n", finalPath);
    request->send(200, _encoding_json, "{\"status\":\"ok\"}");
  }

  static void handleUploadLangBody(AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) {
    wdtReset();
    if (index == 0) {
      UploadState *state = (UploadState *)malloc(sizeof(UploadState));
      // Null check required: this allocation happens while the heap is under pressure (upload in
      // progress); a failure would otherwise dereference null instead of the clean "Upload failed".
      if(!state) return;
      state->success = false;
      state->writeFailed = false;
      state->full = false;
      state->factory = false;
      state->written = 0;
      // Refused BEFORE any write. This callback runs while the request is parsed, BEFORE
      // handleUploadLang() and its isAuthenticated(): without this test an unauthenticated POST
      // would set fsLocked (freezing schedules and the Somfy registry during the transfer) and
      // write the whole body to LittleFS. checkAuth() rather than isAuthenticated() because no
      // response can be sent here (middle of the reception).
      state->rejected = fsLocked || !webServer.checkAuth(request, true);
      // Limit and factory language checked before opening the temporary file: refused, the upload
      // writes nothing. A pack named after the factory language would never be served.
      if(!state->rejected && isFactoryLang(request->arg("code")))
        state->rejected = state->factory = true;
      else if(!state->rejected && isValidLangCode(request->arg("code")) && !langSlotAvailable(request->arg("code")))
        state->rejected = state->full = true;
      request->_tempObject = state;
      if(state->rejected)
        Serial.printf("uploadLang: refused (%s)\n", state->full ? "language limit reached" : state->factory ? "factory language" : fsLocked ? "filesystem busy" : "not authenticated");
      else
        Serial.println("uploadLang: receiving");
      // Filesystem already locked, or refused above: write nothing, handleUploadLang() answers
      // "Upload failed" since state->success stays false.
      if(state->rejected) return;
      // FS critical section: without the lock, a concurrent write from the main task (schedules,
      // Somfy registry) during the chunked write below can hit LittleFS, and the internal assert
      // "lfs_mlist_isopen" is fatal (immediate reboot). Released on the final chunk;
      // onDisconnect() is the safety net when the connection drops mid-transfer, otherwise the
      // lock would stay held until reboot.
      // fsUploadLockAcquire()/fsUploadLockRelease() rather than writing fsLocked directly (see
      // WebCommon.h): the disconnect callback fires when the CONNECTION closes, possibly long after
      // this upload, and must never release a lock taken since by another operation.
      // Acquisition CHECKED: the main task may have set the lock since the fsLocked test above
      // (OTA); writing anyway would make two LittleFS writers. It also opens the file once for the
      // whole upload.
      // The factory filesystem is empty: /locale only exists after the first pack.
      LittleFS.mkdir("/locale");
      if(!fsUploadLockAcquire("/locale/upload.json.gz.tmp")) {
        Serial.println("uploadLang: cannot open the temporary file (filesystem busy or full)");
        state->rejected = true;
        return;
      }
      request->onDisconnect([]() { fsUploadLockRelease(); });
    }
    UploadState *state = (UploadState *)request->_tempObject;
    if(!state || state->rejected) return;
    if(!fsUploadWrite(data, len)) {
      // One line, on the FIRST failure only: the rest of the transfer would log one per chunk and
      // bury the initial cause.
      if(!state->writeFailed)
        Serial.printf("uploadLang: write FAILED after %u bytes (heap or filesystem)\n", (unsigned)state->written);
      state->writeFailed = true;
    }
    else state->written += len;
    if (final) {
      state->success = !state->writeFailed;
      fsUploadLockRelease();
      Serial.printf("uploadLang: received, %u bytes, %s\n",
        (unsigned)state->written, state->success ? "ok" : "FAILED");
    }
  }

  void activateFlashLang() {
    if(settings.onboardingDone || settings.pendingLang[0] || !isFactoryLang(settings.language)) return;
    File dir = LittleFS.open("/locale");
    if(!dir || !dir.isDirectory()) return;
    String found;
    for(File entry = dir.openNextFile(); entry; entry = dir.openNextFile()) {
      String code = packCode(entry);
      entry.close();
      if(!code.length()) continue;
      if(found.length() || !isValidLangCode(code)) { dir.close(); return; }
      found = code;
    }
    dir.close();
    if(!found.length()) return;
    strlcpy(settings.language, found.c_str(), sizeof(settings.language));
    settings.save();
    Serial.printf("Language %s from the installer image activated\n", found.c_str());
  }

  void registerRoutes(AsyncWebServer &server) {
    server.on("/lang", AsyncHttp::GET, handleLang);
    server.on("/langDefault", AsyncHttp::GET, handleLangDefault);
    server.on("/setLang", AsyncHttp::GET, handleSetLang);
    server.on("/setPendingLang", AsyncHttp::POST, handleSetPendingLang);
    server.on("/setOnboardingDone", AsyncHttp::POST, handleSetOnboardingDone);
    server.on("/getInstalledLangs", AsyncHttp::GET, handleGetInstalledLangs);
    server.on("/getAvailableLangs", AsyncHttp::GET, handleGetAvailableLangs);
    server.on("/deleteLang", AsyncHttp::POST, handleDeleteLang);
    // Upload callback wrapped in a lambda: its signature does not match the std::function expected
    // by on() without this explicit conversion (same in WebSystem.cpp).
    server.on("/uploadLang", AsyncHttp::POST, handleUploadLang,
      [](AsyncWebServerRequest *request, const String &filename, size_t index, uint8_t *data, size_t len, bool final) { handleUploadLangBody(request, filename, index, data, len, final); });
  }
}
