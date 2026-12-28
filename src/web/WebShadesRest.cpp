// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <memory>            // std::make_shared: state of the chunked /shades and /groups responses
#include "ConfigSettings.h"
#include "somfy/Somfy.h"
#include "Schedule.h"
#include "WResp.h"
#include "Web.h"
#include "WebCommon.h"
#include "WebChunkedJson.h"
#include "WebShadesRest.h"
#include "../JsonHelpers.h"

extern ConfigSettings settings;
extern SomfyShadeController somfy;
extern Web webServer;
extern ScheduleController schedule;

namespace WebShadesRest {

  void handleGetRooms(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::POST || method == AsyncHttp::GET) {
      JsonAsyncResponse resp;
      resp.beginResponse(request);
      resp.beginArray();
      somfy.toJSONRooms(resp);
      resp.endArray();
      resp.endResponse();
    }
    else {
      request->send(404, _encoding_text, _response_404);
      return;
    }
  }

  // --- Chunked serialization of /shades ---
  // See WebChunkedJson.h. Home Assistant polls this route: a buffered version would take the 16 KB
  // block on every poll, each time a chance to strand a small permanent allocation in the middle.
  // Flat response (an array of devices), hence a minimal state machine.
  enum shades_phase_t : uint8_t { SH_OPEN = 0, SH_ITEMS, SH_DONE };
  struct ShadesChunkState {
    ChunkedJsonEmitter em;
    uint8_t phase = SH_OPEN;
    uint8_t idx = 0;
    bool firstItem = true;
    // Decided when the request ARRIVES and frozen here: the chunked response spans several ACK
    // cycles and `request` cannot be read while it is sent.
    bool secrets = true;
    uint8_t shades[SOMFY_MAX_SHADES]; uint8_t nShades = 0;
  };

  static bool shadesProduceNext(ShadesChunkState *st) {
    switch(st->phase) {
      case SH_OPEN:
        st->em.emitRaw("[");
        st->phase = SH_ITEMS;
        return true;
      case SH_ITEMS:
        if(st->idx < st->nShades) {
          JsonFormatter *j = st->em.beginItem(!st->firstItem);
          j->beginObject();
          somfy.shades[st->shades[st->idx]].toJSON(*j, st->secrets);
          j->endObject();
          st->idx++; st->firstItem = false;
          break;
        }
        st->em.emitRaw("]");
        st->phase = SH_DONE;
        return true;
      default:
        return false;
    }
    // A truncated item is not sent (same guard as WebSystem.cpp). The response is FLAT, so there is
    // no place for the `truncated` flag of /controller: stop without closing the array. The document
    // becomes unparsable on purpose: for a home automation integration a silently shortened list is
    // worse than an error, since a missing device looks like a deleted one.
    if(!st->em.endItem()) {
      Serial.printf("[CHUNKED] /shades: item truncated (%u-byte buffer exceeded), response cut short\n",
        (unsigned)CHUNKED_ITEM_BUF);
      st->em.discardItem();
      st->phase = SH_DONE;
    }
    return true;
  }

  void handleGetShades(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::POST || method == AsyncHttp::GET) {
      if(webServer.refuseIfLowMemory(request)) return;
      auto st = std::make_shared<ShadesChunkState>();
      // Remote address and rolling code are only sent with CONFIG-level auth; the route itself
      // stays at level `false`. Otherwise "config only" mode, where checkAuth(request, false) passes
      // without a key, would give anyone on the LAN what is needed to forge an RTS frame.
      st->secrets = webServer.checkAuth(request, true);
      // Same sentinel filter as SomfyShadeController::toJSONShades.
      for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++)
        if(somfy.shades[i].getShadeId() != 255) st->shades[st->nShades++] = i;

      request->send(request->beginChunkedResponse(_encoding_json,
        [st](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
          size_t written = 0;
          while(written < maxLen) {
            if(st->em.pending()) {
              written += st->em.flush(buffer + written, maxLen - written);
              continue;
            }
            if(!shadesProduceNext(st.get())) {
              ConfigSettings::reportAsyncTcpStackLow("/shades (chunked serialization)");
              break;
            }
          }
          return written;
        }));
    }
    else {
      request->send(404, _encoding_text, _response_404);
      return;
    }
  }

  // --- Chunked serialization of /groups ---
  // A full group (~6.9 KB) does not fit in the item buffer (see WebChunkedJson.h): header, then one
  // device reference per item, like CTL_GROUPS in WebSystem.cpp. Buffered, this route triggered a
  // TASK_WDT reboot with many full groups.
  enum groups_phase_t : uint8_t { GR_OPEN = 0, GR_HEAD, GR_SHADES, GR_CLOSE, GR_END, GR_DONE };
  struct GroupsChunkState {
    ChunkedJsonEmitter em;
    uint8_t phase = GR_OPEN;
    uint8_t idx = 0;      // current group in groups[]
    uint8_t gshade = 0;   // current slot in linkedShades[]
    bool firstItem = true;
    bool firstShade = true;
    bool secrets = true;  // frozen on arrival, as for /shades
    uint8_t groups[SOMFY_MAX_GROUPS]; uint8_t nGroups = 0;
  };

  static bool groupsProduceNext(GroupsChunkState *st) {
    switch(st->phase) {
      case GR_OPEN:
        st->em.emitRaw("[");
        st->phase = st->nGroups ? GR_HEAD : GR_END;
        return true;
      case GR_HEAD: {
        SomfyGroup &group = somfy.groups[st->groups[st->idx]];
        JsonFormatter *j = st->em.beginItem(!st->firstItem);
        j->beginObject();
        group.toJSONHead(*j, st->secrets);
        // The group object and its array stay open until GR_CLOSE.
        st->em.appendRaw(",\"linkedShades\":[");
        st->phase = GR_SHADES; st->gshade = 0; st->firstShade = true;
        break;
      }
      case GR_SHADES: {
        SomfyGroup &group = somfy.groups[st->groups[st->idx]];
        if(st->gshade >= SOMFY_MAX_GROUPED_SHADES) { st->phase = GR_CLOSE; return true; }
        // Empty or orphan slot: nothing to emit, return without going through endItem().
        uint8_t shadeId = group.linkedShades[st->gshade++];
        SomfyShade *shade = (shadeId > 0 && shadeId < 255) ? somfy.getShadeById(shadeId) : nullptr;
        if(!shade) return true;
        JsonFormatter *j = st->em.beginItem(!st->firstShade);
        j->beginObject();
        shade->toJSONRef(*j, st->secrets);
        j->endObject();
        st->firstShade = false;
        break;
      }
      case GR_CLOSE:
        st->em.emitRaw("]}");
        st->idx++; st->firstItem = false;
        st->phase = (st->idx < st->nGroups) ? GR_HEAD : GR_END;
        return true;
      case GR_END:
        st->em.emitRaw("]");
        st->phase = GR_DONE;
        return true;
      default:
        return false;
    }
    // Same guard as /shades: a truncated item is not sent and the response stops there.
    if(!st->em.endItem()) {
      Serial.printf("[CHUNKED] /groups: item truncated (%u-byte buffer exceeded), response cut short\n",
        (unsigned)CHUNKED_ITEM_BUF);
      st->em.discardItem();
      st->phase = GR_DONE;
    }
    return true;
  }

  void handleGetGroups(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::POST || method == AsyncHttp::GET) {
      if(webServer.refuseIfLowMemory(request)) return;
      auto st = std::make_shared<GroupsChunkState>();
      st->secrets = webServer.checkAuth(request, true); // see /shades
      for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++)
        if(somfy.groups[i].getGroupId() != 255) st->groups[st->nGroups++] = i;

      request->send(request->beginChunkedResponse(_encoding_json,
        [st](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
          size_t written = 0;
          while(written < maxLen) {
            if(st->em.pending()) {
              written += st->em.flush(buffer + written, maxLen - written);
              continue;
            }
            if(!groupsProduceNext(st.get())) {
              ConfigSettings::reportAsyncTcpStackLow("/groups (chunked serialization)");
              break;
            }
          }
          return written;
        }));
    }
    else {
      request->send(404, _encoding_text, _response_404);
      return;
    }
  }

  void handleGetSchedules(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::POST || method == AsyncHttp::GET) {
      JsonAsyncResponse resp;
      resp.beginResponse(request);
      resp.beginArray();
      schedule.toJSONSchedules(resp);
      resp.endArray();
      resp.endResponse();
    }
    else {
      request->send(404, _encoding_text, _response_404);
      return;
    }
  }

  void handleSchedule(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    if (request->method() == AsyncHttp::GET) {
      if (request->hasArg("scheduleId")) {
        int scheduleId = atoi(request->arg("scheduleId").c_str());
        schedule.lock();
        ScheduleRule* rule = schedule.getScheduleById(scheduleId);
        if (rule) {
          JsonAsyncResponse resp;
          resp.beginResponse(request);
          resp.beginObject();
          schedule.toJSONSchedule(resp, *rule);
          resp.endObject();
          resp.endResponse();
          schedule.unlock();
        }
        else {
          schedule.unlock();
          webServer.sendError(request, 500, "Schedule Id not found.");
        }
      }
      else {
        webServer.sendError(request, 500, "You must supply a valid schedule id.");
      }
    }
    else {
      webServer.rejectMethod(request);
      return;
    }
  }

  void handleRoom(AsyncWebServerRequest *request) {
    WebRequestMethodComposite method = request->method();
    if(method == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, method != AsyncHttp::GET)) return;
    if (method == AsyncHttp::GET) {
      if (request->hasArg("roomId")) {
        int roomId = atoi(request->arg("roomId").c_str());
        SomfyRoom* room = somfy.getRoomById(roomId);
        if (room) {
          JsonAsyncResponse resp;
          resp.beginResponse(request);
          resp.beginObject();
          room->toJSON(resp);
          resp.endObject();
          resp.endResponse();
        }
        else {
          webServer.sendError(request, 500, "Room Id not found.");
          return;
        }
      }
      else {
        webServer.sendError(request, 500, "You must supply a valid room id.");
      }
    }
    else if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Updating a room");
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if (obj.containsKey("roomId")) {
            SomfyRoom* room = somfy.getRoomById(obj["roomId"]);
            if (room) {
              // SomfyRoom::fromJSON returns a BOOL (true = accepted), unlike the int8_t error codes
              // of SomfyShade/SomfyGroup::fromJSON.
              if(room->fromJSON(obj)) {
                room->save();
                JsonAsyncResponse resp;
                resp.beginResponse(request);
                resp.beginObject();
                room->toJSON(resp);
                resp.endObject();
                resp.endResponse();
              }
              else {
                request->send(500, _encoding_json, "{\"status\":\"DATA\",\"desc\":\"Data Error.\"}");
              }
            }
            else {
              webServer.sendError(request, 500, "Room Id not found.");
              return;
            }
          }
          else {
            webServer.sendError(request, 500, "No room id was supplied.");
            return;
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No room object supplied.");
        return;
      }
    }
    else
      webServer.rejectMethod(request);
  }

  void handleShade(AsyncWebServerRequest *request) {
    WebRequestMethodComposite method = request->method();
    if(method == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, method != AsyncHttp::GET)) return;
    if (method == AsyncHttp::GET) {
      if (request->hasArg("shadeId")) {
        int shadeId = atoi(request->arg("shadeId").c_str());
        SomfyShade* shade = somfy.getShadeById(shadeId);
        if (shade) {
          JsonAsyncResponse resp;
          resp.beginResponse(request);
          resp.beginObject();
          shade->toJSON(resp, webServer.checkAuth(request, true));
          resp.endObject();
          resp.endResponse();
        }
        else {
          webServer.sendError(request, 500, "Shade Id not found.");
          return;
        }
      }
      else {
        webServer.sendError(request, 500, "You must supply a valid shade id.");
      }
    }
    else if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Updating a shade");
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
              // int8_t: SomfyShade::fromJSON error codes are NEGATIVE and are sent as "code":%d.
              int8_t err = shade->fromJSON(obj);
              if(err == 0) {
                shade->save();
                JsonAsyncResponse resp;
                resp.beginResponse(request);
                resp.beginObject();
                shade->toJSON(resp);
                resp.endObject();
                resp.endResponse();
              }
              else {
                snprintf(g_content, sizeof(g_content), "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":%d}", err);
                request->send(500, _encoding_json, g_content);
              }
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
        webServer.sendError(request, 500, "No shade object supplied.");
        return;
      }
    }
    else
      webServer.rejectMethod(request);
  }

  void handleGroup(AsyncWebServerRequest *request) {
    WebRequestMethodComposite method = request->method();
    if(method == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, method != AsyncHttp::GET)) return;
    if (method == AsyncHttp::GET) {
      if (request->hasArg("groupId")) {
        int groupId = atoi(request->arg("groupId").c_str());
        SomfyGroup* group = somfy.getGroupById(groupId);
        if (group) {
          JsonAsyncResponse resp;
          resp.beginResponse(request);
          resp.beginObject();
          group->toJSON(resp, webServer.checkAuth(request, true));
          resp.endObject();
          resp.endResponse();
        }
        else {
          webServer.sendError(request, 500, "Group Id not found.");
          return;
        }
      }
      else {
        webServer.sendError(request, 500, "You must supply a valid shade id.");
      }
    }
    else if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Updating a group");
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if (obj.containsKey("groupId")) {
            SomfyGroup* group = somfy.getGroupById(obj["groupId"]);
            if (group) {
              int8_t err = group->fromJSON(obj);
              if(err == 0) {
                group->save();
                JsonAsyncResponse resp;
                resp.beginResponse(request);
                resp.beginObject();
                group->toJSON(resp);
                resp.endObject();
                resp.endResponse();
              }
              else {
                snprintf(g_content, sizeof(g_content), "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":%d}", err);
                request->send(500, _encoding_json, g_content);
              }
            }
            else {
              webServer.sendError(request, 500, "Group Id not found.");
              return;
            }
          }
          else {
            webServer.sendError(request, 500, "No group id was supplied.");
            return;
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No group object supplied.");
        return;
      }
    }
    else
      webServer.rejectMethod(request);
  }

  static void handleGetNextRoom(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    resp.addElem("roomId", somfy.getNextRoomId());
    resp.endObject();
    resp.endResponse();
  }

  static void handleGetNextShade(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    uint8_t shadeId = somfy.getNextShadeId();
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    resp.addElem("shadeId", shadeId);
    resp.addElem("remoteAddress", (uint32_t)somfy.getNextRemoteAddress(shadeId));
    resp.addElem("bitLength", somfy.transceiver.config.type);
    resp.addElem("stepSize", (uint8_t)100);
    resp.addElem("proto", static_cast<uint8_t>(somfy.transceiver.config.proto));
    resp.endObject();
    resp.endResponse();
  }

  static void handleGetNextGroup(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    uint8_t groupId = somfy.getNextGroupId();
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    resp.addElem("groupId", groupId);
    resp.addElem("remoteAddress", (uint32_t)somfy.getNextRemoteAddress(groupId));
    resp.addElem("bitLength", somfy.transceiver.config.type);
    resp.addElem("proto", static_cast<uint8_t>(somfy.transceiver.config.proto));
    resp.endObject();
    resp.endResponse();
  }

  static void handleGetNextSchedule(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    JsonAsyncResponse resp;
    resp.beginResponse(request);
    resp.beginObject();
    resp.addElem("id", schedule.getNextScheduleId());
    resp.endObject();
    resp.endResponse();
  }

  static void handleAddRoom(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    SomfyRoom * room = nullptr;
    if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
      DBG_PRINTLN("Adding a room");
      DynamicJsonDocument doc(512);
      DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
      if (err) {
        webServer.handleDeserializationError(request, err);
        return;
      }
      else {
        JsonObject obj = doc.as<JsonObject>();
        DBG_PRINTLN("Counting rooms");
        if (somfy.getNextRoomId() == 0) {
          webServer.sendError(request, 500, "Maximum number of rooms reached.", "ROOM_LIMIT_REACHED");
          return;
        }
        else {
          DBG_PRINTLN("Adding room");
          room = somfy.addRoom(obj);
          if (!room) {
            webServer.sendError(request, 500, "Error adding room.");
            return;
          }
        }
      }
    }
    if (room) {
      JsonAsyncResponse resp;
      resp.beginResponse(request);
      resp.beginObject();
      room->toJSON(resp);
      resp.endObject();
      resp.endResponse();
    }
    else {
      webServer.sendError(request, 500, "Error saving Somfy Room.");
    }
  }

  static void handleAddShade(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    SomfyShade* shade = nullptr;
    if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
      DBG_PRINTLN("Adding a shade");
      DynamicJsonDocument doc(1024);
      DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
      if (err) {
        webServer.handleDeserializationError(request, err);
        return;
      }
      else {
        JsonObject obj = doc.as<JsonObject>();
        DBG_PRINTLN("Counting shades");
        if (somfy.getNextShadeId() == 255) {
          webServer.sendError(request, 500, "Maximum number of shades reached.", "DEVICE_LIMIT_REACHED");
          return;
        }
        else {
          DBG_PRINTLN("Adding shade");
          int8_t derr = 0;
          shade = somfy.addShade(obj, derr);
          if (!shade) {
            // DATA error: same shape as handleSaveShade, so the code reaches the client.
            if (derr != 0) {
              snprintf(g_content, sizeof(g_content), "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":%d}", derr);
              request->send(500, _encoding_json, g_content);
            }
            else
              webServer.sendError(request, 500, "Error adding shade.");
            return;
          }
        }
      }
    }
    if (shade) {
      JsonAsyncResponse resp;
      resp.beginResponse(request);
      resp.beginObject();
      shade->toJSON(resp);
      resp.endObject();
      resp.endResponse();
    }
    else {
      webServer.sendError(request, 500, "Error saving Somfy Shade.");
    }
  }

  static void handleAddGroup(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    SomfyGroup * group = nullptr;
    if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
      DBG_PRINTLN("Adding a group");
      DynamicJsonDocument doc(1024);
      DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
      if (err) {
        webServer.handleDeserializationError(request, err);
        return;
      }
      else {
        JsonObject obj = doc.as<JsonObject>();
        DBG_PRINTLN("Counting shades");
        if (somfy.getNextGroupId() == 255) {
          webServer.sendError(request, 500, "Maximum number of groups reached.", "GROUP_LIMIT_REACHED");
          return;
        }
        else {
          DBG_PRINTLN("Adding group");
          int8_t derr = 0;
          group = somfy.addGroup(obj, derr);
          if (!group) {
            if (derr != 0) {
              snprintf(g_content, sizeof(g_content), "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":%d}", derr);
              request->send(500, _encoding_json, g_content);
            }
            else
              webServer.sendError(request, 500, "Error adding group.");
            return;
          }
        }
      }
    }
    if (group) {
      JsonAsyncResponse resp;
      resp.beginResponse(request);
      resp.beginObject();
      group->toJSON(resp);
      resp.endObject();
      resp.endResponse();
    }
    else {
      webServer.sendError(request, 500, "Error saving Somfy Group.");
    }
  }

  static void handleAddSchedule(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    ScheduleRule *rule = nullptr;
    if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
      DBG_PRINTLN("Adding a schedule");
      DynamicJsonDocument doc(512);
      DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
      if (err) {
        webServer.handleDeserializationError(request, err);
        return;
      }
      else {
        JsonObject obj = doc.as<JsonObject>();
        if (schedule.getNextScheduleId() == 255) {
          webServer.sendError(request, 500, "Maximum number of schedules reached.", "SCHEDULE_LIMIT_REACHED");
          return;
        }
        else {
          rule = schedule.addSchedule(obj);
          if (!rule) {
            webServer.sendError(request, 500, "Error adding schedule. Check the target shade/group id and value ranges.");
            return;
          }
        }
      }
    }
    if (rule) {
      JsonAsyncResponse resp;
      resp.beginResponse(request);
      resp.beginObject();
      rule->toJSON(resp);
      resp.endObject();
      resp.endResponse();
    }
    else {
      webServer.sendError(request, 500, "Error saving Schedule.");
    }
  }

  static void handleGroupOptions(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::GET || method == AsyncHttp::POST) {
      if (request->hasArg("groupId")) {
        int groupId = atoi(request->arg("groupId").c_str());
        SomfyGroup* group = somfy.getGroupById(groupId);
        if (group) {
          JsonAsyncResponse resp;
          resp.beginResponse(request);
          resp.beginObject();
          group->toJSON(resp);
          resp.beginArray("availShades");
          for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
            SomfyShade *shade = &somfy.shades[i];
            if(shade->getShadeId() != 255) {
              bool isLinked = false;
              for(uint8_t j = 0; j < SOMFY_MAX_GROUPED_SHADES; j++) {
                if(group->linkedShades[j] == shade->getShadeId()) {
                  isLinked = true;
                  break;
                }
              }
              if(!isLinked) {
                resp.beginObject();
                shade->toJSONRef(resp);
                resp.endObject();
              }
            }
          }
          resp.endArray();
          resp.endObject();
          resp.endResponse();
        }
        else {
          webServer.sendError(request, 500, "Group Id not found.");
          return;
        }
      }
      else {
        webServer.sendError(request, 500, "You must supply a valid group id.");
      }
    }
  }

  static void handleSaveRoom(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Updating a room");
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if (obj.containsKey("roomId")) {
            SomfyRoom* room = somfy.getRoomById(obj["roomId"]);
            if (room) {
              room->fromJSON(obj);
              room->save();
              JsonAsyncResponse resp;
              resp.beginResponse(request);
              resp.beginObject();
              room->toJSON(resp);
              resp.endObject();
              resp.endResponse();
            }
            else {
              webServer.sendError(request, 500, "Room Id not found.");
              return;
            }
          }
          else {
            webServer.sendError(request, 500, "No room id was supplied.");
            return;
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No room object supplied.");
        return;
      }
    }
  }

  static void handleSaveShade(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Updating a shade");
        DynamicJsonDocument doc(1024);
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
              int8_t err = shade->fromJSON(obj);
              if(err == 0) {
                shade->save();
                JsonAsyncResponse resp;
                resp.beginResponse(request);
                resp.beginObject();
                shade->toJSON(resp);
                resp.endObject();
                resp.endResponse();
              }
              else {
                snprintf(g_content, sizeof(g_content), "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":%d}", err);
                request->send(500, _encoding_json, g_content);
              }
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
        webServer.sendError(request, 500, "No shade object supplied.");
        return;
      }
    }
  }

  static void handleSaveGroup(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Updating a group");
        DynamicJsonDocument doc(1024);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if (obj.containsKey("groupId")) {
            SomfyGroup* group = somfy.getGroupById(obj["groupId"]);
            if (group) {
              int8_t err = group->fromJSON(obj);
              if(err == 0) {
                group->save();
                if(obj.containsKey("linkedShades")) group->emitState();
                JsonAsyncResponse resp;
                resp.beginResponse(request);
                resp.beginObject();
                group->toJSON(resp);
                resp.endObject();
                resp.endResponse();
              }
              else {
                snprintf(g_content, sizeof(g_content), "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":%d}", err);
                request->send(500, _encoding_json, g_content);
              }
            }
            else {
              webServer.sendError(request, 500, "Group Id not found.");
              return;
            }
          }
          else {
            webServer.sendError(request, 500, "No group id was supplied.");
            return;
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No group object supplied.");
        return;
      }
    }
  }

  void handleSaveSchedule(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Updating a schedule");
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if (obj.containsKey("id")) {
            // Locked while reading, mutating AND committing the ScheduleRule: otherwise
            // checkSchedules()/checkVerifications() (loopTask, every ~5-30 s) could read the rule
            // halfway through fromJSON() (e.g. timeRef written, sunOffset not yet).
            schedule.lock();
            ScheduleRule *rule = schedule.getScheduleById(obj["id"]);
            if (rule) {
              int8_t err = rule->fromJSON(obj);
              if(err == 0) {
                schedule.isDirty = true;
                schedule.markMqttDirty(rule->getId());
                schedule.commit();
                JsonAsyncResponse resp;
                resp.beginResponse(request);
                resp.beginObject();
                rule->toJSON(resp);
                resp.endObject();
                resp.endResponse();
                schedule.unlock();
              }
              else {
                schedule.unlock();
                snprintf(g_content, sizeof(g_content), "{\"status\":\"DATA\",\"desc\":\"Data Error.\", \"code\":%d}", err);
                request->send(500, _encoding_json, g_content);
              }
            }
            else {
              schedule.unlock();
              webServer.sendError(request, 500, "Schedule Id not found.");
            }
          }
          else {
            webServer.sendError(request, 500, "No schedule id was supplied.");
            return;
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No schedule object supplied.");
        return;
      }
    }
  }

  static void handleLinkToGroup(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Linking a shade to a group");
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          uint8_t shadeId = obj.containsKey("shadeId") ? obj["shadeId"] : 0;
          uint8_t groupId = obj.containsKey("groupId") ? obj["groupId"] : 0;
          if(groupId == 0) {
            webServer.sendError(request, 500, "Group id not provided.");
            return;
          }
          if(shadeId == 0) {
            webServer.sendError(request, 500, "Shade id not provided.");
            return;
          }
          SomfyGroup * group = somfy.getGroupById(groupId);
          if(!group) {
            webServer.sendError(request, 500, "Group id not found.");
            return;
          }
          SomfyShade * shade = somfy.getShadeById(shadeId);
          if(!shade) {
            webServer.sendError(request, 500, "Shade id not found.");
            return;
          }
          // On a free group, `paired` says that the motor has learnt the group address.
          if(obj["paired"] | false) {
            if(shade->isDryContact() || shade->isToggle()) {
              webServer.sendError(request, 500, "This device cannot be paired with a group.");
              return;
            }
            group->pairShade(shadeId);
          }
          else group->linkShade(shadeId);
          JsonAsyncResponse resp;
          resp.beginResponse(request);
          resp.beginObject();
          group->toJSON(resp);
          resp.endObject();
          resp.endResponse();
        }
      }
      else {
        webServer.sendError(request, 500, "No linking object supplied.");
        return;
      }
    }
  }

  static void handleUnlinkFromGroup(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    if (method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (asyncHasBody(request)) {
        DBG_PRINTLN("Unlinking a shade from a group");
        DynamicJsonDocument doc(512);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          uint8_t shadeId = obj.containsKey("shadeId") ? obj["shadeId"] : 0;
          uint8_t groupId = obj.containsKey("groupId") ? obj["groupId"] : 0;
          if(groupId == 0) {
            webServer.sendError(request, 500, "Group id not provided.");
            return;
          }
          if(shadeId == 0) {
            webServer.sendError(request, 500, "Shade id not provided.");
            return;
          }
          SomfyGroup * group = somfy.getGroupById(groupId);
          if(!group) {
            webServer.sendError(request, 500, "Group id not found.");
            return;
          }
          SomfyShade * shade = somfy.getShadeById(shadeId);
          if(!shade) {
            webServer.sendError(request, 500, "Shade id not found.");
            return;
          }
          group->unlinkShade(shadeId);
          JsonAsyncResponse resp;
          resp.beginResponse(request);
          resp.beginObject();
          group->toJSON(resp);
          resp.endObject();
          resp.endResponse();
        }
      }
      else {
        webServer.sendError(request, 500, "No unlinking object supplied.");
        return;
      }
    }
  }

  static void handleDeleteRoom(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    uint8_t roomId = 0;
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (request->hasArg("roomId")) {
        roomId = atoi(request->arg("roomId").c_str());
      }
      else if (asyncHasBody(request)) {
        DBG_PRINTLN("Deleting a Room");
        DynamicJsonDocument doc(256);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if(!jget(obj, "roomId", roomId))
           {
            webServer.sendError(request, 500, "No room id was supplied.");
            return;
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No room object supplied.");
        return;
      }
    }
    SomfyRoom* room = somfy.getRoomById(roomId);
    if (!room) webServer.sendError(request, 500, "Room with the specified id not found.");
    else {
      somfy.deleteRoom(roomId);
      request->send(200, _encoding_json, "{\"status\":\"SUCCESS\",\"desc\":\"Room deleted.\"}");
    }
  }

  static void handleDeleteShade(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    uint8_t shadeId = 255;
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (request->hasArg("shadeId")) {
        shadeId = atoi(request->arg("shadeId").c_str());
      }
      else if (asyncHasBody(request)) {
        DBG_PRINTLN("Deleting a shade");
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
        }
      }
      else {
        webServer.sendError(request, 500, "No shade object supplied.");
        return;
      }
    }
    SomfyShade* shade = somfy.getShadeById(shadeId);
    if (!shade) webServer.sendError(request, 500, "Shade with the specified id not found.");
    else if(shade->isInGroup()) {
      webServer.sendError(request, 400, "This shade is a member of a group and cannot be deleted.", "DEVICE_IN_GROUP");
    }
    else {
      somfy.deleteShade(shadeId);
      request->send(200, _encoding_json, "{\"status\":\"SUCCESS\",\"desc\":\"Shade deleted.\"}");
    }
  }

  static void handleDeleteGroup(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    uint8_t groupId = 255;
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (request->hasArg("groupId")) {
        groupId = atoi(request->arg("groupId").c_str());
      }
      else if (asyncHasBody(request)) {
        DBG_PRINTLN("Deleting a group");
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
        }
      }
      else {
        webServer.sendError(request, 500, "No group object supplied.");
        return;
      }
    }
    SomfyGroup * group = somfy.getGroupById(groupId);
    if (!group) webServer.sendError(request, 500, "Group with the specified id not found.");
    else {
      somfy.deleteGroup(groupId);
      request->send(200, _encoding_json, "{\"status\":\"SUCCESS\",\"desc\":\"Group deleted.\"}");
    }
  }

  static void handleDeleteSchedule(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    WebRequestMethodComposite method = request->method();
    uint8_t scheduleId = 255;
    if (method == AsyncHttp::GET || method == AsyncHttp::PUT || method == AsyncHttp::POST) {
      if (request->hasArg("scheduleId")) {
        scheduleId = atoi(request->arg("scheduleId").c_str());
      }
      else if (asyncHasBody(request)) {
        DBG_PRINTLN("Deleting a schedule");
        DynamicJsonDocument doc(256);
        DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
        if (err) {
          webServer.handleDeserializationError(request, err);
          return;
        }
        else {
          JsonObject obj = doc.as<JsonObject>();
          if(!jget(obj, "id", scheduleId))
           {
            webServer.sendError(request, 500, "No schedule id was supplied.");
            return;
          }
        }
      }
      else {
        webServer.sendError(request, 500, "No schedule object supplied.");
        return;
      }
    }
    if (!schedule.getScheduleById(scheduleId)) webServer.sendError(request, 500, "Schedule with the specified id not found.");
    else {
      schedule.deleteSchedule(scheduleId);
      request->send(200, _encoding_json, "{\"status\":\"SUCCESS\",\"desc\":\"Schedule deleted.\"}");
    }
  }

  static void handleRoomSortOrder(AsyncWebServerRequest *request) {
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
      JsonArray arr = doc.as<JsonArray>();
      WebRequestMethodComposite method = request->method();
      if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
        uint8_t order = 0;
        for(JsonVariant v : arr) {
          uint8_t roomId = v.as<uint8_t>();
          if (roomId != 0) {
            SomfyRoom *room = somfy.getRoomById(roomId);
            if(room) room->sortOrder = order++;
          }
        }
        // SomfyShadeController::loop() only writes shades.cfg when isDirty is set.
        somfy.isDirty = true;
        request->send(200, "application/json", "{\"status\":\"OK\",\"desc\":\"Successfully set room order\"}");
      }
      else {
        webServer.sendError(request, 405, "Invalid HTTP Method: ");
      }
    }
  }

  static void handleShadeSortOrder(AsyncWebServerRequest *request) {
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
      JsonArray arr = doc.as<JsonArray>();
      WebRequestMethodComposite method = request->method();
      if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
        uint8_t order = 0;
        for(JsonVariant v : arr) {
          uint8_t shadeId = v.as<uint8_t>();
          if (shadeId != 255) {
            SomfyShade *shade = somfy.getShadeById(shadeId);
            if(shade) shade->sortOrder = order++;
          }
        }
        somfy.isDirty = true;   // see handleRoomSortOrder
        request->send(200, "application/json", "{\"status\":\"OK\",\"desc\":\"Successfully set shade order\"}");
      }
      else {
        webServer.sendError(request, 405, "Invalid HTTP Method: ");
      }
    }
  }

  static void handleGroupSortOrder(AsyncWebServerRequest *request) {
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
      JsonArray arr = doc.as<JsonArray>();
      WebRequestMethodComposite method = request->method();
      if (method == AsyncHttp::POST || method == AsyncHttp::PUT) {
        uint8_t order = 0;
        for(JsonVariant v : arr) {
          uint8_t groupId = v.as<uint8_t>();
          if (groupId != 255) {
            SomfyGroup *group = somfy.getGroupById(groupId);
            if(group) group->sortOrder = order++;
          }
        }
        somfy.isDirty = true;   // see handleRoomSortOrder
        request->send(200, "application/json", "{\"status\":\"OK\",\"desc\":\"Successfully set group order\"}");
      }
      else {
        webServer.sendError(request, 405, "Invalid HTTP Method: ");
      }
    }
  }

  void registerRoutes(AsyncWebServer &server) {
    server.on("/rooms", AsyncHttp::ANY, handleGetRooms);
    server.on("/shades", AsyncHttp::ANY, handleGetShades);
    server.on("/groups", AsyncHttp::ANY, handleGetGroups);
    server.on("/schedules", AsyncHttp::ANY, handleGetSchedules);
    server.on("/room", AsyncHttp::ANY, handleRoom, nullptr, asyncBodyHandler);
    server.on("/shade", AsyncHttp::ANY, handleShade, nullptr, asyncBodyHandler);
    server.on("/group", AsyncHttp::ANY, handleGroup, nullptr, asyncBodyHandler);
    server.on("/schedule", AsyncHttp::ANY, handleSchedule);
    server.on("/getNextRoom", AsyncHttp::ANY, handleGetNextRoom);
    server.on("/getNextShade", AsyncHttp::ANY, handleGetNextShade);
    server.on("/getNextGroup", AsyncHttp::ANY, handleGetNextGroup);
    server.on("/getNextSchedule", AsyncHttp::ANY, handleGetNextSchedule);
    server.on("/addRoom", AsyncHttp::ANY, handleAddRoom, nullptr, asyncBodyHandler);
    server.on("/addShade", AsyncHttp::ANY, handleAddShade, nullptr, asyncBodyHandler);
    server.on("/addGroup", AsyncHttp::ANY, handleAddGroup, nullptr, asyncBodyHandler);
    server.on("/addSchedule", AsyncHttp::ANY, handleAddSchedule, nullptr, asyncBodyHandler);
    server.on("/groupOptions", AsyncHttp::ANY, handleGroupOptions);
    server.on("/saveRoom", AsyncHttp::ANY, handleSaveRoom, nullptr, asyncBodyHandler);
    server.on("/saveShade", AsyncHttp::ANY, handleSaveShade, nullptr, asyncBodyHandler);
    server.on("/saveGroup", AsyncHttp::ANY, handleSaveGroup, nullptr, asyncBodyHandler);
    server.on("/saveSchedule", AsyncHttp::ANY, handleSaveSchedule, nullptr, asyncBodyHandler);
    server.on("/linkToGroup", AsyncHttp::ANY, handleLinkToGroup, nullptr, asyncBodyHandler);
    server.on("/unlinkFromGroup", AsyncHttp::ANY, handleUnlinkFromGroup, nullptr, asyncBodyHandler);
    server.on("/deleteRoom", AsyncHttp::ANY, handleDeleteRoom, nullptr, asyncBodyHandler);
    server.on("/deleteShade", AsyncHttp::ANY, handleDeleteShade, nullptr, asyncBodyHandler);
    server.on("/deleteGroup", AsyncHttp::ANY, handleDeleteGroup, nullptr, asyncBodyHandler);
    server.on("/deleteSchedule", AsyncHttp::ANY, handleDeleteSchedule, nullptr, asyncBodyHandler);
    server.on("/roomSortOrder", AsyncHttp::ANY, handleRoomSortOrder, nullptr, asyncBodyHandler);
    server.on("/shadeSortOrder", AsyncHttp::ANY, handleShadeSortOrder, nullptr, asyncBodyHandler);
    server.on("/groupSortOrder", AsyncHttp::ANY, handleGroupSortOrder, nullptr, asyncBodyHandler);
  }
}
