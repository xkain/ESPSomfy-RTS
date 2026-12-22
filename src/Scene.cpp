// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include "Scene.h"
#include "ConfigFile.h"
#include "ConfigSettings.h"
#include "FwInfo.h"
#include "Utils.h"
#include "JsonHelpers.h"
#include "somfy/Somfy.h"
#include "MQTT.h"

extern SomfyShadeController somfy;
extern ConfigSettings settings;
extern MQTTClass mqtt;

#define SCENE_ALL_IDS ((uint16_t)((1UL << SOMFY_MAX_SCENES) - 1))

static void scenePublish(uint8_t id, const char *topic, const char *val) {
  char buf[40];
  snprintf(buf, sizeof(buf), "scenes/%u/%s", id, topic);
  if(val) mqtt.publish(buf, val, true);
  else mqtt.unpublish(buf);
}

// ============================================================================
// SomfyScene
// ============================================================================
void SomfyScene::clear() {
  this->id = 255;
  this->name[0] = '\0';
  this->roomId = 0;
  this->flags = SCENE_FLAG_DASH;
  this->sortOrder = 0;
  for(uint8_t i = 0; i < SCENE_MAX_STEPS; i++) this->steps[i] = scene_step_t();
}
void SomfyScene::sanitize() {
  this->flags &= (SCENE_FLAG_DASH | SCENE_FLAG_CONFIRM);
  if(this->roomId != 0 && !somfy.getRoomById(this->roomId)) this->roomId = 0;
  uint8_t n = 0;
  for(uint8_t i = 0; i < SCENE_MAX_STEPS; i++) {
    scene_step_t st = this->steps[i];
    if(st.shadeId == 0 || !somfy.getShadeById(st.shadeId)) continue;
    if(st.mode > scene_step_mode_t::TILT_ONLY) st.mode = scene_step_mode_t::POSITION;
    if(st.pos > 100) st.pos = 100;
    if(st.tilt > 100 || st.tilt < -1) st.tilt = -1;
    this->steps[n++] = st;
  }
  while(n < SCENE_MAX_STEPS) this->steps[n++] = scene_step_t();
}
uint8_t SomfyScene::stepCount() {
  uint8_t n = 0;
  while(n < SCENE_MAX_STEPS && this->steps[n].shadeId != 0) n++;
  return n;
}
bool SomfyScene::removeShade(uint8_t shadeId) {
  bool removed = false;
  uint8_t n = 0;
  for(uint8_t i = 0; i < SCENE_MAX_STEPS; i++) {
    if(this->steps[i].shadeId == shadeId) { removed = true; continue; }
    this->steps[n++] = this->steps[i];
  }
  while(n < SCENE_MAX_STEPS) this->steps[n++] = scene_step_t();
  return removed;
}

static const char *modeName(scene_step_mode_t m) {
  return m == scene_step_mode_t::MY ? "my" : m == scene_step_mode_t::TILT_ONLY ? "tiltonly" : "position";
}
int8_t SomfyScene::fromJSON(JsonObject &obj) {
  SomfyScene tmp = *this;
  jgetStr(obj, "name", tmp.name, sizeof(tmp.name));
  if(obj.containsKey("roomId")) {
    uint8_t roomId = obj["roomId"] | (uint8_t)0;
    if(roomId != 0 && !somfy.getRoomById(roomId)) return -1;
    tmp.roomId = roomId;
  }
  bool b;
  if(jget(obj, "dash", b)) tmp.flags = b ? (tmp.flags | SCENE_FLAG_DASH) : (tmp.flags & ~SCENE_FLAG_DASH);
  jget(obj, "sortOrder", tmp.sortOrder);
  if(jget(obj, "confirm", b)) tmp.flags = b ? (tmp.flags | SCENE_FLAG_CONFIRM) : (tmp.flags & ~SCENE_FLAG_CONFIRM);
  if(obj.containsKey("steps")) {
    if(!obj["steps"].is<JsonArray>()) return -2;
    JsonArray arr = obj["steps"].as<JsonArray>();
    if(arr.size() > SCENE_MAX_STEPS) return -3;
    uint8_t n = 0;
    uint32_t seen = 0;
    for(JsonObject s : arr) {
      uint8_t shadeId = s["shadeId"] | (uint8_t)0;
      SomfyShade *shade = somfy.getShadeById(shadeId);
      if(!shade || shadeId > 32 || (seen & (1UL << (shadeId - 1)))) return -4;
      seen |= 1UL << (shadeId - 1);
      scene_step_t st;
      st.shadeId = shadeId;
      const char *m = s["mode"] | "position";
      if(strcmp(m, "my") == 0) st.mode = scene_step_mode_t::MY;
      else if(strcmp(m, "tiltonly") == 0) st.mode = scene_step_mode_t::TILT_ONLY;
      else if(strcmp(m, "position") == 0) st.mode = scene_step_mode_t::POSITION;
      else return -5;
      int16_t pos = s["pos"] | (int16_t)0;
      int16_t tilt = s["tilt"] | (int16_t)-1;
      if(pos < 0 || pos > 100 || tilt < -1 || tilt > 100) return -6;
      if(shade->tiltType == tilt_types::none) tilt = -1;
      if(st.mode == scene_step_mode_t::TILT_ONLY && tilt < 0) return -7;
      st.pos = (uint8_t)pos;
      st.tilt = (int8_t)tilt;
      tmp.steps[n++] = st;
    }
    while(n < SCENE_MAX_STEPS) tmp.steps[n++] = scene_step_t();
  }
  *this = tmp;
  return 0;
}
void SomfyScene::toJSON(JsonFormatter &json) {
  json.addElem("id", this->id);
  json.addElem("name", this->name);
  json.addElem("roomId", this->roomId);
  json.addElem("dash", (bool)(this->flags & SCENE_FLAG_DASH));
  json.addElem("confirm", (bool)(this->flags & SCENE_FLAG_CONFIRM));
  json.addElem("sortOrder", this->sortOrder);
  json.beginArray("steps");
  for(uint8_t i = 0; i < SCENE_MAX_STEPS && this->steps[i].shadeId != 0; i++) {
    json.beginObject();
    json.addElem("shadeId", this->steps[i].shadeId);
    json.addElem("mode", modeName(this->steps[i].mode));
    json.addElem("pos", this->steps[i].pos);
    json.addElem("tilt", this->steps[i].tilt);
    json.endObject();
  }
  json.endArray();
}

// ============================================================================
// SceneController
// ============================================================================
void SceneController::lock() { if(this->_mutex) xSemaphoreTakeRecursive(this->_mutex, portMAX_DELAY); }
void SceneController::unlock() { if(this->_mutex) xSemaphoreGiveRecursive(this->_mutex); }
bool SceneController::begin() {
  if(!this->_mutex) this->_mutex = xSemaphoreCreateRecursiveMutex();
  this->_ownerTask = xTaskGetCurrentTaskHandle();
  for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) this->scenes[i].clear();
  if(SceneConfigFile::exists()) SceneConfigFile::load(this);
  DBG_PRINTF("Scenes: %u scene(s) loaded.\n", this->sceneCount());
  return true;
}
void SceneController::loop() {
  if(this->isDirty && millis() - this->lastCommit > 1000) this->commit();
  this->_processMqtt();
}
void SceneController::markMqttResync() {
  this->_mqttPublished = SCENE_ALL_IDS;
  this->_mqttDirty = SCENE_ALL_IDS;
  this->_mqttIndexDirty = true;
}
void SceneController::_processMqtt() {
  if(!mqtt.connected()) return;
  if(this->_mqttDirty == 0 && !this->_mqttIndexDirty) return;
  if((uint32_t)(millis() - this->_lastMqttPub) < 100) return;
  this->_lastMqttPub = millis();
  if(this->_mqttDirty == 0) {
    char ids[64] = "[";
    this->lock();
    for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) {
      uint8_t id = this->scenes[i].getId();
      if(id == 255) continue;
      size_t n = strlen(ids);
      snprintf(ids + n, sizeof(ids) - n, n > 1 ? ",%u" : "%u", id);
    }
    this->unlock();
    strlcat(ids, "]", sizeof(ids));
    mqtt.publish("scenes", ids, true);
    this->_mqttIndexDirty = false;
    return;
  }
  uint8_t id = 1;
  while(!(this->_mqttDirty & (1U << (id - 1)))) id++;
  uint16_t bit = 1U << (id - 1);
  this->_mqttDirty &= ~bit;
  char name[sizeof(SomfyScene::name)], num[8], steps[4], room[4];
  this->lock();
  SomfyScene *scene = this->getSceneById(id);
  if(scene) {
    strlcpy(name, scene->name, sizeof(name));
    snprintf(steps, sizeof(steps), "%u", scene->stepCount());
    snprintf(room, sizeof(room), "%u", scene->roomId);
  }
  this->unlock();
  if(scene) {
    snprintf(num, sizeof(num), "%u", id);
    scenePublish(id, "sceneId", num);
    scenePublish(id, "name", name);
    scenePublish(id, "roomId", room);
    scenePublish(id, "steps", steps);
    this->_publishDisco(id, name);
    this->_mqttPublished |= bit;
  }
  else if(this->_mqttPublished & bit) {
    static const char * const topics[] = { "sceneId", "name", "roomId", "steps" };
    for(const char *t : topics) scenePublish(id, t, nullptr);
    this->_unpublishDisco(id);
    this->_mqttPublished &= ~bit;
  }
}
void SceneController::_publishDisco(uint8_t id, const char *name) {
  if(!settings.MQTT.pubDisco) return;
  char topic[128], buf[96];
  DynamicJsonDocument doc(768);
  JsonObject obj = doc.to<JsonObject>();
  snprintf(buf, sizeof(buf), "%s/scenes/%u", settings.MQTT.rootTopic, id);
  obj["~"] = buf;
  mqtt.discoDevice(obj);
  if(name[0]) obj["name"] = name;
  else { snprintf(buf, sizeof(buf), "Scene %u", id); obj["name"] = buf; }
  snprintf(buf, sizeof(buf), "mqtt_%s_scene%u", settings.serverId, id);
  obj["unique_id"] = buf;
  obj["command_topic"] = "~/apply/set";
  obj["payload_on"] = "1";
  obj["icon"] = "mdi:play-box-multiple";
  snprintf(topic, sizeof(topic), "%s/scene/%s/scene%u/config", settings.MQTT.discoTopic, settings.serverId, id);
  mqtt.publishDisco(topic, obj, true);
}
void SceneController::_unpublishDisco(uint8_t id) {
  char topic[128];
  snprintf(topic, sizeof(topic), "%s/scene/%s/scene%u/config", settings.MQTT.discoTopic, settings.serverId, id);
  mqtt.unpublishDisco(topic);
}
void SceneController::unpublishDisco() {
  if(!mqtt.connected()) return;
  for(uint8_t id = 1; id <= SOMFY_MAX_SCENES; id++)
    if(this->_mqttPublished & (1U << (id - 1))) this->_unpublishDisco(id);
}
void SceneController::commit() {
  if(this->_ownerTask && xTaskGetCurrentTaskHandle() != this->_ownerTask) return;
  this->lock();
  if(!this->isDirty || fsLocked) { this->unlock(); return; }
  wdtReset();
  SceneConfigFile file;
  file.begin();
  bool ok = file.save(this);
  ok = file.end() && ok;
  this->isDirty = false;
  this->lastCommit = millis();
  this->_mqttDirty = SCENE_ALL_IDS;
  this->_mqttIndexDirty = true;
  DBG_PRINTF("Scenes: scenes.cfg write %s -- %u scene(s).\n", ok ? "succeeded" : "FAILED", this->sceneCount());
  this->unlock();
}
uint8_t SceneController::sceneCount() {
  uint8_t n = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) if(this->scenes[i].getId() != 255) n++;
  return n;
}
uint8_t SceneController::getNextSceneId() {
  for(uint8_t id = 1; id < SOMFY_MAX_SCENES - 1; id++) {
    if(!this->getSceneById(id)) return id;
  }
  return 255;
}
SomfyScene *SceneController::addScene() {
  this->lock();
  SomfyScene *scene = nullptr;
  uint8_t id = this->getNextSceneId();
  uint8_t last = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++)
    if(this->scenes[i].getId() != 255 && this->scenes[i].sortOrder >= last) last = this->scenes[i].sortOrder + 1;
  for(uint8_t i = 0; id != 255 && i < SOMFY_MAX_SCENES; i++) {
    if(this->scenes[i].getId() != 255) continue;
    scene = &this->scenes[i];
    scene->clear();
    scene->setId(id);
    scene->sortOrder = last;
    this->isDirty = true;
    break;
  }
  this->unlock();
  return scene;
}
SomfyScene *SceneController::getSceneById(uint8_t id) {
  if(id == 255) return nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) {
    if(this->scenes[i].getId() == id) return &this->scenes[i];
  }
  return nullptr;
}
bool SceneController::deleteScene(uint8_t id) {
  this->lock();
  SomfyScene *scene = this->getSceneById(id);
  if(scene) {
    scene->clear();
    this->isDirty = true;
  }
  this->unlock();
  return scene != nullptr;
}
uint8_t SceneController::removeShade(uint8_t shadeId) {
  uint8_t touched = 0;
  this->lock();
  for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) {
    if(this->scenes[i].getId() != 255 && this->scenes[i].removeShade(shadeId)) touched++;
  }
  if(touched) this->isDirty = true;
  this->unlock();
  return touched;
}
void SceneController::clearRoom(uint8_t roomId) {
  this->lock();
  for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) {
    if(this->scenes[i].getId() != 255 && this->scenes[i].roomId == roomId) {
      this->scenes[i].roomId = 0;
      this->isDirty = true;
    }
  }
  this->unlock();
}
