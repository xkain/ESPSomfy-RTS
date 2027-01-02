// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include "ConfigSettings.h"
#include "Utils.h"
#include "somfy/Somfy.h"
#include "StatusLed.h"
#include "WResp.h"
#include "Web.h"
#include "WebCommon.h"
#include "WebRadioCommands.h"
#include "somfy/RadioJobs.h"
#include "../JsonHelpers.h"

extern ConfigSettings settings;
extern SomfyShadeController somfy;
extern Web webServer;

namespace WebRadioCommands {

  void handleShadeCommand(AsyncWebServerRequest *request) {
    if (request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    uint8_t shadeId = 255;
    uint8_t target = 255;
    uint8_t stepSize = 0;
    int8_t repeat = -1;
    somfy_commands command = somfy_commands::My;
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (request->hasArg("shadeId")) {
        shadeId = atoi(request->arg("shadeId").c_str());
        if (request->hasArg("command")) command = translateSomfyCommand(request->arg("command"));
        else if (request->hasArg("target")) target = atoi(request->arg("target").c_str());
        if (request->hasArg("repeat")) repeat = atoi(request->arg("repeat").c_str());
        if(request->hasArg("stepSize")) stepSize = atoi(request->arg("stepSize").c_str());
      }
      else if (asyncHasBody(request)) {
        DBG_PRINTLN("Sending Shade Command");
        if(settings.enableDebugLogs) { Serial.print("Received:"); Serial.println(asyncBodyPtr(request)); }
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if(!jget(obj, "shadeId", shadeId))
           {
            webServer.sendError(request, 500, "No shade id was supplied.");
            return;
          }
          if (obj.containsKey("command")) {
              const char *scmd = obj["command"] | "";
              command = translateSomfyCommand(scmd);
          }
          else if (obj.containsKey("target")) {
              target = obj["target"].as<uint8_t>();
          }
          jget(obj, "repeat", repeat);
          jget(obj, "stepSize", stepSize);
        }
      }
      else {
        webServer.sendError(request, 500, "No shade object supplied.");
        return;
      }
      SomfyShade* shade = somfy.getShadeById(shadeId);
      if (shade) {
        bool queued = target <= 100
            ? radioJobs.shadeTarget(shadeId, shade->transformPosition(target))
            : radioJobs.shadeCommand(shadeId, command, repeat > 0 ? repeat : RADIO_REPEAT_DEFAULT, stepSize);
        if(!queued) {
          webServer.sendError(request, 503, "Radio queue full.");
          return;
        }
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        // Route at level `false`, secrets only at CONFIG level, like /shades: otherwise "config only"
        // mode would leak the address and rolling code without a key (same in the routes below).
        shade->toJSONRef(resp, webServer.checkAuth(request, true));
        resp.endObject();
        resp.endResponse();
      }
      else {
          webServer.sendError(request, 500, "Shade with the specified id not found.");
      }
    }
    else
      webServer.rejectMethod(request);
  }

  void handleRepeatCommand(AsyncWebServerRequest *request) {
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    uint8_t shadeId = 255;
    uint8_t groupId = 255;
    uint8_t stepSize = 0;
    int8_t repeat = -1;
    somfy_commands command = somfy_commands::My;
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if(request->hasArg("shadeId")) shadeId = atoi(request->arg("shadeId").c_str());
      else if(request->hasArg("groupId")) groupId = atoi(request->arg("groupId").c_str());
      if(request->hasArg("command")) command = translateSomfyCommand(request->arg("command"));
      if(request->hasArg("repeat")) repeat = atoi(request->arg("repeat").c_str());
      if(request->hasArg("stepSize")) stepSize = atoi(request->arg("stepSize").c_str());
      if(shadeId == 255 && groupId == 255 && asyncHasBody(request)) {
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          jget(obj, "shadeId", shadeId);
          jget(obj, "groupId", groupId);
          jget(obj, "stepSize", stepSize);
          if (obj.containsKey("command")) {
              const char *scmd = obj["command"] | "";
              command = translateSomfyCommand(scmd);
          }
          jget(obj, "repeat", repeat);
        }
      }
      if(shadeId != 255) {
        SomfyShade *shade = somfy.getShadeById(shadeId);
        if(!shade) {
          webServer.sendError(request, 500, "Shade reference could not be found.");
          return;
        }
        if(shade->shadeType == shade_types::garage1 && command == somfy_commands::Prog) command = somfy_commands::Toggle;
        if(!shade->isLastCommand(command)) {
          shade->sendCommand(command, repeat >= 0 ? repeat : shade->repeats, stepSize);
        }
        else {
          shade->repeatFrame(repeat >= 0 ? repeat : shade->repeats);
        }
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        shade->toJSONRef(resp, webServer.checkAuth(request, true));
        resp.endObject();
        resp.endResponse();
      }
      else if(groupId != 255) {
        SomfyGroup * group = somfy.getGroupById(groupId);
        if(!group) {
          webServer.sendError(request, 500, "Group reference could not be found.");
          return;
        }
        // Held key: a free group has no frame of its own to repeat, except Prog while pairing.
        // Nor has a paired group just stopped member by member: its My would move those at rest.
        if(group->isFree() ? command != somfy_commands::Prog : command == somfy_commands::My && group->haltAt != 0) {}
        else if(!group->isLastCommand(command)) {
          group->sendCommand(command, repeat >= 0 ? repeat : group->repeats, stepSize);
        }
        else
          group->repeatFrame(repeat >= 0 ? repeat : group->repeats);
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        group->toJSONRef(resp, webServer.checkAuth(request, true));
        resp.endObject();
        resp.endResponse();
      }
    }
    else {
      webServer.rejectMethod(request);
    }
  }

  void handleGroupCommand(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    uint8_t groupId = 255;
    uint8_t stepSize = 0;
    int8_t repeat = -1;
    uint8_t target = 255;
    somfy_commands command = somfy_commands::My;
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (request->hasArg("groupId")) {
        groupId = atoi(request->arg("groupId").c_str());
        if (request->hasArg("command")) command = translateSomfyCommand(request->arg("command"));
        else if (request->hasArg("target")) target = atoi(request->arg("target").c_str());
        if(request->hasArg("repeat")) repeat = atoi(request->arg("repeat").c_str());
        if(request->hasArg("stepSize")) stepSize = atoi(request->arg("stepSize").c_str());
      }
      else if (asyncHasBody(request)) {
        DBG_PRINTLN("Sending Group Command");
        if(settings.enableDebugLogs) { Serial.print("Received:"); Serial.println(asyncBodyPtr(request)); }
        DynamicJsonDocument doc(256);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if(!jget(obj, "groupId", groupId))
           {
            webServer.sendError(request, 500, "No group id was supplied.");
            return;
          }
          if (obj.containsKey("command")) {
            const char *scmd = obj["command"] | "";
            command = translateSomfyCommand(scmd);
          }
          else if (obj.containsKey("target")) target = obj["target"].as<uint8_t>();
          jget(obj, "repeat", repeat);
          jget(obj, "stepSize", stepSize);
        }
      }
      else {
        webServer.sendError(request, 500, "No group object supplied.");
        return;
      }
      SomfyGroup * group = somfy.getGroupById(groupId);
      if (group) {
        bool queued = target <= 100
            ? radioJobs.groupTarget(groupId, (float)target, -1.0f)
            : radioJobs.groupCommand(groupId, command, repeat >= 0 ? repeat : RADIO_REPEAT_DEFAULT, stepSize);
        if(!queued) {
          webServer.sendError(request, 503, "Radio queue full.");
          return;
        }
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        group->toJSONRef(resp, webServer.checkAuth(request, true));
        resp.endObject();
        resp.endResponse();
      }
      else {
        webServer.sendError(request, 500, "Group with the specified id not found.");
      }
    }
    else
      webServer.rejectMethod(request);
  }

  void handleHomeCommand(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    if(method != AsyncHttp::PUT && method != AsyncHttp::POST) { webServer.rejectMethod(request); return; }
    if(!asyncHasBody(request)) { webServer.sendError(request, 500, "No command supplied."); return; }
    DynamicJsonDocument doc(256);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if(err) { webServer.handleDeserializationError(request, err); return; }
    JsonObject obj = doc.as<JsonObject>();
    const char *scmd = obj["command"] | "";
    somfy_commands cmd;
    if(strcmp(scmd, "up") == 0) cmd = somfy_commands::Up;
    else if(strcmp(scmd, "down") == 0) cmd = somfy_commands::Down;
    else if(strcmp(scmd, "stop") == 0) cmd = somfy_commands::My;
    else { webServer.sendError(request, 400, "Command must be up, down or stop."); return; }
    uint8_t roomId = 255;
    jget(obj, "roomId", roomId);
    if(radioJobs.homeCommand(cmd, roomId) > 0) { webServer.sendError(request, 503, "Radio queue full."); return; }
    request->send(200, _encoding_json, "{\"status\":\"SUCCESS\"}");
  }

  void handleTiltCommand(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    uint8_t shadeId = 255;
    uint8_t target = 255;
    somfy_commands command = somfy_commands::My;
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (request->hasArg("shadeId")) {
        shadeId = atoi(request->arg("shadeId").c_str());
        if (request->hasArg("command")) command = translateSomfyCommand(request->arg("command"));
        else if(request->hasArg("target")) target = atoi(request->arg("target").c_str());
      }
      else if (asyncHasBody(request)) {
        DBG_PRINTLN("Sending Shade Tilt Command");
        if(settings.enableDebugLogs) { Serial.print("Received:"); Serial.println(asyncBodyPtr(request)); }
        DynamicJsonDocument doc(256);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if(!jget(obj, "shadeId", shadeId))
           {
            webServer.sendError(request, 500, "No shade id was supplied.");
            return;
          }
          if (obj.containsKey("command")) {
            const char *scmd = obj["command"] | "";
            command = translateSomfyCommand(scmd);
          }
          else if(obj.containsKey("target")) {
            target = obj["target"].as<uint8_t>();
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No shade object supplied.");
        return;
      }
      SomfyShade* shade = somfy.getShadeById(shadeId);
      if (shade) {
        bool queued = target <= 100
            ? radioJobs.shadeTiltTarget(shadeId, shade->transformPosition(target))
            : radioJobs.shadeTilt(shadeId, command);
        if(!queued) {
          webServer.sendError(request, 503, "Radio queue full.");
          return;
        }
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        shade->toJSONRef(resp, webServer.checkAuth(request, true));
        resp.endObject();
        resp.endResponse();
      }
      else {
        webServer.sendError(request, 500, "Shade with the specified id not found.");
      }
    }
    else
      webServer.rejectMethod(request);
  }

  void handleSetPositions(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    uint8_t shadeId = (request->hasArg("shadeId")) ? atoi(request->arg("shadeId").c_str()) : 255;
    int8_t pos = (request->hasArg("position")) ? atoi(request->arg("position").c_str()) : -1;
    int8_t tiltPos = (request->hasArg("tiltPosition")) ? atoi(request->arg("tiltPosition").c_str()) : -1;
    if(asyncHasBody(request)) {
      DynamicJsonDocument doc(512);
      DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
      if (err) {
        webServer.handleDeserializationError(request, err);
        return;
      }
      else {
        JsonObject obj = doc.as<JsonObject>();
        jget(obj, "shadeId", shadeId);
        jget(obj, "position", pos);
        jget(obj, "tiltPosition", tiltPos);
      }
    }
    if(shadeId != 255) {
      SomfyShade *shade = somfy.getShadeById(shadeId);
      if(shade) {
        if(pos >= 0) shade->target = shade->currentPos = shade->transformPosition(constrain(pos, 0, 100));
        if(tiltPos >= 0 && shade->tiltType != tilt_types::none) shade->tiltTarget = shade->currentTiltPos = shade->transformPosition(constrain(tiltPos, 0, 100));
        shade->emitState();
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        shade->toJSON(resp, webServer.checkAuth(request, true));
        resp.endObject();
        resp.endResponse();
      }
      else
        webServer.sendError(request, 500, "An invalid shadeId was provided");
    }
    else {
      webServer.sendError(request, 500, "shadeId was not provided");
    }
  }

  void handleSetSensor(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    uint8_t shadeId = (request->hasArg("shadeId")) ? atoi(request->arg("shadeId").c_str()) : 255;
    uint8_t groupId = (request->hasArg("groupId")) ? atoi(request->arg("groupId").c_str()) : 255;
    int8_t sunny = (request->hasArg("sunny")) ? toBoolean(request->arg("sunny").c_str(), false) ? 1 : 0 : -1;
    int8_t windy = (request->hasArg("windy")) ? atoi(request->arg("windy").c_str()) : -1;
    int8_t repeat = (request->hasArg("repeat")) ? atoi(request->arg("repeat").c_str()) : -1;
    if(asyncHasBody(request)) {
      DynamicJsonDocument doc(512);
      DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
      if (err) {
        webServer.handleDeserializationError(request, err);
        return;
      }
      else {
        JsonObject obj = doc.as<JsonObject>();
        jget(obj, "shadeId", shadeId);
        jget(obj, "groupId", groupId);
        if(obj.containsKey("sunny")) {
          if(obj["sunny"].is<bool>())
            sunny = obj["sunny"].as<bool>() ? 1 : 0;
          else
            sunny = obj["sunny"].as<int8_t>();
        }
        if(obj.containsKey("windy")) {
          if(obj["windy"].is<bool>())
            windy = obj["windy"].as<bool>() ? 1 : 0;
          else
            windy = obj["windy"].as<int8_t>();
        }
        jget(obj, "repeat", repeat);
      }
    }
    if(shadeId != 255) {
      SomfyShade *shade = somfy.getShadeById(shadeId);
      if(shade) {
        if(!radioJobs.shadeSensor(shadeId, windy, sunny, repeat >= 0 ? (uint8_t)repeat : shade->repeats)) {
          webServer.sendError(request, 503, "Radio queue full.");
          return;
        }
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        shade->toJSON(resp, webServer.checkAuth(request, true));
        resp.endObject();
        resp.endResponse();
      }
      else
        webServer.sendError(request, 500, "An invalid shadeId was provided");

    }
    else if(groupId != 255) {
      SomfyGroup *group = somfy.getGroupById(groupId);
      if(group) {
        if(!radioJobs.groupSensor(groupId, windy, sunny, repeat >= 0 ? (uint8_t)repeat : group->repeats)) {
          webServer.sendError(request, 503, "Radio queue full.");
          return;
        }
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        group->toJSON(resp, webServer.checkAuth(request, true));
        resp.endObject();
        resp.endResponse();
      }
      else
        webServer.sendError(request, 500, "An invalid groupId was provided");
    }
    else {
      webServer.sendError(request, 500, "shadeId was not provided");
    }
  }

  static void handleSetMyPosition(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    uint8_t shadeId = 255;
    int8_t pos = -1;
    int8_t tilt = -1;
    bool learn = false;
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (request->hasArg("shadeId")) {
        shadeId = atoi(request->arg("shadeId").c_str());
        if(request->hasArg("pos")) pos = atoi(request->arg("pos").c_str());
        learn = request->hasArg("learn") && request->arg("learn") == "true";
        if(request->hasArg("tilt")) tilt = atoi(request->arg("tilt").c_str());
      }
      else if (asyncHasBody(request)) {
        DynamicJsonDocument doc(256);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if(!jget(obj, "shadeId", shadeId))
           {
            // A second send() replaces the response already set (the last one wins): every error
            // must return.
            webServer.sendError(request, 500, "No shade id was supplied.");
            return;
          }
          jget(obj, "pos", pos);
          jget(obj, "tilt", tilt);
          learn = obj["learn"] | false;
        }
      }
      else {
        webServer.sendError(request, 500, "No shade object supplied.");
        return;
      }
      SomfyShade* shade = somfy.getShadeById(shadeId);
      if (shade) {
        // Falls back to myTiltPos, never myPos: a /setMyPosition without `tilt` would otherwise
        // store the favorite height as the favorite tilt. -1 keeps the "not set" meaning.
        // myTiltPos is already internal, only a supplied tilt goes through transformPosition().
        float myTilt = tilt >= 0 ? shade->transformPosition(tilt) : shade->myTiltPos;
        if(shade->tiltType == tilt_types::none) myTilt = -1.0f;
        if(pos < 0 || pos > 100) {
          webServer.sendError(request, 500, "A position between 0 and 100 is required.");
          return;
        }
        if(!shade->supportsMyPosition()) {
          webServer.sendError(request, 500, "This shade type does not support a my position.");
          return;
        }
        // learn: the motor already has its My position and the device is stopped there; it is
        // stored without transmitting (see SomfyShade::learnMyPosition).
        if(learn) {
          if(!shade->learnMyPosition(shade->transformPosition(pos), myTilt)) {
            webServer.sendError(request, 500, "The my position can only be learned on an idle shade without simulated my.");
            return;
          }
        }
        else shade->setMyPosition(shade->transformPosition(pos), myTilt);
        {
          JsonAsyncResponse resp;
          resp.beginResponse(request);
          resp.beginObject();
          // toJSON(), not toJSONRef() which omits myPos/myTiltPos: the client needs them to refresh
          // without waiting for a socket broadcast.
          shade->toJSON(resp);
          resp.endObject();
          resp.endResponse();
        }
      }
      else {
        webServer.sendError(request, 500, "Shade with the specified id not found.");
      }
    }
    else
      webServer.rejectMethod(request);
  }

  static void handleSetFavorites(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    if(!asyncHasBody(request)) {
      webServer.sendError(request, 500, "No shade object supplied.");
      return;
    }
    DynamicJsonDocument doc(512);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if(err) {
      webServer.handleDeserializationError(request, err);
      return;
    }
    JsonObject obj = doc.as<JsonObject>();
    uint8_t shadeId = 255;
    if(!jget(obj, "shadeId", shadeId)) {
      webServer.sendError(request, 500, "No shade id was supplied.");
      return;
    }
    SomfyShade *shade = somfy.getShadeById(shadeId);
    if(!shade) {
      webServer.sendError(request, 500, "Shade with the specified id not found.");
      return;
    }
    if(obj.containsKey("pos")) SomfyShade::setFavorites(shade->favPos, obj["pos"].as<JsonArray>());
    if(obj.containsKey("tilt")) SomfyShade::setFavorites(shade->favTilt, obj["tilt"].as<JsonArray>());
    somfy.isDirty = true;
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    shade->toJSON(resp);
    resp.endObject();
    resp.endResponse();
  }
  static void handleSetRollingCode(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      uint8_t shadeId = 255;
      uint8_t groupId = 255;
      uint16_t rollingCode = 0;
      if (asyncHasBody(request)) {
        StaticJsonDocument<129> doc;
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          jget(obj, "shadeId", shadeId);
          jget(obj, "groupId", groupId);
          jget(obj, "rollingCode", rollingCode);
        }
      }
      else if (request->hasArg("shadeId")) {
        shadeId = atoi(request->arg("shadeId").c_str());
        rollingCode = atoi(request->arg("rollingCode").c_str());
      }
      // A group also transmits with its own counter (NVS "ShadeCodes", keyed by its address).
      if (groupId != 255) {
        SomfyGroup* group = somfy.getGroupById(groupId);
        if (!group) {
          webServer.sendError(request, 500, "Group not found to set rolling code");
          return;
        }
        group->setRollingCode(rollingCode);
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        group->toJSON(resp);
        resp.endObject();
        resp.endResponse();
        return;
      }
      SomfyShade* shade = nullptr;
      if (shadeId != 255) shade = somfy.getShadeById(shadeId);
      if (!shade) {
        webServer.sendError(request, 500, "Shade not found to set rolling code");
      }
      else {
        shade->setRollingCode(rollingCode);
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        shade->toJSON(resp);
        resp.endObject();
        resp.endResponse();
      }
    }
    // Registered as AsyncHttp::ANY: without a response here, ESPAsyncWebServer never closes the
    // request and the client waits for its own timeout.
    else webServer.rejectMethod(request);
  }

  static void handleSetPaired(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    uint8_t shadeId = 255;
    bool paired = false;
    if(asyncHasBody(request)) {
      DynamicJsonDocument doc(512);
      DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
      if(err) {
          webServer.handleDeserializationError(request, err);
          return;
      }
      else {
        JsonObject obj = doc.as<JsonObject>();
        jget(obj, "shadeId", shadeId);
        jget(obj, "paired", paired);
      }
    }
    else if (request->hasArg("shadeId"))
      shadeId = atoi(request->arg("shadeId").c_str());
    if(request->hasArg("paired"))
      paired = toBoolean(request->arg("paired").c_str(), false);
    SomfyShade* shade = nullptr;
    if (shadeId != 255) shade = somfy.getShadeById(shadeId);
    if (!shade) {
      webServer.sendError(request, 500, "Shade not found to pair");
    }
    else {
      shade->paired = paired;
      shade->save();
      JsonAsyncResponse resp;
      resp.beginResponse(request);
      resp.beginObject();
      shade->toJSON(resp);
      resp.endObject();
      resp.endResponse();
    }
  }

  static void handleUnpairShade(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      uint8_t shadeId = 255;
      if (asyncHasBody(request)) {
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          jget(obj, "shadeId", shadeId);
        }
      }
      else if (request->hasArg("shadeId"))
        shadeId = atoi(request->arg("shadeId").c_str());
      SomfyShade* shade = nullptr;
      if (shadeId != 255) shade = somfy.getShadeById(shadeId);
      if (!shade) {
        webServer.sendError(request, 500, "Shade not found to unpair");
      }
      else {
        if(!radioJobs.shadeCommand(shadeId, somfy_commands::Prog, shade->bitLength == 56 ? 7 : 1)) {
          webServer.sendError(request, 503, "Radio queue full.");
          return;
        }
        shade->paired = false;
        shade->save();
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        shade->toJSON(resp);
        resp.endObject();
        resp.endResponse();
      }
    }
    else webServer.rejectMethod(request);
  }

  static bool readListenerBody(AsyncWebServerRequest *request, uint32_t &address, char *name, size_t nameLen);
  // Names follow at the same index as addresses. Only the UI reads these responses; /controller
  // keeps its `repeaters` array of numbers.
  static void sendRepeaters(AsyncWebServerRequest *request) {
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    resp.beginArray("repeaters");
    somfy.toJSONRepeaters(resp);
    resp.endArray();
    resp.beginArray("repeaterNames");
    somfy.toJSONRepeaterNames(resp);
    resp.endArray();
    resp.endObject();
    resp.endResponse();
  }
  static void handleLinkRepeater(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      uint32_t address;
      char name[sizeof(somfy.repeaterNames[0])];
      if(!readListenerBody(request, address, name, sizeof(name))) return;
      bool known = false;
      for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) known |= somfy.repeaters[i] == address;
      if(!known && somfy.isRemoteAddressInUse(address, 255, 255))
        request->send(500, _encoding_json, "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":-14}");
      else if(!somfy.linkRepeater(address))
        request->send(500, _encoding_json, "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":-18}");
      else {
        // linkRepeater() is also used when loading shades.cfg, so it does not mark anything dirty.
        somfy.isDirty = true;
        if(name[0]) somfy.renameRepeater(address, name);
        sendRepeaters(request);
      }
    }
    else webServer.rejectMethod(request);
  }
  static void handleRenameRepeater(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      uint32_t address;
      char name[sizeof(somfy.repeaterNames[0])];
      if(!readListenerBody(request, address, name, sizeof(name))) return;
      if(!somfy.renameRepeater(address, name))
        webServer.sendError(request, 404, "Remote is not repeated.");
      else sendRepeaters(request);
    }
    else webServer.rejectMethod(request);
  }
  // Name of a linked remote, keyed by its address; an empty name clears it.
  static void handleRenameRemote(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      uint32_t address;
      char name[sizeof(somfy.remoteNames[0].name)];
      if(!readListenerBody(request, address, name, sizeof(name))) return;
      if(!somfy.isLinkedRemote(address)) webServer.sendError(request, 404, "Remote is not linked.");
      else if(!somfy.renameRemote(address, name)) webServer.sendError(request, 409, "No room for another remote name.", "REMOTE_NAMES_FULL");
      else {
        JsonAsyncResponse resp;
        resp.beginResponse(request);
        resp.beginObject();
        resp.addElem("address", address);
        resp.addElem("name", somfy.remoteName(address));
        resp.endObject();
        resp.endResponse();
      }
    }
    else webServer.rejectMethod(request);
  }
  static void handleUnlinkRepeater(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      uint32_t address;
      char name[sizeof(somfy.repeaterNames[0])];
      if(!readListenerBody(request, address, name, sizeof(name))) return;
      somfy.unlinkRepeater(address);
      sendRepeaters(request);
    }
    else webServer.rejectMethod(request);
  }

  // --- Listened remotes ---
  // Same body for the three routes: `address` (or `remoteAddress`, like repeaters) and `name`.
  // False, response already sent, if the body is unreadable or the address missing.
  static bool readListenerBody(AsyncWebServerRequest *request, uint32_t &address, char *name, size_t nameLen) {
    address = 0;
    name[0] = '\0';
    if (asyncHasBody(request)) {
      DynamicJsonDocument doc(512);
      DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
      if (err) {
        webServer.handleDeserializationError(request, err);
        return false;
      }
      JsonObject obj = doc.as<JsonObject>();
      if(!jget(obj, "address", address))
       jget(obj, "remoteAddress", address);
      if (obj.containsKey("name")) strlcpyUtf8(name, obj["name"] | "", nameLen);
    }
    else {
      if(request->hasArg("address")) address = strtoul(request->arg("address").c_str(), nullptr, 10);
      if(request->hasArg("name")) strlcpyUtf8(name, request->arg("name").c_str(), nameLen);
    }
    if(address == 0) {
      webServer.sendError(request, 500, "No remote address was supplied.");
      return false;
    }
    return true;
  }
  // Common response: the full list, like /linkRepeater. These routes require CONFIG level, so the
  // address may be sent in clear.
  static void sendListeners(AsyncWebServerRequest *request) {
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginArray();
    somfy.toJSONListeners(resp, true);
    resp.endArray();
    resp.endResponse();
  }
  static void handleLinkListener(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      uint32_t address;
      char name[sizeof(somfy_listener_t::name)];
      if(!readListenerBody(request, address, name, sizeof(name))) return;
      int8_t code = somfy.linkListener(address, name);
      if(code != 0) {
        // Same shape as the /addShade data errors, so the code reaches the client.
        char buf[80];
        snprintf(buf, sizeof(buf), "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":%d}", code);
        request->send(500, _encoding_json, buf);
        return;
      }
      somfy.publishListeners();
      sendListeners(request);
    }
    else webServer.rejectMethod(request);
  }
  static void handleRenameListener(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      uint32_t address;
      char name[sizeof(somfy_listener_t::name)];
      if(!readListenerBody(request, address, name, sizeof(name))) return;
      if(!somfy.renameListener(address, name)) {
        webServer.sendError(request, 404, "Remote is not listened.");
        return;
      }
      somfy.publishListeners();
      sendListeners(request);
    }
    else webServer.rejectMethod(request);
  }
  static void handleUnlinkListener(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      uint32_t address;
      char name[sizeof(somfy_listener_t::name)];
      if(!readListenerBody(request, address, name, sizeof(name))) return;
      // Removing an absent address answers normally, like /unlinkRepeater: it is not listened to.
      somfy.unlinkListener(address);
      somfy.publishListeners();
      sendListeners(request);
    }
    else webServer.rejectMethod(request);
  }

  static void handleUnlinkRemote(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      // We are updating an existing shade by removing a linked remote.
      if (asyncHasBody(request)) {
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if (obj.containsKey("shadeId")) {
            SomfyShade* shade = somfy.getShadeById(obj["shadeId"]);
            if (shade) {
              if (obj.containsKey("remoteAddress")) {
                shade->unlinkRemote(obj["remoteAddress"]);
              }
              else {
                webServer.sendError(request, 400, "Remote address not provided.");
                return;
              }
              JsonAsyncResponse resp;
              resp.beginResponse(request);
              resp.beginObject();
              shade->toJSON(resp);
              resp.endObject();
              resp.endResponse();
            }
            else {
              webServer.sendError(request, 500, "Shade Id not found.");
              return;
            }
          }
          else {
            webServer.sendError(request, 500, "No shade id was supplied.");
            return;
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No remote object supplied.");
        return;
      }
    }
    else webServer.rejectMethod(request);
  }

  static void handleLinkRemote(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      // We are updating an existing shade by adding a linked remote.
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Linking a remote");
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if (obj.containsKey("shadeId")) {
            SomfyShade* shade = somfy.getShadeById(obj["shadeId"]);
            if (shade) {
              if (!obj.containsKey("remoteAddress")) {
                webServer.sendError(request, 500, "Remote address not provided.");
                return;
              }
              int8_t code = obj.containsKey("rollingCode")
                ? shade->linkRemote(obj["remoteAddress"], obj["rollingCode"])
                : shade->linkRemote(obj["remoteAddress"]);
              if (code != 0) {
                // A 200 with the unchanged shade would make the wizard show "linked".
                char buf[80];
                snprintf(buf, sizeof(buf), "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":%d}", code);
                request->send(500, _encoding_json, buf);
                return;
              }
              JsonAsyncResponse resp;
              resp.beginResponse(request);
              resp.beginObject();
              shade->toJSON(resp);
              resp.endObject();
              resp.endResponse();
            }
            else {
              webServer.sendError(request, 500, "Shade Id not found.");
              return;
            }
          }
          else {
            webServer.sendError(request, 500, "No shade id was supplied.");
            return;
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No remote object supplied.");
        return;
      }
    }
    else webServer.rejectMethod(request);
  }

  // Validate before applying: transceiver_config_t::fromJSON rejects a pin silently (no error
  // channel), so the check is done here where we can still answer, and nothing is applied unless
  // all six pins are valid.
  static bool validateRadioPins(JsonObject& obj, String &err) {
    if(!obj.containsKey("config")) return true;
    JsonObject cfg = obj["config"];
    const transceiver_config_t &cur = somfy.transceiver.config;
    struct pin_slot_t { const char *key; const char *label; uint8_t current; radio_pin_role role; };
    const pin_slot_t slots[6] = {
      {"SCKPin",  "SCK",  cur.SCKPin,  radio_pin_role::spi_out},
      {"MOSIPin", "MOSI", cur.MOSIPin, radio_pin_role::spi_out},
      {"CSNPin",  "CSN",  cur.CSNPin,  radio_pin_role::spi_out},
      {"MISOPin", "MISO", cur.MISOPin, radio_pin_role::spi_in},
      {"RXPin",   "RX",   cur.RXPin,   radio_pin_role::spi_in},
      {"TXPin",   "TX",   cur.TXPin,   radio_pin_role::tx_bitbang}
    };
    // A missing key keeps the current value: validate the RESULTING state, not the delta.
    int val[6];
    for(uint8_t i = 0; i < 6; i++)
      val[i] = cfg.containsKey(slots[i].key) ? cfg[slots[i].key].as<int>() : (int)slots[i].current;

    // `extra` carries the case fields (line2, owner, ownerKey). `desc` stays in English: fallback
    // while no ERR_<code> key exists in the locale, and readable text for third-party clients. The
    // UI translates `code`.
    auto fail = [&err](const char *code, int pin, const char *line, const String &extra, const String &desc) {
      err = String("{\"status\":\"ERROR\",\"code\":\"") + code + "\",\"pin\":" + pin +
            ",\"line\":\"" + line + "\"" + extra + ",\"desc\":\"" + desc + "\"}";
      return false;
    };

    for(uint8_t i = 0; i < 6; i++) {
      const char *code = radioPinFault(val[i], slots[i].role);
      if(!code) continue;
      return fail(code, val[i], slots[i].label, "",
                  String("GPIO") + val[i] + " (" + slots[i].label + ") is " + radioPinFaultText(code) + ".");
    }
    // TX and RX may share a pin (common GDO0, see setGDO0() in SomfyRadioDriver). Any other
    // identical pair is an input error.
    for(uint8_t i = 0; i < 6; i++) {
      for(uint8_t j = i + 1; j < 6; j++) {
        if(val[i] != val[j]) continue;
        if(slots[i].role == radio_pin_role::tx_bitbang || slots[j].role == radio_pin_role::tx_bitbang) {
          if(strcmp(slots[i].label, "RX") == 0 || strcmp(slots[j].label, "RX") == 0) continue;
        }
        return fail("RADIO_PIN_DUPLICATED", val[i], slots[i].label,
                    String(",\"line2\":\"") + slots[j].label + "\"",
                    String("GPIO") + val[i] + " is assigned to both " + slots[i].label + " and " + slots[j].label + ".");
      }
    }
    // Pin used by ANOTHER function. The radio is excluded from the search: it is being reassigned
    // and would find itself as the owner.
    for(uint8_t i = 0; i < 6; i++) {
      const char *owner = nullptr;
      // A device has a user-entered NAME: sent escaped as-is in `owner`, the UI interpolates it.
      // Ethernet and the status LED are concepts: they go through ownerKey, which the UI translates.
      if(somfyPinInUse((int8_t)val[i], &owner, false))
        return fail("RADIO_PIN_IN_USE", val[i], slots[i].label,
                    String(",\"owner\":\"") + jsonEscape(owner ? owner : "another device") + "\"",
                    // desc is in the SAME JSON body: the name must be escaped here too.
                    String("GPIO") + val[i] + " (" + slots[i].label + ") is already used by "
                      + jsonEscape(owner ? owner : "another device") + ".");
      if((settings.connType == conn_types_t::ethernet || settings.connType == conn_types_t::ethernetpref)
         && settings.Ethernet.usesPin((uint8_t)val[i]))
        return fail("RADIO_PIN_IN_USE", val[i], slots[i].label,
                    ",\"ownerKey\":\"OWNER_ETHERNET\"",
                    String("GPIO") + val[i] + " (" + slots[i].label + ") is already used by the Ethernet interface.");
      if(statusLed.isEnabled() && statusLed.pin() == (int8_t)val[i])
        return fail("RADIO_PIN_IN_USE", val[i], slots[i].label,
                    ",\"ownerKey\":\"OWNER_LED\"",
                    String("GPIO") + val[i] + " (" + slots[i].label + ") is already used by the status LED.");
    }
    return true;
  }

  static void handleSaveRadio(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;

    StaticJsonDocument<512> doc;
    if (deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request))) { request->send(400, "text/plain", "J-Err"); return; }

    if (request->method() == AsyncHttp::POST || request->method() == AsyncHttp::PUT) {
      JsonObject obj = doc.as<JsonObject>();
      String err;
      if(!validateRadioPins(obj, err)) { request->send(400, _encoding_json, err); return; }
      somfy.transceiver.fromJSON(obj);
      somfy.transceiver.save();

      JsonAsyncResponse resp;
      resp.beginResponse(request);
      resp.beginObject();
      somfy.transceiver.toJSON(resp);
      resp.endObject();
      resp.endResponse();
    } else {
      request->send(405, _encoding_json, "{\"s\":\"ERR\"}");
    }
  }

  static void handleGetRadio(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    somfy.transceiver.toJSON(resp);
    resp.endObject();
    resp.endResponse();
  }

  static void handleSendRemoteCommand(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      somfy_frame_t frame;
      uint8_t repeats = 0;
      if (request->hasArg("address")) {
        frame.remoteAddress = atoi(request->arg("address").c_str());
        if (request->hasArg("encKey")) frame.encKey = atoi(request->arg("encKey").c_str());
        if (request->hasArg("command")) frame.cmd = translateSomfyCommand(request->arg("command"));
        if (request->hasArg("rcode")) frame.rollingCode = atoi(request->arg("rcode").c_str());
        if (request->hasArg("repeats")) repeats = atoi(request->arg("repeats").c_str());
      }
      else if (asyncHasBody(request)) {
        StaticJsonDocument<128> doc;
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          String scmd;
          jget(obj, "address", frame.remoteAddress);
          jget(obj, "command", scmd);
          jget(obj, "repeats", repeats);
          jget(obj, "rcode", frame.rollingCode);
          jget(obj, "encKey", frame.encKey);
          frame.cmd = translateSomfyCommand(scmd.c_str());
        }
      }
      if (frame.remoteAddress > 0 && frame.rollingCode > 0) {
        if (radioJobs.rawFrame(frame.remoteAddress, frame.cmd, frame.rollingCode, frame.encKey, repeats))
          request->send(200, _encoding_json, "{\"status\":\"SUCCESS\",\"desc\":\"Command Queued\"}");
        else
          webServer.sendError(request, 503, "Radio queue full.");
      }
      else
        webServer.sendError(request, 500, "No address or rolling code provided");
    }
    else {
      webServer.rejectMethod(request);
    }
  }

  static void handleBeginFrequencyScan(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    // Deferred to loopTask (see SomfyRadioDriver.h): calling beginFrequencyScan() here would run it
    // on async_tcp, truly in parallel with processFrequencyScan() on loopTask, on the same radio.
    somfy.transceiver.requestFrequencyScan(true);
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    somfy.transceiver.toJSON(resp);
    resp.endObject();
    resp.endResponse();
  }

  static void handleEndFrequencyScan(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    somfy.transceiver.requestFrequencyScan(false); // deferred, see handleBeginFrequencyScan
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    somfy.transceiver.toJSON(resp);
    resp.endObject();
    resp.endResponse();
  }

  void registerRoutes(AsyncWebServer &server) {
    server.on("/tiltCommand", AsyncHttp::ANY, handleTiltCommand, nullptr, asyncBodyHandler);
    server.on("/repeatCommand", AsyncHttp::ANY, handleRepeatCommand, nullptr, asyncBodyHandler);
    server.on("/shadeCommand", AsyncHttp::ANY, handleShadeCommand, nullptr, asyncBodyHandler);
    server.on("/groupCommand", AsyncHttp::ANY, handleGroupCommand, nullptr, asyncBodyHandler);
    server.on("/homeCommand", AsyncHttp::ANY, handleHomeCommand, nullptr, asyncBodyHandler);
    server.on("/setPositions", AsyncHttp::ANY, handleSetPositions, nullptr, asyncBodyHandler);
    server.on("/setSensor", AsyncHttp::ANY, handleSetSensor, nullptr, asyncBodyHandler);
    server.on("/setMyPosition", AsyncHttp::ANY, handleSetMyPosition, nullptr, asyncBodyHandler);
    server.on("/setFavorites", AsyncHttp::ANY, handleSetFavorites, nullptr, asyncBodyHandler);
    server.on("/setRollingCode", AsyncHttp::ANY, handleSetRollingCode, nullptr, asyncBodyHandler);
    server.on("/setPaired", AsyncHttp::ANY, handleSetPaired, nullptr, asyncBodyHandler);
    server.on("/unpairShade", AsyncHttp::ANY, handleUnpairShade, nullptr, asyncBodyHandler);
    server.on("/linkRepeater", AsyncHttp::ANY, handleLinkRepeater, nullptr, asyncBodyHandler);
    server.on("/unlinkRepeater", AsyncHttp::ANY, handleUnlinkRepeater, nullptr, asyncBodyHandler);
    server.on("/renameRepeater", AsyncHttp::ANY, handleRenameRepeater, nullptr, asyncBodyHandler);
    server.on("/renameRemote", AsyncHttp::ANY, handleRenameRemote, nullptr, asyncBodyHandler);
    server.on("/linkListener", AsyncHttp::ANY, handleLinkListener, nullptr, asyncBodyHandler);
    server.on("/renameListener", AsyncHttp::ANY, handleRenameListener, nullptr, asyncBodyHandler);
    server.on("/unlinkListener", AsyncHttp::ANY, handleUnlinkListener, nullptr, asyncBodyHandler);
    server.on("/unlinkRemote", AsyncHttp::ANY, handleUnlinkRemote, nullptr, asyncBodyHandler);
    server.on("/linkRemote", AsyncHttp::ANY, handleLinkRemote, nullptr, asyncBodyHandler);
    server.on("/saveRadio", AsyncHttp::ANY, handleSaveRadio, nullptr, asyncBodyHandler);
    server.on("/getRadio", AsyncHttp::ANY, handleGetRadio);
    server.on("/sendRemoteCommand", AsyncHttp::ANY, handleSendRemoteCommand, nullptr, asyncBodyHandler);
    server.on("/beginFrequencyScan", AsyncHttp::ANY, handleBeginFrequencyScan);
    server.on("/endFrequencyScan", AsyncHttp::ANY, handleEndFrequencyScan);
  }
}
