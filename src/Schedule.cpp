// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <time.h>
#include <esp_task_wdt.h>
#include "Utils.h"   // strlcpyUtf8
#include <Preferences.h>
#include "Schedule.h"
#include "Sockets.h"
#include "MQTT.h"
#include "somfy/Somfy.h"
#include "somfy/RadioJobs.h"
#include "ConfigFile.h"
#include "FwInfo.h"
#include "SunCalc.h"
#include "JsonHelpers.h"
#include "Scene.h"

extern SomfyShadeController somfy;
extern ConfigSettings settings;
extern MQTTClass mqtt;
extern SocketEmitter sockEmit;
extern SceneController scenes;

static const char *targetTypeName(schedule_target_t t) {
  return t == schedule_target_t::GROUP ? "group" : t == schedule_target_t::SCENE ? "scene" : "shade";
}
static schedule_target_t parseTargetType(const char *t) {
  if(strncmp(t, "group", 5) == 0) return schedule_target_t::GROUP;
  if(strncmp(t, "scene", 5) == 0) return schedule_target_t::SCENE;
  return schedule_target_t::SHADE;
}
static bool targetExists(schedule_target_t t, uint8_t id) {
  if(t == schedule_target_t::SHADE) return somfy.getShadeById(id) != nullptr;
  if(t == schedule_target_t::GROUP) return somfy.getGroupById(id) != nullptr;
  scenes.lock();
  bool found = scenes.getSceneById(id) != nullptr;
  scenes.unlock();
  return found;
}

// My toggles a contact or a one-button gate: a repeat would undo the command.
static bool togglesTarget(const ScheduleRule *rule) {
  if(rule->targetType != schedule_target_t::SHADE || rule->positionMode != schedule_position_mode_t::MY) return false;
  SomfyShade *shade = somfy.getShadeById(rule->targetId);
  return shade && !shade->supportsMyPosition();
}

#define SCHEDULE_MQTT_NAMESPACE "mqttpub"
static const char * const SCHEDULE_MQTT_TOPICS[] = {
  "scheduleId", "name", "enabled", "targetType", "targetId", "dayMask", "timeRef",
  "hour", "minute", "sunOffset", "positionMode", "targetPos", "targetTilt", "retries",
  "nextTime", "lastRun"
};
static uint32_t loadScheduleMask() {
  Preferences pref;
  pref.begin(SCHEDULE_MQTT_NAMESPACE, false);
  uint32_t mask = pref.getULong("schedules", 0);
  pref.end();
  return mask;
}
static void storeScheduleMask(uint32_t mask) {
  Preferences pref;
  pref.begin(SCHEDULE_MQTT_NAMESPACE, false);
  if(pref.getULong("schedules", 0) != mask) pref.putULong("schedules", mask);
  pref.end();
}
static void schedulePublish(uint8_t id, const char *topic, const char *val) {
  char buf[48];
  snprintf(buf, sizeof(buf), "schedules/%u/%s", id, topic);
  mqtt.publish(buf, val, true);
}
static void schedulePublish(uint8_t id, const char *topic, int32_t val) {
  char num[12];
  snprintf(num, sizeof(num), "%ld", (long)val);
  schedulePublish(id, topic, num);
}
static void scheduleUnpublish(uint8_t id, const char *topic) {
  char buf[48];
  snprintf(buf, sizeof(buf), "schedules/%u/%s", id, topic);
  mqtt.unpublish(buf);
}

// ============================================================================
// ScheduleRule
// ============================================================================
void ScheduleRule::clear() {
  this->id = 255;
  this->name[0] = '\0';
  this->dayMask = 0;
  this->hour = 0;
  this->minute = 0;
  this->targetType = schedule_target_t::SHADE;
  this->targetId = 255;
  this->targetPos = 0;
  this->targetTilt = -1;
  this->positionMode = schedule_position_mode_t::POSITION;
  this->timeRef = schedule_time_ref_t::CLOCK;
  this->sunOffset = 0;
  this->enabled = true;
  this->retries = 0;
  this->lastTriggeredMinuteKey = -1;
  this->verifyAttemptsLeft = 0;
  this->verifyWindowStart = 0;
  this->lastVerifyAt = 0;
  this->verifyInterval = 0;
}
// validateJSON() only covers the API; a record read from file needs its own bounds (e.g. a
// targetPos above 100 is never reached and leaves the device "moving").
void ScheduleRule::sanitize() {
  this->dayMask &= 0x7F;
  if(this->hour > 23) this->hour = 23;
  if(this->minute > 59) this->minute = 59;
  if(this->targetPos > 100) this->targetPos = 100;
  if(this->targetTilt > 100 || this->targetTilt < -1) this->targetTilt = -1;
  if(this->targetType > schedule_target_t::SCENE) this->targetType = schedule_target_t::SHADE;
  if(this->positionMode > schedule_position_mode_t::TILT_ONLY) this->positionMode = schedule_position_mode_t::POSITION;
  if(this->timeRef > schedule_time_ref_t::SUNSET) this->timeRef = schedule_time_ref_t::CLOCK;
  if(this->sunOffset > 720) this->sunOffset = 720;
  if(this->sunOffset < -720) this->sunOffset = -720;
}
int8_t ScheduleRule::validateJSON(JsonObject &obj) {
  if(obj.containsKey("hour") && obj["hour"].as<uint8_t>() > 23) return -1;
  if(obj.containsKey("minute") && obj["minute"].as<uint8_t>() > 59) return -1;
  if(obj.containsKey("targetPos") && obj["targetPos"].as<uint8_t>() > 100) return -1;
  if(obj.containsKey("targetTilt") && obj["targetTilt"].as<int8_t>() > 100) return -1; // -1 = not applicable, valid
  if(obj.containsKey("retries") && obj["retries"].as<uint8_t>() > 10) return -1;
  if(obj.containsKey("timeRef")) {
    if(!obj["timeRef"].is<const char *>()) return -1;
    const char *r = obj["timeRef"];
    if(strncmp(r, "clock", 5) != 0 && strncmp(r, "sunrise", 7) != 0 && strncmp(r, "sunset", 6) != 0) return -1;
  }
  // +-720 min (12 h): beyond that an offset from sunrise/sunset is meaningless.
  if(obj.containsKey("sunOffset") && abs(obj["sunOffset"].as<int32_t>()) > 720) return -1;
  if(obj.containsKey("positionMode")) {
    if(!obj["positionMode"].is<const char *>()) return -1;
    const char *m = obj["positionMode"];
    if(strncmp(m, "position", 8) != 0 && strncmp(m, "my", 2) != 0 && strncmp(m, "tiltonly", 8) != 0) return -1;
    if(strncmp(m, "tiltonly", 8) == 0) {
      // Tilt only needs a valid tilt target.
      int8_t tt = obj.containsKey("targetTilt") ? obj["targetTilt"].as<int8_t>() : this->targetTilt;
      if(tt < 0) return -1;
    }
  }
  schedule_target_t type = this->targetType;
  if(obj.containsKey("targetType")) {
    // A non-string value would make obj["targetType"] return nullptr and crash strncmp.
    if(!obj["targetType"].is<const char *>()) return -1;
    const char *t = obj["targetType"];
    if(strncmp(t, "shade", 5) != 0 && strncmp(t, "group", 5) != 0 && strncmp(t, "scene", 5) != 0) return -1;
    type = parseTargetType(t);
  }
  if(obj.containsKey("targetId") && !targetExists(type, obj["targetId"].as<uint8_t>())) return -1;
  return 0;
}
int8_t ScheduleRule::fromJSON(JsonObject &obj) {
  int8_t rc = this->validateJSON(obj);
  if(rc != 0) return rc;
  jgetStr(obj, "name", this->name, sizeof(this->name));
  jget(obj, "dayMask", this->dayMask);
  jget(obj, "hour", this->hour);
  jget(obj, "minute", this->minute);
  if(obj.containsKey("targetType")) {
    this->targetType = parseTargetType(obj["targetType"]);
  }
  jget(obj, "targetId", this->targetId);
  jget(obj, "targetPos", this->targetPos);
  jget(obj, "targetTilt", this->targetTilt);
  if(obj.containsKey("positionMode")) {
    const char *m = obj["positionMode"];
    if(strncmp(m, "my", 2) == 0) this->positionMode = schedule_position_mode_t::MY;
    else if(strncmp(m, "tiltonly", 8) == 0) this->positionMode = schedule_position_mode_t::TILT_ONLY;
    else this->positionMode = schedule_position_mode_t::POSITION;
  }
  jget(obj, "enabled", this->enabled);
  jget(obj, "retries", this->retries);
  if(obj.containsKey("timeRef")) {
    const char *r = obj["timeRef"];
    if(strncmp(r, "sunrise", 7) == 0) this->timeRef = schedule_time_ref_t::SUNRISE;
    else if(strncmp(r, "sunset", 6) == 0) this->timeRef = schedule_time_ref_t::SUNSET;
    else this->timeRef = schedule_time_ref_t::CLOCK;
  }
  jget(obj, "sunOffset", this->sunOffset);
  // Any change resets the last-trigger minute (the new time may fall on the current minute) and
  // any resend cycle in progress (its parameters may have changed).
  this->lastTriggeredMinuteKey = -1;
  this->verifyAttemptsLeft = 0;
  if(settings.enableDebugLogs) {
    const char *targetName = "?";
    if(this->targetType == schedule_target_t::SHADE) {
      SomfyShade *shade = somfy.getShadeById(this->targetId);
      if(shade) targetName = shade->name;
    }
    else if(this->targetType == schedule_target_t::GROUP) {
      SomfyGroup *group = somfy.getGroupById(this->targetId);
      if(group) targetName = group->name;
    }
    else targetName = "scene";
    char actionBuf[24];
    if(this->positionMode == schedule_position_mode_t::MY) strcpy(actionBuf, "MY");
    else if(this->positionMode == schedule_position_mode_t::TILT_ONLY) snprintf(actionBuf, sizeof(actionBuf), "tilt only=%d%%", this->targetTilt);
    else if(this->targetTilt >= 0) snprintf(actionBuf, sizeof(actionBuf), "%u%% tilt=%d%%", this->targetPos, this->targetTilt);
    else snprintf(actionBuf, sizeof(actionBuf), "%u%%", this->targetPos);
    // timeRef/sunOffset are logged because hour/minute keep the last clock value on a solar rule.
    const char *timeRefStr = this->timeRef == schedule_time_ref_t::SUNRISE ? "sunrise" :
      this->timeRef == schedule_time_ref_t::SUNSET ? "sunset" : "clock";
    Serial.printf(
      "Schedule saved: id=%u name='%s' target=%s #%u ('%s') action=%s time=%02u:%02u ref=%s offset=%dmin dayMask=%u enabled=%s retries=%u\n",
      this->id, this->name, targetTypeName(this->targetType),
      this->targetId, targetName, actionBuf, this->hour, this->minute, timeRefStr, this->sunOffset,
      this->dayMask, this->enabled ? "yes" : "no", this->retries);
  }
  return 0;
}
void ScheduleRule::toJSON(JsonFormatter &json) {
  json.addElem("id", this->id);
  json.addElem("name", this->name);
  json.addElem("dayMask", this->dayMask);
  json.addElem("hour", this->hour);
  json.addElem("minute", this->minute);
  json.addElem("targetType", targetTypeName(this->targetType));
  json.addElem("targetId", this->targetId);
  json.addElem("targetPos", this->targetPos);
  json.addElem("targetTilt", this->targetTilt);
  json.addElem("positionMode",
    this->positionMode == schedule_position_mode_t::MY ? "my" :
    this->positionMode == schedule_position_mode_t::TILT_ONLY ? "tiltonly" : "position");
  json.addElem("enabled", this->enabled);
  json.addElem("retries", this->retries);
  json.addElem("timeRef",
    this->timeRef == schedule_time_ref_t::SUNRISE ? "sunrise" :
    this->timeRef == schedule_time_ref_t::SUNSET ? "sunset" : "clock");
  json.addElem("sunOffset", (int32_t)this->sunOffset);
}

// ============================================================================
// ScheduleController
// ============================================================================
void ScheduleController::lock() { if(this->_mutex) xSemaphoreTakeRecursive(this->_mutex, portMAX_DELAY); }
void ScheduleController::unlock() { if(this->_mutex) xSemaphoreGiveRecursive(this->_mutex); }
bool ScheduleController::begin() {
  if(!this->_mutex) this->_mutex = xSemaphoreCreateRecursiveMutex();
  this->_ownerTask = xTaskGetCurrentTaskHandle();
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) this->schedules[i].clear();
  if(ScheduleConfigFile::exists()) {
    DBG_PRINTLN("Schedules: schedules.cfg found, loading...");
    ScheduleConfigFile::load(this);
  }
  else {
    DBG_PRINTLN("Schedules: no schedules.cfg -- no schedule saved.");
  }
  uint8_t count = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    ScheduleRule *rule = &this->schedules[i];
    if(rule->getId() == 255) continue;
    count++;
    if(settings.enableDebugLogs) {
      char posBuf[16];
      if(rule->positionMode == schedule_position_mode_t::MY) strcpy(posBuf, "MY");
      else if(rule->positionMode == schedule_position_mode_t::TILT_ONLY) snprintf(posBuf, sizeof(posBuf), "tilt=%d%%", rule->targetTilt);
      else snprintf(posBuf, sizeof(posBuf), "%u%%", rule->targetPos);
      Serial.printf("Schedules:  #%u '%s' dayMask=%u %02u:%02u -> %s %u @ %s enabled=%s retries=%u\n",
        rule->getId(), rule->name, rule->dayMask, rule->hour, rule->minute,
        targetTypeName(rule->targetType),
        rule->targetId, posBuf, rule->enabled ? "yes" : "no", rule->retries);
    }
  }
  DBG_PRINTF("Schedules: %u schedule(s) loaded.\n", count);
  return true;
}
void ScheduleController::commit() {
  // loopTask is the only writer of schedules.cfg, like shades.cfg: from async_tcp (HTTP handlers,
  // deleteShade/deleteGroup) isDirty is already set and loop() writes within a second.
  if(this->_ownerTask && xTaskGetCurrentTaskHandle() != this->_ownerTask) return;
  this->lock();
  // Rechecked UNDER the lock: loop() tests isDirty without it, so an explicit commit and the
  // deferred one could both pass and write the file twice in a row.
  if(!this->isDirty) { this->unlock(); return; }
  if(fsLocked) { this->unlock(); return; }
  wdtReset();
  ScheduleConfigFile file;
  file.begin();
  bool ok = file.save(this);
  file.end();
  this->isDirty = false;
  this->lastCommit = millis();
  DBG_PRINTF("Schedule: schedules.cfg write (LittleFS) %s -- %u schedule(s) persisted.\n",
    ok ? "succeeded" : "FAILED", this->scheduleCount());
  this->unlock();
}
uint8_t ScheduleController::scheduleCount() {
  uint8_t count = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    if(this->schedules[i].getId() != 255) count++;
  }
  return count;
}
uint8_t ScheduleController::getNextScheduleId() {
  // Linear search for the first free id: deletions leave holes. Ids 0 and MAX-1 are never handed
  // out, like SomfyShadeController::getNextShadeId.
  for(uint8_t i = 1; i < SOMFY_MAX_SCHEDULES - 1; i++) {
    bool id_exists = false;
    for(uint8_t j = 0; j < SOMFY_MAX_SCHEDULES; j++) {
      if(this->schedules[j].getId() == i) { id_exists = true; break; }
    }
    if(!id_exists) return i;
  }
  return 255;
}
ScheduleRule *ScheduleController::addSchedule() {
  uint8_t id = this->getNextScheduleId();
  if(id == 255) return nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    ScheduleRule *rule = &this->schedules[i];
    if(rule->getId() != 255) continue;
    rule->setId(id);
    this->isDirty = true;
    return rule;
  }
  return nullptr;
}
ScheduleRule *ScheduleController::addSchedule(JsonObject &obj) {
  this->lock();
  ScheduleRule *rule = this->addSchedule();
  if(rule) {
    if(rule->fromJSON(obj) != 0) {
      // Invalid JSON (unknown target, time out of range...): free the reserved slot.
      rule->clear();
      this->unlock();
      return nullptr;
    }
    this->isDirty = true;
    this->markMqttDirty(rule->getId());
  }
  this->unlock();
  return rule;
}
ScheduleRule *ScheduleController::getScheduleById(uint8_t id) {
  if(id == 255) return nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    if(this->schedules[i].getId() == id) return &this->schedules[i];
  }
  return nullptr;
}
bool ScheduleController::deleteSchedule(uint8_t id) {
  this->lock();
  ScheduleRule *rule = this->getScheduleById(id);
  if(!rule) { this->unlock(); return false; }
  rule->clear();
  this->isDirty = true;
  this->markMqttDirty(id);
  this->unlock();
  return true;
}
uint8_t ScheduleController::deleteSchedulesForTarget(schedule_target_t targetType, uint8_t targetId) {
  uint8_t removed = 0;
  this->lock();
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    ScheduleRule *rule = &this->schedules[i];
    if(rule->getId() == 255) continue;
    if(rule->targetType != targetType || rule->targetId != targetId) continue;
    DBG_PRINTF("Schedule %u: target %u removed, deleting rule\n", rule->getId(), rule->targetId);
    // clear() BEFORE markMqttDirty(): its synchronous _emitScheduleState() must see the rule gone
    // to emit "scheduleRemoved" instead of the last state. MQTT publishing is deferred anyway.
    uint8_t removedId = rule->getId();
    rule->clear();
    this->markMqttDirty(removedId);
    removed++;
  }
  if(removed > 0) this->isDirty = true;
  this->unlock();
  return removed;
}
// Local ISO 8601 date with a "+01:00" offset, the format published on MQTT. Empty if none.
static void formatIsoLocal(uint32_t epoch, char *buf, size_t len) {
  buf[0] = '\0';
  if(epoch == 0) return;
  time_t t = (time_t)epoch;
  struct tm dt;
  localtime_r(&t, &dt);
  strftime(buf, len, "%Y-%m-%dT%H:%M:%S%z", &dt);
  size_t n = strlen(buf);
  if(n >= 5 && n + 1 < len && (buf[n - 5] == '+' || buf[n - 5] == '-')) {
    buf[n + 1] = '\0';
    buf[n] = buf[n - 1];
    buf[n - 1] = buf[n - 2];
    buf[n - 2] = ':';
  }
}
void ScheduleController::toJSONSchedule(JsonFormatter &json, ScheduleRule &r) {
  uint8_t h = r.hour, m = r.minute;
  r.toJSON(json);
  // Same as the scheduleState event; absent when the solar time cannot be computed.
  if(r.timeRef == schedule_time_ref_t::CLOCK || this->_getEffectiveTime(&r, h, m)) {
    char eff[6];
    snprintf(eff, sizeof(eff), "%02u:%02u", h, m);
    json.addElem("nextTime", eff);
  }
  // Always present (empty = not triggered yet): its presence tells the client the firmware has it.
  char last[32];
  formatIsoLocal(r.lastRunEpoch, last, sizeof(last));
  json.addElem("lastRun", last);
}
void ScheduleController::toJSONSchedules(JsonFormatter &json) {
  this->lock();
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    if(this->schedules[i].getId() != 255) {
      json.beginObject();
      this->toJSONSchedule(json, this->schedules[i]);
      json.endObject();
    }
  }
  this->unlock();
}
void ScheduleController::loop() {
  // Rules have minute resolution; checking every 30 s is enough.
  if(millis() - this->lastCheck >= 30000) {
    this->lastCheck = millis();
    this->checkSchedules();
  }
  // Resends are spread over a 2-minute window, hence the finer 5 s step.
  if(millis() - this->lastVerifyCheck >= 5000) {
    this->lastVerifyCheck = millis();
    this->checkVerifications();
  }
  // Deferred commit, throttled to 1 s like SomfyShadeController::loop().
  if(this->isDirty && millis() - this->lastCommit > 1000) this->commit();
  this->_processMqtt();
}
void ScheduleController::markMqttResync() {
  this->_mqttPublished = loadScheduleMask();
  uint32_t existing = 0;
  this->lock();
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    uint8_t id = this->schedules[i].getId();
    if(id >= 1 && id <= SOMFY_MAX_SCHEDULES) existing |= (1UL << (id - 1));
  }
  this->_mqttDirty = existing | this->_mqttPublished;
  this->_mqttIndexDirty = true;
  this->unlock();
}
void ScheduleController::markMqttDirty(uint8_t id) {
  if(id < 1 || id > SOMFY_MAX_SCHEDULES) return;
  this->lock();
  this->_mqttDirty |= (1UL << (id - 1));
  this->_mqttIndexDirty = true;
  this->unlock();
  // Immediate socket emit, outside the MQTT path (throttled, no-op when disconnected): a
  // socket-only client (HA integration) has only this. Callers must mark dirty AFTER changing or
  // clearing the rule.
  this->_emitScheduleState(id);
}
bool ScheduleController::_snapshotRule(uint8_t id, mqtt_rule_t &snap) {
  bool found = false;
  this->lock();
  ScheduleRule *rule = this->getScheduleById(id);
  if(rule) {
    snap.id = id;
    strlcpy(snap.name, rule->name, sizeof(snap.name));
    snap.enabled = rule->enabled;
    snap.targetType = rule->targetType;
    snap.targetId = rule->targetId;
    snap.dayMask = rule->dayMask;
    snap.hour = rule->hour;
    snap.minute = rule->minute;
    snap.timeRef = rule->timeRef;
    snap.sunOffset = rule->sunOffset;
    snap.positionMode = rule->positionMode;
    snap.targetPos = rule->targetPos;
    snap.targetTilt = rule->targetTilt;
    snap.retries = rule->retries;
    snap.lastRunEpoch = rule->lastRunEpoch;
    if(rule->timeRef == schedule_time_ref_t::CLOCK) {
      snap.hasEffective = true;
      snap.effHour = rule->hour;
      snap.effMinute = rule->minute;
    }
    else snap.hasEffective = this->_getEffectiveTime(rule, snap.effHour, snap.effMinute);
    found = true;
  }
  this->unlock();
  return found;
}
void ScheduleController::_publishRule(const mqtt_rule_t &snap) {
  schedulePublish(snap.id, "scheduleId", (int32_t)snap.id);
  schedulePublish(snap.id, "name", snap.name);
  schedulePublish(snap.id, "enabled", (int32_t)(snap.enabled ? 1 : 0));
  schedulePublish(snap.id, "targetType", targetTypeName(snap.targetType));
  schedulePublish(snap.id, "targetId", (int32_t)snap.targetId);
  schedulePublish(snap.id, "dayMask", (int32_t)snap.dayMask);
  schedulePublish(snap.id, "timeRef",
    snap.timeRef == schedule_time_ref_t::SUNRISE ? "sunrise" :
    (snap.timeRef == schedule_time_ref_t::SUNSET ? "sunset" : "clock"));
  schedulePublish(snap.id, "hour", (int32_t)snap.hour);
  schedulePublish(snap.id, "minute", (int32_t)snap.minute);
  schedulePublish(snap.id, "sunOffset", (int32_t)snap.sunOffset);
  schedulePublish(snap.id, "positionMode",
    snap.positionMode == schedule_position_mode_t::MY ? "my" :
    (snap.positionMode == schedule_position_mode_t::TILT_ONLY ? "tiltonly" : "position"));
  schedulePublish(snap.id, "targetPos", (int32_t)snap.targetPos);
  schedulePublish(snap.id, "targetTilt", (int32_t)snap.targetTilt);
  schedulePublish(snap.id, "retries", (int32_t)snap.retries);
  if(snap.hasEffective) {
    char eff[6];
    snprintf(eff, sizeof(eff), "%02u:%02u", snap.effHour, snap.effMinute);
    schedulePublish(snap.id, "nextTime", eff);
  }
  else scheduleUnpublish(snap.id, "nextTime");
}
void ScheduleController::_unpublishRule(uint8_t id) {
  for(uint8_t i = 0; i < sizeof(SCHEDULE_MQTT_TOPICS) / sizeof(SCHEDULE_MQTT_TOPICS[0]); i++)
    scheduleUnpublish(id, SCHEDULE_MQTT_TOPICS[i]);
}
void ScheduleController::_emitScheduleState(uint8_t id) {
  mqtt_rule_t snap;
  if(this->_snapshotRule(id, snap)) {
    JsonSockEvent *json = sockEmit.beginEmit("scheduleState");
    json->beginObject();
    json->addElem("id", snap.id);
    json->addElem("name", snap.name);
    json->addElem("enabled", snap.enabled);
    json->addElem("targetType", targetTypeName(snap.targetType));
    json->addElem("targetId", snap.targetId);
    // Absent (not null/empty) when no solar time can be computed today (hasEffective,
    // _getEffectiveTime): clients only test whether the key exists.
    if(snap.hasEffective) {
      char eff[6];
      snprintf(eff, sizeof(eff), "%02u:%02u", snap.effHour, snap.effMinute);
      json->addElem("nextTime", eff);
    }
    char last[32];
    formatIsoLocal(snap.lastRunEpoch, last, sizeof(last));
    json->addElem("lastRun", last);
    json->endObject();
    sockEmit.endEmit();
  }
  else {
    JsonSockEvent *json = sockEmit.beginEmit("scheduleRemoved");
    json->beginObject();
    json->addElem("id", id);
    json->endObject();
    sockEmit.endEmit();
  }
}
void ScheduleController::_publishIndex() {
  char arrIds[128];
  char *w = arrIds;
  *w++ = '[';
  this->lock();
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    uint8_t id = this->schedules[i].getId();
    if(id == 255) continue;
    if(w > arrIds + 1) *w++ = ',';
    w += sprintf(w, "%u", (unsigned)id);
  }
  this->unlock();
  *w++ = ']';
  *w = 0x00;
  mqtt.publish("schedules", arrIds, true);
  storeScheduleMask(this->_mqttPublished);
}
void ScheduleController::_publishRuleDisco(const mqtt_rule_t &snap) {
  if(!mqtt.connected() || !settings.MQTT.pubDisco) return;
  char object[16];
  char base[96];
  char buf[72];
  snprintf(base, sizeof(base), "%s/schedules/%u", settings.MQTT.rootTopic, snap.id);
  const char *label = snap.name[0] != '\0' ? snap.name : nullptr;

  // All rules of one schedule share the SAME name in the UI (groupKeyOf), so HA would get
  // duplicate entity names. The trigger tells them apart: the time for a clock rule, the phase and
  // offset for a solar rule (never the computed time, which changes daily and would rename it).
  char when[24] = "";
  if(snap.timeRef == schedule_time_ref_t::CLOCK)
    snprintf(when, sizeof(when), " %02u:%02u", snap.hour, snap.minute);
  else {
    const char *phase = (snap.timeRef == schedule_time_ref_t::SUNRISE) ? "lever" : "coucher";
    if(snap.sunOffset == 0) snprintf(when, sizeof(when), " %s", phase);
    else snprintf(when, sizeof(when), " %s%+d", phase, (int)snap.sunOffset);
  }
  char title[48];
  if(label) snprintf(title, sizeof(title), "%s%s", label, when);
  else snprintf(title, sizeof(title), "Planning %u%s", snap.id, when);

  DynamicJsonDocument doc(1024);
  JsonObject obj = doc.to<JsonObject>();
  obj["~"] = base;
  mqtt.discoDevice(obj);
  obj["name"] = title;
  snprintf(buf, sizeof(buf), "mqtt_%s_schedule%u", settings.serverId, snap.id);
  obj["unique_id"] = buf;
  obj["state_topic"] = "~/enabled";
  obj["command_topic"] = "~/enabled/set";
  obj["payload_on"] = "1";
  obj["payload_off"] = "0";
  obj["state_on"] = "1";
  obj["state_off"] = "0";
  obj["icon"] = "mdi:calendar-clock";
  obj["entity_category"] = "config";
  obj["enabled_by_default"] = true;
  snprintf(object, sizeof(object), "sched%u", snap.id);
  mqtt.publishEntityDisco("switch", object, obj);

  doc.clear();
  obj = doc.to<JsonObject>();
  obj["~"] = base;
  mqtt.discoDevice(obj);
  snprintf(buf, sizeof(buf), "%s heure", title);
  obj["name"] = buf;
  snprintf(buf, sizeof(buf), "mqtt_%s_schedule%u_next", settings.serverId, snap.id);
  obj["unique_id"] = buf;
  obj["state_topic"] = "~/nextTime";
  obj["icon"] = "mdi:clock-outline";
  obj["entity_category"] = "diagnostic";
  obj["enabled_by_default"] = true;
  snprintf(object, sizeof(object), "sched%unext", snap.id);
  mqtt.publishEntityDisco("sensor", object, obj);

  doc.clear();
  obj = doc.to<JsonObject>();
  obj["~"] = base;
  mqtt.discoDevice(obj);
  snprintf(buf, sizeof(buf), "%s dernier declenchement", title);
  obj["name"] = buf;
  snprintf(buf, sizeof(buf), "mqtt_%s_schedule%u_run", settings.serverId, snap.id);
  obj["unique_id"] = buf;
  obj["state_topic"] = "~/lastRun";
  obj["device_class"] = "timestamp";
  obj["entity_category"] = "diagnostic";
  obj["enabled_by_default"] = true;
  snprintf(object, sizeof(object), "sched%urun", snap.id);
  mqtt.publishEntityDisco("sensor", object, obj);
}
void ScheduleController::_unpublishRuleDisco(uint8_t id) {
  if(!mqtt.connected()) return;
  char object[16];
  snprintf(object, sizeof(object), "sched%u", id);
  mqtt.unpublishEntityDisco("switch", object);
  snprintf(object, sizeof(object), "sched%unext", id);
  mqtt.unpublishEntityDisco("sensor", object);
  snprintf(object, sizeof(object), "sched%urun", id);
  mqtt.unpublishEntityDisco("sensor", object);
}
void ScheduleController::unpublishDisco() {
  for(uint8_t id = 1; id <= SOMFY_MAX_SCHEDULES; id++) {
    if((this->_mqttPublished & (1UL << (id - 1))) == 0) continue;
    this->_unpublishRuleDisco(id);
  }
}
void ScheduleController::_publishLastRun(uint8_t id, uint32_t epoch) {
  if(!mqtt.connected() || epoch == 0) return;
  char buf[32];
  formatIsoLocal(epoch, buf, sizeof(buf));
  schedulePublish(id, "lastRun", buf);
}
void ScheduleController::_processMqtt() {
  if(!mqtt.connected()) return;
  if(this->_mqttDirty == 0 && !this->_mqttIndexDirty) return;
  if((uint32_t)(millis() - this->_lastMqttPub) < 100) return;
  uint8_t next = 0;
  bool doIndex = false;
  this->lock();
  if(this->_mqttDirty != 0) {
    for(uint8_t id = 1; id <= SOMFY_MAX_SCHEDULES; id++) {
      uint32_t bit = 1UL << (id - 1);
      if((this->_mqttDirty & bit) == 0) continue;
      this->_mqttDirty &= ~bit;
      next = id;
      break;
    }
  }
  else if(this->_mqttIndexDirty) {
    this->_mqttIndexDirty = false;
    doIndex = true;
  }
  this->unlock();
  if(next == 0 && !doIndex) return;
  this->_lastMqttPub = millis();
  if(next != 0) {
    uint32_t bit = 1UL << (next - 1);
    mqtt_rule_t snap;
    if(this->_snapshotRule(next, snap)) {
      this->_publishRule(snap);
      this->_publishRuleDisco(snap);
      this->_mqttPublished |= bit;
    }
    else if(this->_mqttPublished & bit) {
      this->_unpublishRule(next);
      this->_unpublishRuleDisco(next);
      this->_mqttPublished &= ~bit;
    }
    return;
  }
  this->_publishIndex();
}
// Sunrise/sunset of the LOCAL day dt, in local minutes since midnight. The LOCAL date is passed as
// the civil date on purpose (as embedded libraries such as Dusk2Dawn do): declination moves ~0.4
// deg/day, so a one-day shift near the UTC date change is negligible. toEpoch() + localtime_r()
// then apply the real time zone and DST (set by NTPSettings::apply -> tzset()).
void ScheduleController::_recomputeSolarTimes(const struct tm &dt) {
  this->_sunriseLocalMin = -1;
  this->_sunsetLocalMin = -1;
  if(!settings.hasGeoPosition()) return;
  float sunriseUtcMin, sunsetUtcMin;
  int year = dt.tm_year + 1900, month = dt.tm_mon + 1, day = dt.tm_mday;
  if(!SunCalc::calculate(year, month, day, settings.geoLat, settings.geoLon, sunriseUtcMin, sunsetUtcMin)) {
    DBG_PRINTLN("Schedules: polar day or night today -- sunrise/sunset rules ignored.");
    return;
  }
  time_t sunriseEpoch = SunCalc::toEpoch(year, month, day, sunriseUtcMin);
  time_t sunsetEpoch = SunCalc::toEpoch(year, month, day, sunsetUtcMin);
  struct tm localTm;
  localtime_r(&sunriseEpoch, &localTm);
  this->_sunriseLocalMin = (int16_t)(localTm.tm_hour * 60 + localTm.tm_min);
  localtime_r(&sunsetEpoch, &localTm);
  this->_sunsetLocalMin = (int16_t)(localTm.tm_hour * 60 + localTm.tm_min);
  if(settings.enableDebugLogs) {
    Serial.printf("Schedules: sunrise=%02d:%02d sunset=%02d:%02d (local time, lat=%.2f lon=%.2f)\n",
      this->_sunriseLocalMin / 60, this->_sunriseLocalMin % 60,
      this->_sunsetLocalMin / 60, this->_sunsetLocalMin % 60,
      settings.geoLat, settings.geoLon);
  }
}
// False when the solar event is unavailable today (no location, polar day/night): the rule is
// then skipped rather than fired at a misleading default time.
bool ScheduleController::_getEffectiveTime(ScheduleRule *rule, uint8_t &hour, uint8_t &minute) {
  int16_t base = (rule->timeRef == schedule_time_ref_t::SUNRISE) ? this->_sunriseLocalMin : this->_sunsetLocalMin;
  if(base < 0) return false;
  int32_t total = (int32_t)base + rule->sunOffset;
  while(total < 0) total += 1440;
  while(total >= 1440) total -= 1440;
  hour = (uint8_t)(total / 60);
  minute = (uint8_t)(total % 60);
  return true;
}
// The loop only SELECTS the rules to fire under the lock, then releases it before any radio
// action, so /saveSchedule, /schedules and /controller (async_tcp) are not blocked. Kept under the
// lock: lastTriggeredMinuteKey (one trigger per minute) and resend scheduling (verifyAttemptsLeft,
// verifyWindowStart...), read by checkVerifications(). No rule pointer outlives the lock:
// /deleteSchedule may free it, hence pending_action_t copies the needed fields.
void ScheduleController::checkSchedules() {
  this->lock();
  pending_action_t pending[SOMFY_MAX_SCHEDULES];
  uint8_t pendingCount = 0;
  struct tm dt;
  if(!getLocalTime(&dt, 50)) {
    DBG_PRINTLN("Schedules: local time unavailable (NTP not yet synced) -- check skipped.");
    this->unlock();
    return;
  }
  // Also recomputed when the time zone or location changes during the day (see _solarCache* in
  // Schedule.h).
  if(this->_solarCacheYday != (int16_t)dt.tm_yday ||
     strncmp(this->_solarCacheTZ, settings.NTP.posixZone, sizeof(this->_solarCacheTZ)) != 0 ||
     this->_solarCacheLat != settings.geoLat || this->_solarCacheLon != settings.geoLon) {
    this->_recomputeSolarTimes(dt);
    this->_solarCacheYday = (int16_t)dt.tm_yday;
    strlcpy(this->_solarCacheTZ, settings.NTP.posixZone, sizeof(this->_solarCacheTZ));
    this->_solarCacheLat = settings.geoLat;
    this->_solarCacheLon = settings.geoLon;
    for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
      if(this->schedules[i].getId() == 255) continue;
      if(this->schedules[i].timeRef != schedule_time_ref_t::CLOCK) this->markMqttDirty(this->schedules[i].getId());
    }
  }
  uint8_t todayMask = 1 << dt.tm_wday; // tm_wday: 0=Sunday ... 6=Saturday
  int32_t minuteKey = dt.tm_yday * 1440 + dt.tm_hour * 60 + dt.tm_min;
  uint8_t activeCount = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++)
    if(this->schedules[i].getId() != 255 && this->schedules[i].enabled) activeCount++;
  if(activeCount == 0) { this->unlock(); return; }
  if(settings.enableDebugLogs) {
    char buf[24];
    strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &dt);
    Serial.printf("Schedules: check at %s (day bit=%u)\n", buf, todayMask);
  }
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    ScheduleRule *rule = &this->schedules[i];
    if(rule->getId() == 255) continue;
    if(!rule->enabled) { DBG_PRINTF("Schedule %u: disabled, skipped\n", rule->getId()); continue; }
    if((rule->dayMask & todayMask) == 0) {
      DBG_PRINTF("Schedule %u: not scheduled today (dayMask=%u, day bit=%u)\n", rule->getId(), rule->dayMask, todayMask);
      continue;
    }
    uint8_t effHour, effMinute;
    if(rule->timeRef == schedule_time_ref_t::CLOCK) {
      effHour = rule->hour;
      effMinute = rule->minute;
    }
    else if(!this->_getEffectiveTime(rule, effHour, effMinute)) {
      DBG_PRINTF("Schedule %u: solar time unavailable (position not configured, or polar day/night), skipped\n", rule->getId());
      continue;
    }
    if(effHour != (uint8_t)dt.tm_hour || effMinute != (uint8_t)dt.tm_min) continue;
    if(rule->lastTriggeredMinuteKey == minuteKey) { DBG_PRINTF("Schedule %u: already triggered this minute\n", rule->getId()); continue; }
    rule->lastTriggeredMinuteKey = minuteKey;
    DBG_PRINTF("Schedule %u (%s): triggering at %02u:%02u\n", rule->getId(), rule->name, effHour, effMinute);
    // Target existence is checked HERE, under the lock, because it gates resend scheduling.
    if(!targetExists(rule->targetType, rule->targetId)) {
      DBG_PRINTF("Schedule %u: target %u not found, skipped\n", rule->getId(), rule->targetId);
      continue;
    }
    if(rule->retries > 0 && rule->targetType != schedule_target_t::SCENE && !togglesTarget(rule)) {
      rule->verifyAttemptsLeft = rule->retries;
      rule->verifyWindowStart = millis();
      rule->lastVerifyAt = millis();
      rule->verifyInterval = 120000 / (uint32_t)(rule->retries + 1);
    }
    if(pendingCount < SOMFY_MAX_SCHEDULES) {
      pending[pendingCount++] = { rule->getId(), rule->targetType, rule->targetId,
                                  rule->positionMode, rule->targetPos, rule->targetTilt };
    }
  }
  this->unlock();
  // --- Outside the lock: the only place where the radio is driven. ---
  for(uint8_t i = 0; i < pendingCount; i++) this->executeAction(pending[i]);
}
// Targets are RE-RESOLVED by id, not by a pointer taken under the lock: /deleteShade or
// /deleteGroup may have freed the slot meanwhile. A vanished target is skipped.
void ScheduleController::executeAction(const pending_action_t &act) {
  // Clock not synced yet (before NTP): no date rather than a 1970 one.
  time_t now = time(nullptr);
  uint32_t epoch = now > 1700000000 ? (uint32_t)now : 0;
  this->lock();
  if(ScheduleRule *rule = this->getScheduleById(act.ruleId)) rule->lastRunEpoch = epoch;
  this->unlock();
  this->_publishLastRun(act.ruleId, epoch);
  this->_emitScheduleState(act.ruleId);
  bool isMy = (act.positionMode == schedule_position_mode_t::MY);
  bool isTiltOnly = (act.positionMode == schedule_position_mode_t::TILT_ONLY);
  if(act.targetType == schedule_target_t::SCENE) {
    DBG_PRINTF("Schedule %u: scene %u\n", act.ruleId, act.targetId);
    if(!radioJobs.sceneApply(act.targetId)) DBG_PRINTF("Schedule %u: scene %u refused (radio queue full or scene gone)\n", act.ruleId, act.targetId);
  }
  else if(act.targetType == schedule_target_t::SHADE) {
    SomfyShade *shade = somfy.getShadeById(act.targetId);
    if(!shade) {
      DBG_PRINTF("Schedule %u: shade %u gone before sending, skipped\n", act.ruleId, act.targetId);
      return;
    }
    if(isMy) {
      DBG_PRINTF("Schedule %u: shade %u (%s) -> MY command\n", act.ruleId, act.targetId, shade->name);
      radioJobs.shadeCommand(shade->getShadeId(), somfy_commands::My);
    }
    else if(isTiltOnly) {
      DBG_PRINTF("Schedule %u: shade %u (%s) tilt only -> target=%d%%\n", act.ruleId, act.targetId, shade->name, act.targetTilt);
      // pos -1 keeps the current position (see SomfyGroup::moveTiltOnly).
      radioJobs.shadeTarget(shade->getShadeId(), -1.0f, (float)act.targetTilt);
    }
    else {
      DBG_PRINTF("Schedule %u: shade %u (%s) -> target=%u%%\n", act.ruleId, act.targetId, shade->name, act.targetPos);
      radioJobs.shadeTarget(shade->getShadeId(), (float)act.targetPos, act.targetTilt >= 0 ? (float)act.targetTilt : -1.0f);
    }
  }
  else {
    SomfyGroup *group = somfy.getGroupById(act.targetId);
    if(!group) {
      DBG_PRINTF("Schedule %u: group %u gone before sending, skipped\n", act.ruleId, act.targetId);
      return;
    }
    if(isMy) {
      DBG_PRINTF("Schedule %u: group %u -> MY command\n", act.ruleId, act.targetId);
      radioJobs.groupMy(group->getGroupId());
    }
    else if(isTiltOnly) {
      DBG_PRINTF("Schedule %u: group %u -> tilt only %d%%\n", act.ruleId, act.targetId, act.targetTilt);
      radioJobs.groupTiltOnly(group->getGroupId(), (float)act.targetTilt);
    }
    else {
      DBG_PRINTF("Schedule %u: group %u -> %u%%\n", act.ruleId, act.targetId, act.targetPos);
      radioJobs.groupTarget(group->getGroupId(), (float)act.targetPos, act.targetTilt >= 0 ? (float)act.targetTilt : -1.0f);
    }
  }
}
// A My sent to a moving motor stops it, so a My retry waits for a full travel after the previous one.
// The estimate alone is not enough: it does not move for a favorite the board does not know, nor when
// a retry is the first frame the motor receives.
#define MY_RETRY_MARGIN_MS 5000
static uint32_t fullTravel(SomfyShade *shade) {
  uint32_t t = max(shade->upTime, shade->downTime);
  if(shade->tiltType != tilt_types::none) t += max(shade->tiltTimeUp, shade->tiltTimeDown);
  return t;
}
static bool isBusy(SomfyShade *shade) { return !shade->isIdle() || shade->hasPendingTiltStep(); }
// Reliability resends: RTS gives no confirmation, so each attempt compares the estimated position
// with the target and resends only on mismatch. Groups and MY mode (nothing to compare) resend
// blindly.
void ScheduleController::checkVerifications() {
  this->lock();
  uint32_t now = millis();
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    ScheduleRule *rule = &this->schedules[i];
    if(rule->getId() == 255 || rule->verifyAttemptsLeft == 0) continue;
    if(now - rule->verifyWindowStart >= 120000) {
      rule->verifyAttemptsLeft = 0; // 2-minute window over
      continue;
    }
    if(now - rule->lastVerifyAt < rule->verifyInterval) continue;
    bool isMy = (rule->positionMode == schedule_position_mode_t::MY);
    if(isMy) {
      uint32_t travel = 0;
      bool busy = false;
      if(rule->targetType == schedule_target_t::SHADE) {
        if(SomfyShade *shade = somfy.getShadeById(rule->targetId)) { travel = fullTravel(shade); busy = isBusy(shade); }
      }
      else if(SomfyGroup *group = somfy.getGroupById(rule->targetId)) {
        for(uint8_t k = 0; k < SOMFY_MAX_GROUPED_SHADES; k++) {
          SomfyShade *shade = group->linkedShades[k] != 0 ? somfy.getShadeById(group->linkedShades[k]) : nullptr;
          if(!shade || !shade->supportsMyPosition()) continue;
          travel = max(travel, fullTravel(shade));
          busy = busy || isBusy(shade);
        }
      }
      if(now - rule->lastVerifyAt < travel + MY_RETRY_MARGIN_MS) continue;
      // Another command moves it: wait again, without using up the retry.
      if(busy) { rule->lastVerifyAt = now; continue; }
    }
    rule->lastVerifyAt = now;
    rule->verifyAttemptsLeft--;
    bool isTiltOnly = (rule->positionMode == schedule_position_mode_t::TILT_ONLY);
    if(rule->targetType == schedule_target_t::SHADE) {
      SomfyShade *shade = somfy.getShadeById(rule->targetId);
      if(!shade) { rule->verifyAttemptsLeft = 0; continue; }
      if(isMy) {
        DBG_PRINTF("Schedule %u: reliability retry (shade %u, MY command)\n", rule->getId(), rule->targetId);
        radioJobs.shadeRepeatMy(shade->getShadeId());
        continue;
      }
      if(isTiltOnly) {
        if(fabs(shade->currentTiltPos - (float)rule->targetTilt) < 1.0f) {
          rule->verifyAttemptsLeft = 0; // estimated tilt already on target
          continue;
        }
        DBG_PRINTF("Schedule %u: estimated tilt (%.1f%%) != target (%d%%), retrying (tilt only)\n",
          rule->getId(), shade->currentTiltPos, rule->targetTilt);
        radioJobs.shadeTarget(shade->getShadeId(), -1.0f, (float)rule->targetTilt);
        continue;
      }
      if(fabs(shade->currentPos - (float)rule->targetPos) < 1.0f) {
        rule->verifyAttemptsLeft = 0; // estimated position already on target
        continue;
      }
      DBG_PRINTF("Schedule %u: estimated position (%.1f%%) != target (%u%%), retrying command\n",
        rule->getId(), shade->currentPos, rule->targetPos);
      radioJobs.shadeTarget(shade->getShadeId(), (float)rule->targetPos, rule->targetTilt >= 0 ? (float)rule->targetTilt : -1.0f);
    }
    else {
      SomfyGroup *group = somfy.getGroupById(rule->targetId);
      if(!group) { rule->verifyAttemptsLeft = 0; continue; }
      if(isMy) {
        DBG_PRINTF("Schedule %u: reliability retry (group %u, MY command)\n", rule->getId(), rule->targetId);
        radioJobs.groupMy(group->getGroupId(), true);
      }
      else if(isTiltOnly) {
        DBG_PRINTF("Schedule %u: reliability retry (group %u, tilt only)\n", rule->getId(), rule->targetId);
        radioJobs.groupTiltOnly(group->getGroupId(), (float)rule->targetTilt);
      }
      else {
        DBG_PRINTF("Schedule %u: reliability retry (group %u)\n", rule->getId(), rule->targetId);
        radioJobs.groupTarget(group->getGroupId(), (float)rule->targetPos, rule->targetTilt >= 0 ? (float)rule->targetTilt : -1.0f);
      }
    }
  }
  this->unlock();
}
