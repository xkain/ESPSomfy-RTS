// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <WiFi.h>
#include <esp_task_wdt.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "ConfigSettings.h"
#include "Utils.h"
#include "somfy/Somfy.h"
#include "Schedule.h"
#include "Scene.h"
#include "WResp.h"
#include "Web.h"
#include "MQTT.h"
#include "FwInfo.h"
#include "NetManager.h"
#include "Recovery.h"
#include "StatusLed.h"
#include "WebCommon.h"
#include "WebNetwork.h"
#include "../JsonHelpers.h"

extern ConfigSettings settings;
extern rebootDelay_t rebootDelay;
extern Web webServer;
extern MQTTClass mqtt;
extern NetManager net;
extern SomfyShadeController somfy;
extern ScheduleController schedule;
extern SceneController scenes;

namespace WebNetwork {
  // Blocking scan (WiFi.scanNetworks(false, ...), 2-6 s) right in the handler: one HTTP call, full
  // answer, no "scanning" state to poll. It blocks async_tcp (other HTTP/WebSocket clients) during
  // the scan, acceptable for a manual action.
  //
  // Scan lock: AsyncWebServer may run this handler for overlapping requests (two tabs, a refresh
  // during an automatic load). Unprotected, one run could iterate WiFi.SSID(i)/RSSI(i) while the
  // other calls WiFi.scanDelete() or WiFi.disconnect(false) on the same results. The lock
  // serializes scanNetworks()/read/scanDelete() per request.
  //
  // The lock lives in NetManager, not in this file: WifiSettings::ssidExists() (called by
  // /connectwifi on async_tcp, also a blocking scan) and NetManager::loop()/getStrongestAP() on the
  // main task (async scan, scanComplete, scanDelete) touch the same global scan state. All four go
  // through NetManager::lockScan().

  static void handleScanAps(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;

    // Unbounded wait: this is async_tcp, whose job is to wait. Only the main task uses the
    // non-blocking mode (see NetManager::lockScan).
    net.lockScan();

    // In AP mode, serve the list kept since scanBeforeAP() or the last scan: a live scan can drop
    // the very client asking for it. With a known SSID, loop() overwrites the results: always live.
    const bool keep = net.softAPOpened && net.preferredConnType() == conn_types_t::ap;
    int16_t n = keep && !request->hasParam("fresh") ? WiFi.scanComplete() : WIFI_SCAN_FAILED;
    const bool live = n < 0;
    if(live && net.softAPOpened) WiFi.disconnect(false);
    // Explicit per-channel time, equal to the Arduino default: shortening it SLOWS this route down
    // (see WIFI_SCAN_MS_PER_CHAN_INVENTORY in NetManager.h). The open problem is that the scan
    // freezes the whole HTTP service while it runs (2.92 s measured for a concurrent request).
    if(live) n = WiFi.scanNetworks(false, true, false, WIFI_SCAN_MS_PER_CHAN_INVENTORY);

    DBG_PRINT(live ? "Scanned " : "Listed ");
    DBG_PRINT(n);
    DBG_PRINTLN(" networks");
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    resp.beginObject("connected");
    resp.addElem("name", settings.WIFI.ssid);
    // NEVER the passphrase in clear: checkAuth() lets everything through while Security.type is
    // None (factory default), so anyone on the LAN could read it. The Wi-Fi form never reads it.
    resp.addElem("hasPassphrase", strlen(settings.WIFI.passphrase) > 0);
    resp.addElem("strength", (int32_t)WiFi.RSSI());
    resp.addElem("channel", (int32_t)WiFi.channel());
    resp.endObject();
    resp.beginArray("accessPoints");
    for(int i = 0; i < n; ++i) {
      if(WiFi.SSID(i).length() == 0 || WiFi.RSSI(i) < -95) continue; // Hidden or too weak to connect to.
      resp.beginObject();
      resp.addElem("name", WiFi.SSID(i).c_str());
      resp.addElem("channel", (int32_t)WiFi.channel(i));
      resp.addElem("strength", (int32_t)WiFi.RSSI(i));
      resp.addElem("macAddress", WiFi.BSSIDstr(i).c_str());
      resp.endObject();
    }
    resp.endArray();
    resp.endObject();
    resp.endResponse();
    // Free the results so the next /scanaps runs a fresh scan. Still under the lock: a concurrent
    // request must not read these results after they are freed. Kept in AP mode: a client dropped by
    // the scan reads them once it is back.
    if(!keep) WiFi.scanDelete();
    net.unlockScan();
    // async_tcp stack watermark: probably the deepest path of that task (WiFi.scanNetworks() goes
    // down the Wi-Fi stack). See ConfigSettings::reportAsyncTcpStackLow() and
    // CONFIG_ASYNC_TCP_STACK_SIZE in platformio.ini.
    ConfigSettings::reportAsyncTcpStackLow("/scanaps");
  }

  // Strict #rrggbb for the status LED colors. accentColor is not validated (a bad value only gives
  // an unexpected UI tint), but an unreadable string here silently gives a BLACK LED (see
  // parseLedColor, StatusLed.cpp), which looks like a broken LED: refuse it explicitly.
  static bool isHexColor(const char *s) {
    if(!s || *s != '#') return false;
    for(uint8_t i = 1; i <= 6; i++)
      if(!isxdigit((unsigned char)s[i])) return false;
    return s[7] == '\0';
  }
  static void handleTestLed(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    #if LED_PROFILE_FIXED
    bool started = statusLed.test((int8_t)LED_PROFILE_PIN, LED_PROFILE_ACTIVE_LOW, false, "#ffffff", 0);
    #else
    DynamicJsonDocument doc(512);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if (err) { webServer.handleDeserializationError(request, err); return; }
    JsonObject obj = doc.as<JsonObject>();
    int pin = obj["ledPin"] | -1;
    if(!isUsableOutputPin(pin)) {
      webServer.sendError(request, 400, "Invalid GPIO number for the status LED.", "LED_PIN_INVALID");
      return;
    }
    const char *owner = nullptr;
    if(somfyPinInUse((int8_t)pin, &owner)) {
      String msg = "{\"status\":\"ERROR\",\"code\":\"LED_PIN_IN_USE\",\"pin\":";
      msg += pin;
      msg += ",\"owner\":\"";
      msg += jsonEscape(owner ? owner : "");
      msg += "\",\"desc\":\"GPIO already assigned.\"}";
      request->send(400, "application/json", msg);
      return;
    }
    const char *color = obj["ledColorActivity"] | "#ffffff";
    if(!isHexColor(color)) color = "#ffffff";
    bool started = statusLed.test((int8_t)pin, obj["ledActiveLow"] | false, obj["ledAddressable"] | false, color, (uint8_t)(obj["ledColorOrder"] | 0));
    #endif
    if(!started) {
      webServer.sendError(request, 409, "A test is already running.", "LED_TEST_BUSY");
      return;
    }
    request->send(200, "application/json", "{\"status\":\"OK\"}");
  }
  static void handleSetGeneral(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    DynamicJsonDocument doc(512);

    if(settings.enableDebugLogs) {
      Serial.print("Plain: ");
      Serial.print(request->method());
      Serial.println(asyncGetBody(request));
    }
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if (err) {
      webServer.handleDeserializationError(request, err);
      return;
    }
    else {
      JsonObject obj = doc.as<JsonObject>();
      WebRequestMethodComposite method = request->method();
      if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
        // The host name belongs to /setNetwork (validated, applied to the network): removed here so
        // fromJSON() does not set it through a second, unchecked path.
        obj.remove("hostname");
        if(obj.containsKey("ledPin")) {
          int ledPin = obj["ledPin"].as<int>();
          #if LED_PROFILE_FIXED
          webServer.sendError(request, 400, "The status LED is wired in hardware on this device.", "LED_PIN_FIXED");
          return;
          #else
          // -1 = no LED. A flash pin would crash the device on every boot (see Recovery::_resolveLed()).
          if(ledPin != -1 && !isUsableOutputPin(ledPin)) {
            webServer.sendError(request, 400, "Invalid GPIO number for the status LED.", "LED_PIN_INVALID");
            return;
          }
          const char *owner = nullptr;
          if(somfyPinInUse((int8_t)ledPin, &owner)) {
            String msg = "{\"status\":\"ERROR\",\"code\":\"LED_PIN_IN_USE\",\"pin\":";
            msg += ledPin;
            msg += ",\"owner\":\"";
            // The device name is user input: escape it or a quote breaks this body.
            msg += jsonEscape(owner ? owner : "");
            msg += "\",\"desc\":\"GPIO already assigned.\"}";
            request->send(400, "application/json", msg);
            return;
          }
          #endif
        }
        if(obj.containsKey("headerMobileDisplay")) {
          uint8_t hmd = obj["headerMobileDisplay"].as<uint8_t>();
          if(hmd > HMD_NONE) {
            webServer.sendError(request, 400, "Invalid mobile header display option.", "HEADER_MOBILE_DISPLAY_INVALID");
            return;
          }
        }
        // The color only applies to an addressable LED, which no box has: the fixed profile refuses
        // it like ledPin rather than accept a setting with no visible effect.
        if(obj.containsKey("ledColorActivity")) {
          #if LED_PROFILE_FIXED
          webServer.sendError(request, 400, "The status LED is wired in hardware on this device.", "LED_PIN_FIXED");
          return;
          #else
          if(!isHexColor(obj["ledColorActivity"].as<const char *>())) {
            webServer.sendError(request, 400, "Status LED colors must be in #rrggbb form.", "LED_COLOR_INVALID");
            return;
          }
          #endif
        }
        if(obj.containsKey("ledColorOrder")) {
          #if LED_PROFILE_FIXED
          webServer.sendError(request, 400, "The status LED is wired in hardware on this device.", "LED_PIN_FIXED");
          return;
          #else
          if(obj["ledColorOrder"].as<uint8_t>() > LED_PIXEL_ORDER_RGB) {
            webServer.sendError(request, 400, "Unknown pixel byte order.", "LED_COLOR_ORDER_INVALID");
            return;
          }
          #endif
        }
        if(obj.containsKey("geoLat")) {
          float geoLat = obj["geoLat"].as<float>();
          // 99.0 = "position not set" sentinel (ConfigSettings.h, hasGeoPosition()), deliberately
          // out of range: the UI sends it to clear the position, it must not be rejected.
          if(geoLat != 99.0f && (geoLat < -90.0f || geoLat > 90.0f)) {
            webServer.sendError(request, 400, "Latitude must be between -90 and 90.", "GEO_LAT_INVALID");
            return;
          }
        }
        if(obj.containsKey("geoLon")) {
          float geoLon = obj["geoLon"].as<float>();
          if(geoLon < -180.0f || geoLon > 180.0f) {
            webServer.sendError(request, 400, "Longitude must be between -180 and 180.", "GEO_LON_INVALID");
            return;
          }
        }
        // This list must cover EVERY key ConfigSettings::fromJSON() handles, or a body holding only
        // a missing key is silently ignored with a 200 (the UI always posts the whole panel; a REST
        // client setting a single key would hit it).
        // `hostname`, `connType` and `language`, also read by fromJSON(), are DELIBERATELY absent:
        // their dedicated routes (/setNetwork, /setLang) do more than set the field (host name
        // check and network update, network interface reconfiguration, language code check and
        // pendingLang purge).
        if (obj.containsKey("ssdpBroadcast") || obj.containsKey("checkForUpdate") || obj.containsKey("enableDebugLogs")
            || obj.containsKey("ledPin") || obj.containsKey("ledActiveLow") || obj.containsKey("ledRfBlink")
            || obj.containsKey("ledAddressable")
            || obj.containsKey("ledColorActivity")
            || obj.containsKey("ledColorOrder")
            || obj.containsKey("headerMobileDisplay")
            || obj.containsKey("showRadioActivity")
            || obj.containsKey("showMovementIndicator") || obj.containsKey("dashCompact") || obj.containsKey("dashOrder") || obj.containsKey("sidebarMode") || obj.containsKey("dashLayout") || obj.containsKey("dashHideS") || obj.containsKey("dashHideG") || obj.containsKey("homeName")
            || obj.containsKey("accentColor") || obj.containsKey("catColors") || obj.containsKey("themeMode") || obj.containsKey("swShowGpio")
            || obj.containsKey("geoLat") || obj.containsKey("geoLon")
            || obj.containsKey("arMode") || obj.containsKey("arHour") || obj.containsKey("arMinute")
            || obj.containsKey("arDays") || obj.containsKey("arHeapKb")) {
          bool checkForUpdate = settings.checkForUpdate;
          settings.fromJSON(obj);
          settings.save();
          if(obj.containsKey("homeName")) somfy.publishHomeDisco();
          if(settings.checkForUpdate != checkForUpdate) FwInfo::emit();
          if(obj.containsKey("ledPin") || obj.containsKey("ledActiveLow")
             || obj.containsKey("ledAddressable")
             || obj.containsKey("ledColorActivity")
             || obj.containsKey("ledColorOrder")) statusLed.reconfigure();
        }
        // NTPSettings::fromJSON handles `ntpServer` AND `posixZone` (ConfigSettings.cpp): test BOTH
        // with an OR, or a body carrying only the time zone is lost while the route answers 200.
        // The UI hides this by always posting both fields together.
        if (obj.containsKey("ntpServer") || obj.containsKey("posixZone")) {
          settings.NTP.fromJSON(obj);
          settings.NTP.save();
        }
        request->send(200, "application/json", "{\"status\":\"OK\",\"desc\":\"Successfully set General Settings\"}");
      }
      else {
        webServer.sendError(request, 405, "Invalid HTTP Method: ");
      }
    }
  }

  static void handleSetNetwork(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    DynamicJsonDocument doc(1024);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if (err) {
      Serial.print("Error parsing JSON ");
      Serial.println(err.c_str());
      String msg = err.c_str();
      request->send(400, _encoding_html, ("Error parsing JSON body<br>" + msg).c_str());
    }
    else {
      JsonObject obj = doc.as<JsonObject>();
      WebRequestMethodComposite method = request->method();
      if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
        // Checked before any write: a refusal must leave nothing half saved. parseValueString()
        // would silently cut past 31 characters (char hostname[32]).
        const char *host = obj.containsKey("hostname") ? (obj["hostname"] | "") : nullptr;
        if(host) {
          size_t n = strlen(host);
          const char *code = n == 0 ? "INVALID_HOSTNAME" : n >= sizeof(settings.hostname) ? "HOSTNAME_LENGTH" : nullptr;
          for(size_t i = 0; !code && i < n; i++)
            if(!isalnum((unsigned char)host[i]) && host[i] != '-') code = "HOSTNAME_CHARS";
          if(code) {
            char body[160];
            snprintf(body, sizeof(body), "{\"status\":\"ERROR\",\"code\":\"%s\",\"desc\":\"The host name must be 1 to 31 letters, digits or hyphens.\"}", code);
            request->send(400, "application/json", body);
            return;
          }
        }
        bool reboot = false;
        // Saved before the connection type: a reboot scheduled below picks it up.
        if(host && strcmp(host, settings.hostname) != 0) {
          strlcpy(settings.hostname, host, sizeof(settings.hostname));
          settings.save();
          net.updateHostname();
        }
        const conn_types_t connType = obj.containsKey("connType")
          ? static_cast<conn_types_t>(obj["connType"].as<uint8_t>()) : settings.connType;
        if(connType != settings.connType) reboot = true;
        if(obj.containsKey("wifi")) {
          JsonObject objWifi = obj["wifi"];
          // Explicit refusal of an access point password outside WPA2 bounds (8-63):
          // WifiSettings::fromJSON drops it SILENTLY, so a caller other than the UI would get a 200
          // with the old password kept. Empty = unchanged (the client never receives the current
          // one); to OPEN the access point, send `apPasswordClear: true` (handled by
          // WifiSettings::fromJSON, no length to check here).
          if(objWifi.containsKey("apPassword")) {
            size_t apLen = strlen(objWifi["apPassword"] | "");
            if(apLen > 0 && (apLen < 8 || apLen > 63)) {
              webServer.sendError(request, 400, "The access point password must be between 8 and 63 characters.", "AP_PASSWORD_INVALID");
              return;
            }
          }
          if(connType == conn_types_t::wifi) {
            if(objWifi.containsKey("ssid") && strcmp(objWifi["ssid"] | "", settings.WIFI.ssid) != 0) {
              if(WiFi.softAPgetStationNum() == 0) reboot = true;
            }
            if(objWifi.containsKey("passphrase") && strcmp(objWifi["passphrase"] | "", settings.WIFI.passphrase) != 0) {
              if(WiFi.softAPgetStationNum() == 0) reboot = true;
            }
          }
          settings.WIFI.fromJSON(objWifi);
          settings.WIFI.save();
        }
        if(obj.containsKey("ethernet"))
        {
          JsonObject objEth = obj["ethernet"];
          if(connType == conn_types_t::ethernet || connType == conn_types_t::ethernetpref)
            reboot = true;
          settings.Ethernet.fromJSON(objEth);
          settings.Ethernet.save();
        }
        if (reboot) {
          DBG_PRINTLN("Rebooting ESP for new Network settings...");
          rebootDelay.rebootTime = millis() + 1000;
          rebootDelay.reboot = true;
        }
        // After the reboot is armed: NetManager::loop() would otherwise act on the new type at once
        // and cut the link before the response leaves.
        if(connType != settings.connType) {
          settings.connType = connType;
          settings.save();
        }
        request->send(200, "application/json", "{\"status\":\"OK\",\"desc\":\"Successfully set Network Settings\"}");
      }
      else {
        webServer.sendError(request, 405, "Invalid HTTP Method: ");
      }
    }
  }

  static void handleSetIP(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    DBG_PRINTLN("Setting IP...");
    DynamicJsonDocument doc(1024);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if (err) {
      webServer.handleDeserializationError(request, err);
      return;
    }
    else {
      JsonObject obj = doc.as<JsonObject>();
      WebRequestMethodComposite method = request->method();
      if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
        settings.IP.fromJSON(obj);
        settings.IP.save();
        request->send(200, "application/json", "{\"status\":\"OK\",\"desc\":\"Successfully set Network Settings\"}");
      }
      else {
        webServer.sendError(request, 405, "Invalid HTTP Method: ");
      }
    }
  }

  static void handleConnectWifi(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    DBG_PRINTLN("Settings WIFI connection...");
    DynamicJsonDocument doc(512);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if (err) {
      webServer.handleDeserializationError(request, err);
      return;
    }
    else {
      JsonObject obj = doc.as<JsonObject>();
      WebRequestMethodComposite method = request->method();
      if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
        String ssid = "";
        String passphrase = "";
        jget(obj, "ssid", ssid);
        jget(obj, "passphrase", passphrase);
        bool reboot = false;
        if (ssid.compareTo(settings.WIFI.ssid) != 0) reboot = true;
        if (passphrase.compareTo(settings.WIFI.passphrase) != 0) reboot = true;
        if (!settings.WIFI.ssidExists(ssid.c_str()) && ssid.length() > 0) {
          webServer.sendError(request, 400, "WiFi Network Does not exist");
        }
        else {
          SETCHARPROP(settings.WIFI.ssid, ssid.c_str(), sizeof(settings.WIFI.ssid));
          SETCHARPROP(settings.WIFI.passphrase, passphrase.c_str(), sizeof(settings.WIFI.passphrase));
          settings.WIFI.save();
          TRACE_ONLY(settings.WIFI.print());
          // 200, not 201: the generic JS clients (putJSONSync) treat any code != 200 as an error.
          request->send(200, _encoding_json, "{\"status\":\"OK\",\"desc\":\"Successfully set server connection\"}");
          if (reboot) {
            DBG_PRINTLN("Rebooting ESP for new WiFi settings...");
            rebootDelay.rebootTime = millis() + 1000;
            rebootDelay.reboot = true;
          }
        }
      }
      else {
        webServer.sendError(request, 405, "Invalid HTTP Method: ");
      }
    }
  }

  static void handleModuleSettings(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    resp.addElem("fwVersion", settings.fwVersion.name);
    // Hardware token of the asset name, computed by the firmware (FwInfo::boardToken) so the UI
    // does not keep its own chip -> suffix table.
    char assetDevice[40];
    FwInfo::boardToken(assetDevice, sizeof(assetDevice));
    resp.addElem("assetDevice", assetDevice);
    settings.toJSON(resp);
    settings.NTP.toJSON(resp);
    resp.endObject();
    resp.endResponse();
  }

  static void handleNetworkSettings(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    settings.toJSON(resp);
    resp.addElem("fwVersion", settings.fwVersion.name);
    resp.beginObject("ethernet");
    settings.Ethernet.toJSON(resp);
    resp.endObject();
    resp.beginObject("wifi");
    settings.WIFI.toJSON(resp);
    resp.endObject();
    resp.beginObject("ip");
    settings.IP.toJSON(resp);
    resp.endObject();
    resp.endObject();
    resp.endResponse();
  }

  static void handleConnectMqtt(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    DynamicJsonDocument doc(1024);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if (err) {
      webServer.handleDeserializationError(request, err);
      return;
    }
    else {
      JsonObject obj = doc.as<JsonObject>();
      WebRequestMethodComposite method = request->method();
      DBG_PRINT("Saving MQTT ");
      DBG_PRINT(F("HTTP Method: "));
      DBG_PRINTLN(request->method());
      if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
        // Root topic checked here, before any side effect. fromJSON() refuses the same thing below
        // and is authoritative, but the discovery sweep that follows must not run for a payload
        // that will be rejected anyway.
        if(obj.containsKey("rootTopic") && !MQTTSettings::isValidRootTopic(obj["rootTopic"] | "")) {
          webServer.sendError(request, 400, "Invalid MQTT root topic");
          return;
        }
        // Home Assistant discovery entries removed BEFORE applying the new settings: it is the only
        // moment MQTT is still connected AND pubDisco/discoTopic still name the published entries.
        // After fromJSON() the firmware can no longer name them: they would stay retained on the
        // broker and HA would keep entities for a device that no longer announces itself.
        const char *newDiscoTopic = obj["discoTopic"] | settings.MQTT.discoTopic;
        const bool discoTurnedOff = obj.containsKey("pubDisco") && !obj["pubDisco"].as<bool>();
        if(discoTurnedOff || strcmp(newDiscoTopic, settings.MQTT.discoTopic) != 0) {
          somfy.unpublishDisco();
          schedule.unpublishDisco();
          scenes.unpublishDisco();
        }
        if(!settings.MQTT.fromJSON(obj)) {
          webServer.sendError(request, 400, "Invalid MQTT root topic");
          return;
        }
        mqtt.disconnect();
        mqtt.lastConnState = -1;
        // save() result checked: an NVS write can fail (see the NVS invariants in
        // ConfigSettings.h). Answering 200 on a lost save shows success while the old settings
        // come back on the next reboot.
        if(!settings.MQTT.save()) {
          webServer.sendError(request, 500, "Settings could not be saved to NVS.");
          return;
        }
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        settings.MQTT.toJSON(resp);
        resp.endObject();
        resp.endResponse();
      }
      else {
        webServer.sendError(request, 405, "Invalid HTTP Method: ");
      }
    }
  }

  static void handleMqttSettings(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    settings.MQTT.toJSON(resp);
    resp.addElem("connected", mqtt.connected());
    resp.addElem("connState", (int32_t)mqtt.lastConnState);
    resp.endObject();
    resp.endResponse();
  }

  void registerRoutes(AsyncWebServer &server) {
    server.on("/scanaps", AsyncHttp::ANY, handleScanAps);
    server.on("/setgeneral", AsyncHttp::ANY, handleSetGeneral, nullptr, asyncBodyHandler);
    server.on("/testLed", AsyncHttp::ANY, handleTestLed, nullptr, asyncBodyHandler);
    server.on("/setNetwork", AsyncHttp::ANY, handleSetNetwork, nullptr, asyncBodyHandler);
    server.on("/setIP", AsyncHttp::ANY, handleSetIP, nullptr, asyncBodyHandler);
    server.on("/connectwifi", AsyncHttp::ANY, handleConnectWifi, nullptr, asyncBodyHandler);
    server.on("/modulesettings", AsyncHttp::ANY, handleModuleSettings);
    server.on("/networksettings", AsyncHttp::ANY, handleNetworkSettings);
    server.on("/connectmqtt", AsyncHttp::ANY, handleConnectMqtt, nullptr, asyncBodyHandler);
    server.on("/mqttsettings", AsyncHttp::ANY, handleMqttSettings);
  }
}
