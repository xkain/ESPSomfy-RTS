// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <memory>
#include "ConfigSettings.h"
#include "Scene.h"
#include "Schedule.h"
#include "somfy/RadioJobs.h"
#include "WResp.h"
#include "Web.h"
#include "WebCommon.h"
#include "WebChunkedJson.h"
#include "WebScenes.h"
#include "Sockets.h"
#include "../JsonHelpers.h"

extern ConfigSettings settings;
extern Web webServer;
extern SceneController scenes;
extern ScheduleController schedule;
extern SocketEmitter sockEmit;

namespace WebScenes {

  enum scenes_phase_t : uint8_t { SC_OPEN = 0, SC_ITEMS, SC_DONE };
  struct ScenesChunkState {
    ChunkedJsonEmitter em;
    uint8_t phase = SC_OPEN;
    uint8_t idx = 0;
    bool firstItem = true;
    uint8_t slots[SOMFY_MAX_SCENES]; uint8_t n = 0;
  };

  static bool scenesProduceNext(ScenesChunkState *st) {
    switch(st->phase) {
      case SC_OPEN:
        st->em.emitRaw("[");
        st->phase = SC_ITEMS;
        return true;
      case SC_ITEMS: {
        if(st->idx >= st->n) {
          st->em.emitRaw("]");
          st->phase = SC_DONE;
          return true;
        }
        scenes.lock();
        SomfyScene &scene = scenes.scenes[st->slots[st->idx++]];
        if(scene.getId() == 255) { scenes.unlock(); return true; }
        JsonFormatter *j = st->em.beginItem(!st->firstItem);
        j->beginObject();
        scene.toJSON(*j);
        j->endObject();
        scenes.unlock();
        st->firstItem = false;
        break;
      }
      default:
        return false;
    }
    if(!st->em.endItem()) {
      Serial.printf("[CHUNKED] /scenes: item truncated (%u-byte buffer exceeded), response cut short\n",
        (unsigned)CHUNKED_ITEM_BUF);
      st->em.discardItem();
      st->phase = SC_DONE;
    }
    return true;
  }

  void handleGetScenes(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    if(method != AsyncHttp::POST && method != AsyncHttp::GET) { request->send(404, _encoding_text, _response_404); return; }
    if(webServer.refuseIfLowMemory(request)) return;
    auto st = std::make_shared<ScenesChunkState>();
    scenes.lock();
    for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++)
      if(scenes.scenes[i].getId() != 255) st->slots[st->n++] = i;
    scenes.unlock();
    request->send(request->beginChunkedResponse(_encoding_json,
      [st](uint8_t *buffer, size_t maxLen, size_t index) -> size_t {
        size_t written = 0;
        while(written < maxLen) {
          if(st->em.pending()) {
            written += st->em.flush(buffer + written, maxLen - written);
            continue;
          }
          if(!scenesProduceNext(st.get())) {
            ConfigSettings::reportAsyncTcpStackLow("/scenes (chunked serialization)");
            break;
          }
        }
        return written;
      }));
  }

  static void sendScene(AsyncWebServerRequest *request, SomfyScene *scene) {
    JsonAsyncResponse resp;
    resp.beginResponse(request, 2048);
    resp.beginObject();
    scene->toJSON(resp);
    resp.endObject();
    resp.endResponse();
  }

  static void emitSceneState(SomfyScene *scene) {
    JsonSockEvent *json = sockEmit.beginEmit("sceneState");
    json->beginObject();
    json->addElem("sceneId", scene->getId());
    json->addElem("name", scene->name);
    json->addElem("roomId", scene->roomId);
    json->endObject();
    sockEmit.endEmit();
  }

  static uint8_t sceneIdOf(AsyncWebServerRequest *request) {
    if(request->hasArg("sceneId")) return (uint8_t)atoi(request->arg("sceneId").c_str());
    if(!asyncHasBody(request)) return 255;
    DynamicJsonDocument doc(256);
    if(deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request))) return 255;
    JsonObject obj = doc.as<JsonObject>();
    uint8_t id = 255;
    jget(obj, "id", id);
    return id;
  }

  void handleScene(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    if(request->method() != AsyncHttp::GET) { webServer.rejectMethod(request); return; }
    uint8_t id = request->hasArg("sceneId") ? (uint8_t)atoi(request->arg("sceneId").c_str()) : 255;
    scenes.lock();
    SomfyScene *scene = scenes.getSceneById(id);
    if(scene) sendScene(request, scene);
    scenes.unlock();
    if(!scene) webServer.sendError(request, 404, "Scene not found.");
  }

  static void handleAddScene(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    if(request->method() != AsyncHttp::POST && request->method() != AsyncHttp::PUT) { webServer.rejectMethod(request); return; }
    DynamicJsonDocument doc(4096);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if(err) { webServer.handleDeserializationError(request, err); return; }
    JsonObject obj = doc.as<JsonObject>();
    scenes.lock();
    SomfyScene *scene = scenes.addScene();
    if(!scene) {
      scenes.unlock();
      webServer.sendError(request, 500, "Maximum number of scenes reached.", "SCENE_LIMIT_REACHED");
      return;
    }
    int8_t rc = scene->fromJSON(obj);
    if(rc != 0) {
      scenes.deleteScene(scene->getId());
      scenes.unlock();
      snprintf(g_content, sizeof(g_content), "{\"status\":\"DATA\",\"desc\":\"Data Error.\",\"code\":%d}", rc);
      request->send(400, _encoding_json, g_content);
      return;
    }
    scenes.isDirty = true;
    sendScene(request, scene);
    emitSceneState(scene);
    scenes.unlock();
  }

  static void handleSaveScene(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    if(request->method() != AsyncHttp::POST && request->method() != AsyncHttp::PUT) { webServer.rejectMethod(request); return; }
    DynamicJsonDocument doc(4096);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if(err) { webServer.handleDeserializationError(request, err); return; }
    JsonObject obj = doc.as<JsonObject>();
    uint8_t id = 255;
    jget(obj, "id", id);
    scenes.lock();
    SomfyScene *scene = scenes.getSceneById(id);
    if(!scene) {
      scenes.unlock();
      webServer.sendError(request, 404, "Scene not found.");
      return;
    }
    int8_t rc = scene->fromJSON(obj);
    if(rc != 0) {
      scenes.unlock();
      snprintf(g_content, sizeof(g_content), "{\"status\":\"DATA\",\"desc\":\"Data Error.\",\"code\":%d}", rc);
      request->send(400, _encoding_json, g_content);
      return;
    }
    scenes.isDirty = true;
    sendScene(request, scene);
    emitSceneState(scene);
    scenes.unlock();
  }

  static void handleDeleteScene(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    uint8_t id = sceneIdOf(request);
    if(!scenes.deleteScene(id)) { webServer.sendError(request, 404, "Scene not found."); return; }
    schedule.deleteSchedulesForTarget(schedule_target_t::SCENE, id);
    JsonSockEvent *json = sockEmit.beginEmit("sceneRemoved");
    json->beginObject();
    json->addElem("sceneId", id);
    json->endObject();
    sockEmit.endEmit();
    request->send(200, _encoding_json, "{\"status\":\"SUCCESS\",\"desc\":\"Scene deleted.\"}");
  }

  static void handleSceneSortOrder(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, true)) return;
    if(request->method() != AsyncHttp::POST && request->method() != AsyncHttp::PUT) { webServer.rejectMethod(request); return; }
    DynamicJsonDocument doc(512);
    DeserializationError err = deserializeJson(doc, asyncBodyPtr(request), asyncBodyLen(request));
    if(err) { webServer.handleDeserializationError(request, err); return; }
    uint8_t order = 0;
    scenes.lock();
    for(JsonVariant v : doc.as<JsonArray>()) {
      SomfyScene *scene = scenes.getSceneById(v.as<uint8_t>());
      if(scene) scene->sortOrder = order++;
    }
    scenes.isDirty = true;
    scenes.unlock();
    request->send(200, _encoding_json, "{\"status\":\"SUCCESS\"}");
  }

  void handleApplyScene(AsyncWebServerRequest *request) {
    if(request->method() == AsyncHttp::OPTIONS) { request->send(200, "OK"); return; }
    if(!webServer.isAuthenticated(request, false)) return;
    WebRequestMethodComposite method = request->method();
    if(method != AsyncHttp::GET && method != AsyncHttp::PUT && method != AsyncHttp::POST) { webServer.rejectMethod(request); return; }
    uint8_t id = sceneIdOf(request);
    scenes.lock();
    bool found = scenes.getSceneById(id) != nullptr;
    scenes.unlock();
    if(!found) { webServer.sendError(request, 404, "Scene not found."); return; }
    if(!radioJobs.sceneApply(id)) { webServer.sendError(request, 503, "Radio queue full."); return; }
    request->send(200, _encoding_json, "{\"status\":\"SUCCESS\"}");
  }

  void registerRoutes(AsyncWebServer &server) {
    server.on("/scenes", AsyncHttp::ANY, handleGetScenes);
    server.on("/scene", AsyncHttp::ANY, handleScene);
    server.on("/addScene", AsyncHttp::ANY, handleAddScene, nullptr, asyncBodyHandler);
    server.on("/saveScene", AsyncHttp::ANY, handleSaveScene, nullptr, asyncBodyHandler);
    server.on("/deleteScene", AsyncHttp::ANY, handleDeleteScene, nullptr, asyncBodyHandler);
    server.on("/sceneSortOrder", AsyncHttp::ANY, handleSceneSortOrder, nullptr, asyncBodyHandler);
    server.on("/applyScene", AsyncHttp::ANY, handleApplyScene, nullptr, asyncBodyHandler);
  }
}
