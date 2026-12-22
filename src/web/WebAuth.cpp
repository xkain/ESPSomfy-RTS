// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <WiFi.h>
#include <ETH.h>          // ETH.macAddress()
#include <LittleFS.h>
#include <esp_ota_ops.h>
#include "ConfigSettings.h"
#include "somfy/Somfy.h"
#include "WResp.h"
#include "Web.h"
#include "NetManager.h"
#include "Sockets.h"      // sockEmit.connectedClients() for "wsClients"
#include "Recovery.h"    // LED_PROFILE_FIXED
#include "SysDiag.h"
#include "WebCommon.h"
#include "WebAuth.h"
#include "Utils.h"       // secureEquals()

extern ConfigSettings settings;
extern Web webServer;
extern NetManager net;
extern SocketEmitter sockEmit;

// --- /login brute-force protection, PER IP ---
//
// Tracked per address so an attacker can only lock out itself: a single global counter would let
// any host on the network lock /login for everyone at zero cost.
//
// EXPONENTIAL backoff rather than a fixed lock: the PIN is only 4 digits (char[5], ConfigSettings.h),
// 10,000 combinations, so the delay is the only defence. Doubling past the free quota goes from 15 s
// to 15 min in seven errors, while staying painless for one or two typos.
//
// DECAY: after LOGIN_DECAY_MS with no attempt and no active lock, the fail counter is reset.
//
// EVICTION, and its accepted trade-off: the table is bounded (LOGIN_TRACK_SLOTS); when full, reuse a
// free slot, then the oldest NOT locked one, and only as a last resort the one whose lock expires
// first. That last case lets an attacker who varies its address shorten its own backoff, but the
// alternative (refusing new IPs when full) would lock the owner out. Never locking the owner out wins.
//
// CONCURRENCY: no lock. All ESPAsyncWebServer handlers (`server`, `apiServer` and its /login mirror)
// run on the single async_tcp task, so they are serialized.
#define LOGIN_FREE_ATTEMPTS 3
#define LOGIN_LOCKOUT_BASE_SECONDS 15
#define LOGIN_LOCKOUT_MAX_SECONDS 900
#define LOGIN_TRACK_SLOTS 8
#define LOGIN_DECAY_MS 900000UL

struct login_tracker_t {
  bool used = false;
  uint32_t ip = 0;
  uint16_t fails = 0;
  uint32_t lockUntil = 0;   // millis() scale
  uint32_t lastSeen = 0;
};
static login_tracker_t g_loginTrackers[LOGIN_TRACK_SLOTS];

// Signed difference: millis() wraps every ~49 days, and a naive `millis() < lockUntil` would then
// lock for the whole cycle.
static bool loginIsLocked(const login_tracker_t &t) {
  return t.lockUntil != 0 && (int32_t)(t.lockUntil - millis()) > 0;
}

static login_tracker_t *loginTrackerFor(const IPAddress &addr) {
  uint32_t ip = (uint32_t)addr;
  uint32_t now = millis();
  for(uint8_t i = 0; i < LOGIN_TRACK_SLOTS; i++) {
    if(g_loginTrackers[i].used && g_loginTrackers[i].ip == ip) {
      login_tracker_t &t = g_loginTrackers[i];
      // Decay never clears an active lock, otherwise waiting would cancel it.
      if(!loginIsLocked(t) && (uint32_t)(now - t.lastSeen) >= LOGIN_DECAY_MS) {
        t.fails = 0;
        t.lockUntil = 0;
      }
      t.lastSeen = now;
      return &t;
    }
  }
  // 1) a free slot.
  login_tracker_t *pick = nullptr;
  for(uint8_t i = 0; i < LOGIN_TRACK_SLOTS; i++) {
    if(!g_loginTrackers[i].used) { pick = &g_loginTrackers[i]; break; }
  }
  // 2) else the oldest NOT locked: never sacrifice an active lock while an idle entry remains.
  if(!pick) {
    for(uint8_t i = 0; i < LOGIN_TRACK_SLOTS; i++) {
      if(loginIsLocked(g_loginTrackers[i])) continue;
      if(!pick || (uint32_t)(now - g_loginTrackers[i].lastSeen) > (uint32_t)(now - pick->lastSeen))
        pick = &g_loginTrackers[i];
    }
  }
  // 3) all locked: the one whose lock expires first (see the eviction trade-off above).
  if(!pick) {
    pick = &g_loginTrackers[0];
    for(uint8_t i = 1; i < LOGIN_TRACK_SLOTS; i++) {
      if((int32_t)(g_loginTrackers[i].lockUntil - pick->lockUntil) < 0) pick = &g_loginTrackers[i];
    }
  }
  pick->used = true;
  pick->ip = ip;
  pick->fails = 0;
  pick->lockUntil = 0;
  pick->lastSeen = now;
  return pick;
}

// Lock duration after `fails` failures: doubled on each failure past the free quota, capped.
static uint32_t loginLockoutSeconds(uint16_t fails) {
  uint16_t over = (fails > LOGIN_FREE_ATTEMPTS) ? (uint16_t)(fails - LOGIN_FREE_ATTEMPTS - 1) : 0;
  // Bound the shift BEFORE applying it: past 16 it would overflow before the cap below applies.
  if(over > 16) over = 16;
  uint32_t secs = (uint32_t)LOGIN_LOCKOUT_BASE_SECONDS << over;
  return (secs > LOGIN_LOCKOUT_MAX_SECONDS) ? LOGIN_LOCKOUT_MAX_SECONDS : secs;
}

// False if the credential exceeds the field: truncating would accept "12345" for "1234", or a
// 40-character password matching on its first 32.
static bool copyCredential(char *dst, size_t size, const char *src) {
  if(!src) return true;
  if(strlen(src) >= size) return false;
  strlcpy(dst, src, size);
  return true;
}

namespace WebAuth {
  void handleLogin(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    // Credentials in a URL end up in browser history and logs: body only.
    if(request->method() == AsyncHttp::GET) { webServer.sendError(request, 405, "Log in with POST or PUT."); return; }
    StaticJsonDocument<256> doc;
    JsonObject obj = doc.to<JsonObject>();
    char token[65];
    memset(&token, 0x00, sizeof(token));
    // createAPIToken() fails when the heap cannot allocate the HMAC context. Without this check the
    // login would "succeed" with an EMPTY key that every later request gets refused with.
    if(!webServer.createAPIToken(request->client()->remoteIP(), token)) {
      request->send(503, _encoding_json, "{\"success\":false,\"msg\":\"Device low on memory, please retry.\"}");
      return;
    }
    obj["type"] = static_cast<uint8_t>(settings.Security.type);
    if(settings.Security.type == security_types::None) {
      obj["apiKey"] = token;
      obj["msg"] = "Success";
      obj["success"] = true;
      serializeJson(doc, g_content);
      request->send(200, _encoding_json, g_content);
      return;
    }
    DBG_PRINTLN("Web logging in...");
    char username[33] = "";
    char password[33] = "";
    char pin[5] = "";
    memset(username, 0x00, sizeof(username));
    memset(password, 0x00, sizeof(password));
    memset(pin, 0x00, sizeof(pin));
    bool fits = true;
    // Not request->hasArg("body"): a JSON body is only captured through the onBody callback
    // registered on /login (see WebCommon.h).
    if(asyncHasBody(request)) {
      DynamicJsonDocument docin(512);
      DeserializationError err = deserializeJson(docin, asyncBodyPtr(request), asyncBodyLen(request));
      if (err) {
        webServer.handleDeserializationError(request, err);
        return;
      }
      else {
          JsonObject objin = docin.as<JsonObject>();
          // `| nullptr`: a non-string value (number, null) yields nullptr, handled by copyCredential.
          fits &= copyCredential(username, sizeof(username), objin["username"] | (const char *)nullptr);
          fits &= copyCredential(password, sizeof(password), objin["password"] | (const char *)nullptr);
          fits &= copyCredential(pin, sizeof(pin), objin["pin"] | (const char *)nullptr);
      }
    }
    else {
      if(request->hasArg("username")) fits &= copyCredential(username, sizeof(username), request->arg("username").c_str());
      if(request->hasArg("password")) fits &= copyCredential(password, sizeof(password), request->arg("password").c_str());
      if(request->hasArg("pin")) fits &= copyCredential(pin, sizeof(pin), request->arg("pin").c_str());
    }
    // Lock active FOR THIS ADDRESS: refuse without comparing credentials. The slot is resolved once
    // here and reused below.
    login_tracker_t *tracker = loginTrackerFor(request->client()->remoteIP());
    if(loginIsLocked(*tracker)) {
      uint32_t retryAfter = (uint32_t)((tracker->lockUntil - millis() + 999) / 1000);
      obj["success"] = false;
      obj["msg"] = "Too many attempts. Please wait.";
      obj["retryAfter"] = retryAfter;
      serializeJson(doc, g_content);
      request->send(429, _encoding_json, g_content);
      return;
    }
    if(settings.Security.type == security_types::PinEntry) {
      DBG_PRINTLN("Validating pin");
      if(!fits || strlen(pin) == 0 || !secureEquals(pin, settings.Security.pin)) {
        obj["success"] = false;
        obj["msg"] = "Invalid Pin Entry";
      }
      else {
        obj["success"] = true;
        obj["msg"] = "Login successful";
        obj["apiKey"] = token;
      }
    }
    else if(settings.Security.type == security_types::Password) {
      if(!fits || strlen(username) == 0 || strlen(password) == 0 || !secureEquals(username, settings.Security.username) || !secureEquals(password, settings.Security.password)) {
        obj["success"] = false;
        obj["msg"] = "Invalid username or password";
      }
      else {
        obj["success"] = true;
        obj["msg"] = "Login successful";
        obj["apiKey"] = token;
      }
    }
    if(obj["success"] == true) {
      tracker->fails = 0;
      tracker->lockUntil = 0;
    }
    else {
      if(tracker->fails < 1000) tracker->fails++;
      if(tracker->fails > LOGIN_FREE_ATTEMPTS) {
        uint32_t secs = loginLockoutSeconds(tracker->fails);
        tracker->lockUntil = millis() + (secs * 1000UL);
        obj["retryAfter"] = secs;
        serializeJson(doc, g_content);
        request->send(429, _encoding_json, g_content);
        return;
      }
      // Still within the free quota: tell the UI where it stands.
      obj["attempt"] = tracker->fails;
      obj["maxAttempts"] = LOGIN_FREE_ATTEMPTS;
    }
    serializeJson(doc, g_content);
    request->send(200, _encoding_json, g_content);
    return;
  }

  static void handleLoginContext(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    resp.addElem("type", static_cast<uint8_t>(settings.Security.type));
    resp.addElem("permissions", settings.Security.permissions);
    // Verdict on the API key PRESENTED by this request. The route stays unauthenticated (it tells
    // the browser which login screen to show), but the UI needs to know whether the key it restored
    // from sessionStorage (Security.init(), 35-security.js) is still accepted, to avoid asking for
    // the PIN again on every reload. checkAuth(), not isAuthenticated(): no 401 may be sent here,
    // the JSON response is already being built.
    const bool authed = webServer.checkAuth(request, true);
    resp.addElem("authenticated", authed);
    resp.addElem("language", settings.language);
    resp.addElem("defaultLang", DEFAULT_EMBEDDED_LANG);
    resp.addElem("pendingLang", settings.pendingLang);
    resp.addElem("onboardingDone", settings.onboardingDone);
    // Real WebSocket pool limit, served so the UI does not hardcode it.
    resp.addElem("maxClients", (uint8_t)SOCK_MAX_CLIENTS);
    // CURRENT pool occupancy, so the UI only reports "too many clients" when the pool is really
    // full. connectedClients(), not activeClients(): zombies awaiting expiry occupy the pool too
    // (see Sockets.h).
    resp.addElem("wsClients", sockEmit.connectedClients());

    // Active connection type, served BEFORE the disclosure boundary below, so without auth: the
    // header badges (.status-options) are rendered outside #divAuthenticated and stay visible behind
    // the PIN screen, while /networksettings requires auth. Deliberate disclosure: only Wi-Fi,
    // Ethernet, PoE or access point, which a client reaching the device over that link mostly infers.
    const char *netType = "wifi";
    if(net.softAPOpened) netType = "hotspot";
    else if(static_cast<uint8_t>(settings.connType) >= static_cast<uint8_t>(conn_types_t::ethernet)
         && net.connType != conn_types_t::wifi)
      netType = (settings.Ethernet.boardType != 1 && settings.Ethernet.PWRPin != -1) ? "poe" : "lan";
    resp.addElem("netType", netType);

    // --- Disclosure boundary ---
    // Everything below describes THE DEVICE (MAC, hostname, firmware version, hardware profile,
    // flash/LittleFS geometry, CPU, uptime...), none of it needed to pick a login form, and this
    // route is public. The firmware version would tell a network scanner which known flaws apply.
    //
    // `detailed` is `authed || configOnly`, exactly what checkAuth(request, false) would return,
    // written out to avoid computing the token HMAC a second time. Config-only mode passes without
    // a key: its dashboard is public and its header shows uptime and device info.
    //
    // UI consequence: with full security the FIRST call (before login) lacks these fields, so
    // Security.login() reads /loginContext again with the key once login succeeds.
    const bool configOnly = (settings.Security.permissions & static_cast<uint8_t>(security_permissions::ConfigOnly)) == 0x01;
    const bool detailed = authed || configOnly;
    if(!detailed) {
      resp.endObject();
      resp.endResponse();
      return;
    }

    // `serverId`: read by the restore window (backup from this device or another one).
    // `model` has no caller here; kept, removing it would change the contract.
    resp.addElem("serverId", settings.serverId);
    resp.addElem("model", "ESPSomfyRTS");
    resp.addElem("version", settings.fwVersion.name);
    resp.addElem("hostname", settings.hostname);
    resp.addElem("hardwareProfile", settings.hardwareProfile);
    // Marker expected in a firmware image, so the browser can reject an incompatible file BEFORE
    // uploading it (Firmware.uploadFile). Served rather than hardcoded in JS: the partition layout
    // generation lives only in FW_PARTITION_LAYOUT. The check that counts is the install mode one,
    // since a REST client bypasses the UI.
    resp.addElem("fwImageMarker", FW_IMAGE_MARKER);
    #if LED_PROFILE_FIXED
    resp.addElem("ledPin", (int8_t)LED_PROFILE_PIN);
    #else
    resp.addElem("ledPin", settings.ledPin);
    #endif
    if (net.connType == conn_types_t::ethernet) {
      resp.addElem("mac", ETH.macAddress().c_str());
    } else {
      resp.addElem("mac", WiFi.macAddress().c_str());
    }
    resp.addElem("uptime", (uint32_t)(millis() / 1000));
    // Network session uptime from the ACTIVE interface (net.softAPOpened / net.connType), not the
    // configuration, so it stays right during a temporary AP fallback. net.apOpenedAt is separate
    // from net.connectedAt because the AP never goes through NetManager::setConnected().
    uint32_t netUptime = 0;
    const char *netMode = "wifi";
    if(net.softAPOpened && net.apOpenedAt > 0) {
      netUptime = (millis() - net.apOpenedAt) / 1000;
      netMode = "ap";
    } else if(net.connectedAt > 0) {
      netUptime = (millis() - net.connectedAt) / 1000;
      netMode = (net.connType == conn_types_t::ethernet) ? "eth" : "wifi";
    }
    resp.addElem("netUptime", netUptime);
    resp.addElem("netMode", netMode);
    resp.addElem("cpuFreq", ESP.getCpuFreqMHz());
    resp.addElem("cores", ESP.getChipCores());
    resp.addElem("flashSize", (uint32_t)(ESP.getFlashChipSize() / 1024 / 1024));
    size_t total = LittleFS.totalBytes();
    size_t used = LittleFS.usedBytes();
    resp.addElem("fsTotal", (uint32_t)(total / 1024));
    resp.addElem("fsUsed", (uint32_t)(used / 1024));
    // getSketchSize() hashes the whole image (SHA-256): computed once, the running image does not
    // change before reboot (OTA writes the other slot).
    static uint32_t appUsed = 0;
    if(!appUsed) appUsed = ESP.getSketchSize();
    const esp_partition_t *app = esp_ota_get_running_partition();
    resp.addElem("appTotal", (uint32_t)((app ? app->size : 0) / 1024));
    resp.addElem("appUsed", appUsed / 1024);
    resp.addElem("flashSpeed", (uint32_t)(ESP.getFlashChipSpeed() / 1000000));
    resp.addElem("resetReason", SysDiag::resetReason());
    prevent_info_t prev;
    if(SysDiag::lastPreventive(prev)) {
      resp.beginObject("arLast");
      resp.addElem("cause", static_cast<uint8_t>(prev.cause));
      resp.addElem("kb", (uint32_t)prev.kb);
      resp.addElem("epoch", prev.epoch);
      resp.addElem("count", (uint32_t)prev.count);
      resp.endObject();
    }
    resp.endObject();
    resp.endResponse();
  }

  static void handleSaveSecurity(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200); return; }
    if(!webServer.isAuthenticated(request, true)) return;

    StaticJsonDocument<768> doc;
    if (deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request))) { request->send(400, "text/plain", "J-Err"); return; }

    if (request->method() == AsyncHttp::POST || request->method() == AsyncHttp::PUT) {
      JsonObject obj = doc.as<JsonObject>();
      // Length check BEFORE fromJSON(): parseValueString/parseSecretString strlcpy into char[33]
      // (username, password) and char[5] (PIN), truncating SILENTLY. The UI bounds its fields, but
      // scripts and REST clients call this route directly.
      const char *inUser = obj["username"] | "";
      const char *inPass = obj["password"] | "";
      const char *inPin = obj["pin"] | "";
      if(strlen(inUser) >= sizeof(settings.Security.username)) {
        webServer.sendError(request, 400, "The username may not exceed 32 characters.", "USERNAME_TOO_LONG");
        return;
      }
      if(strlen(inPass) >= sizeof(settings.Security.password)) {
        webServer.sendError(request, 400, "The password may not exceed 32 characters.", "PASSWORD_TOO_LONG");
        return;
      }
      // An empty PIN means "unchanged" (parseSecretString ignores empty strings): only a supplied
      // value must be exactly 4 DIGITS, checked here since the UI is not the only client.
      if(strlen(inPin) > 0) {
        if(strlen(inPin) != sizeof(settings.Security.pin) - 1) {
          webServer.sendError(request, 400, "The pin must be exactly 4 digits.", "PIN_INVALID");
          return;
        }
        for(const char *c = inPin; *c; c++) {
          if(*c < '0' || *c > '9') {
            webServer.sendError(request, 400, "The pin must be exactly 4 digits.", "PIN_INVALID");
            return;
          }
        }
      }
      // Explicit removal of a stored secret. An empty string cannot do it: parseSecretString reads it
      // as "unchanged", which lets the UI save other settings without resending the password.
      bool clearPassword = obj["clearPassword"] | false;
      bool clearPin = obj["clearPin"] | false;
      // The type ACTIVE after this save, not before: clearing the secret authentication depends on
      // would lock everyone out (no input can match an empty string). The only guard for non-UI
      // clients.
      security_types newType = obj.containsKey("type") ? static_cast<security_types>(obj["type"].as<uint8_t>()) : settings.Security.type;
      if(clearPassword && newType == security_types::Password) {
        webServer.sendError(request, 400, "The password cannot be cleared while password security is active.", "CLEAR_ACTIVE_PASSWORD");
        return;
      }
      if(clearPin && newType == security_types::PinEntry) {
        webServer.sendError(request, 400, "The pin cannot be cleared while pin security is active.", "CLEAR_ACTIVE_PIN");
        return;
      }
      if(static_cast<uint8_t>(newType) > static_cast<uint8_t>(security_types::Password)) {
        webServer.sendError(request, 400, "Unknown security type.", "SECURITY_TYPE_INVALID");
        return;
      }
      if(newType == security_types::PinEntry && strlen(inPin) == 0 && strlen(settings.Security.pin) == 0) {
        webServer.sendError(request, 400, "Pin security needs a pin.", "PIN_INVALID");
        return;
      }
      if(newType == security_types::Password) {
        const char *userAfter = obj.containsKey("username") ? inUser : settings.Security.username;
        if(strlen(userAfter) == 0) {
          webServer.sendError(request, 400, "Password security needs a username.", "USERNAME_MISSING");
          return;
        }
        if(strlen(inPass) == 0 && strlen(settings.Security.password) == 0) {
          webServer.sendError(request, 400, "Password security needs a password.", "PASSWORD_MISSING");
          return;
        }
      }
      settings.Security.fromJSON(obj);
      // After fromJSON: a clear request wins over a new value in the same body, regardless of key order.
      if(clearPassword) settings.Security.password[0] = '\0';
      if(clearPin) settings.Security.pin[0] = '\0';
      if(!settings.Security.save()) {
        settings.Security.load();
        webServer.sendError(request, 500, "The security settings could not be saved.", "SECURITY_SAVE_FAILED");
        return;
      }
      // HTTP tokens are recomputed per request, so a new secret invalidates them at once; WebSocket
      // sessions are only authenticated at handshake and must be revoked. The browser reconnects by
      // itself with its new key (socket.onclose in 20-shell.js).
      sockRevokeAllClients();

      doc.clear();
      obj = doc.to<JsonObject>();

      char token[65];
      webServer.createAPIToken(request->client()->remoteIP(), token);
      settings.Security.toJSON(obj);
      obj["apiKey"] = token;

      serializeJson(doc, g_content);
      request->send(200, _encoding_json, g_content);
    } else {
      request->send(405, _encoding_json, "{\"s\":\"ERR\"}");
    }
  }

  static void handleGetSecurity(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    DynamicJsonDocument doc(192);
    JsonObject obj = doc.to<JsonObject>();
    settings.Security.toJSON(obj);
    serializeJson(doc, g_content);
    request->send(200, _encoding_json, g_content);
  }

  void registerRoutes(AsyncWebServer &server) {
    server.on("/login", AsyncHttp::ANY, handleLogin, nullptr, asyncBodyHandler);
    server.on("/loginContext", AsyncHttp::ANY, handleLoginContext);
    server.on("/saveSecurity", AsyncHttp::ANY, handleSaveSecurity, nullptr, asyncBodyHandler);
    server.on("/getSecurity", AsyncHttp::ANY, handleGetSecurity);
  }
}
