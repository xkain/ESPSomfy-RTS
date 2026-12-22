// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef SCHEDULE_H
#define SCHEDULE_H
#include <time.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include "ConfigSettings.h"
#include "web/WResp.h"

#define SOMFY_MAX_SCHEDULES 32

enum class schedule_target_t : uint8_t { SHADE = 0, GROUP = 1, SCENE = 2 };
// POSITION: go to targetPos (%) and targetTilt if any. MY: send the real RTS "My" command (favorite
// position stored in the receiver), so it follows a later change of that favorite. TILT_ONLY: only
// targetTilt; moveToTarget() is given the CURRENT position, so it picks Up/Down from the tilt alone.
enum class schedule_position_mode_t : uint8_t { POSITION = 0, MY = 1, TILT_ONLY = 2 };
// SUNRISE/SUNSET are recomputed once a day from settings.geoLat/geoLon (SunCalc), shifted by the
// signed sunOffset minutes. Without a location, or on a polar day/night, the rule is skipped
// (ScheduleController::_getEffectiveTime).
enum class schedule_time_ref_t : uint8_t { CLOCK = 0, SUNRISE = 1, SUNSET = 2 };

// One rule = one trigger (days + time + target position). Several rules may target the same
// device or group to chain moves within a day.
class ScheduleRule {
  protected:
    uint8_t id = 255; // 255 = free slot, same as shadeId/groupId
  public:
    char name[21] = "";
    // bit0=Sunday ... bit6=Saturday, matching struct tm::tm_wday so no conversion is needed.
    uint8_t dayMask = 0;
    uint8_t hour = 0;   // 0-23
    uint8_t minute = 0; // 0-59
    schedule_target_t targetType = schedule_target_t::SHADE;
    uint8_t targetId = 255;
    uint8_t targetPos = 0;  // 0-100 (%), only used when positionMode == POSITION
    int8_t targetTilt = -1; // -1 = not applicable
    schedule_position_mode_t positionMode = schedule_position_mode_t::POSITION;
    // CLOCK uses hour/minute. SUNRISE/SUNSET ignore them and use the day's sun time plus sunOffset
    // (signed minutes). See ScheduleController::_getEffectiveTime.
    schedule_time_ref_t timeRef = schedule_time_ref_t::CLOCK;
    int16_t sunOffset = 0;
    bool enabled = true;
    // Reliability resends after the trigger (0 = off), spread over 2 minutes. RTS is one-way, so
    // each resend compares the estimated position (SomfyShade::currentPos) with targetPos and only
    // resends on mismatch. For a group (no single position) resends are blind.
    uint8_t retries = 0;
    // RAM only, never persisted: minute of the last trigger, so the check (every ~30 s) does not
    // fire twice within the same minute.
    int32_t lastTriggeredMinuteKey = -1;
    // Epoch of the last trigger, 0 = none since boot. RAM only.
    uint32_t lastRunEpoch = 0;
    // RAM state of the current resend cycle (ScheduleController::checkVerifications).
    uint8_t verifyAttemptsLeft = 0;
    uint32_t verifyWindowStart = 0;
    uint32_t lastVerifyAt = 0;
    uint32_t verifyInterval = 0;

    void setId(uint8_t v) { this->id = v; }
    uint8_t getId() { return this->id; }
    void clear();
    void sanitize();   // clamps a record read back from file
    int8_t validateJSON(JsonObject &obj);
    int8_t fromJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
};

class ScheduleController {
  protected:
    uint32_t lastCommit = 0;
    uint32_t lastCheck = 0;
    uint32_t lastVerifyCheck = 0;
    // Move captured by checkSchedules() under the lock and executed AFTER releasing it. The rule is
    // never dereferenced outside the lock: /saveSchedule or /deleteSchedule (async_tcp) may change
    // or delete it meanwhile.
    struct pending_action_t {
      uint8_t ruleId;
      schedule_target_t targetType;
      uint8_t targetId;
      schedule_position_mode_t positionMode;
      uint8_t targetPos;
      int8_t targetTilt;
    };
    struct mqtt_rule_t {
      uint8_t id;
      char name[21];
      bool enabled;
      schedule_target_t targetType;
      uint8_t targetId;
      uint8_t dayMask;
      uint8_t hour;
      uint8_t minute;
      schedule_time_ref_t timeRef;
      int16_t sunOffset;
      schedule_position_mode_t positionMode;
      uint8_t targetPos;
      int8_t targetTilt;
      uint8_t retries;
      bool hasEffective;
      uint8_t effHour;
      uint8_t effMinute;
      uint32_t lastRunEpoch;
    };
    uint32_t _mqttDirty = 0;
    uint32_t _mqttPublished = 0;
    bool _mqttIndexDirty = false;
    uint32_t _lastMqttPub = 0;
    bool _snapshotRule(uint8_t id, mqtt_rule_t &snap);
    void _publishRule(const mqtt_rule_t &snap);
    void _unpublishRule(uint8_t id);
    void _publishIndex();
    void _processMqtt();
    void _publishLastRun(uint8_t id, uint32_t epoch);
    void _publishRuleDisco(const mqtt_rule_t &snap);
    void _unpublishRuleDisco(uint8_t id);
    // WebSocket "scheduleState"/"scheduleRemoved", independent of MQTT (_processMqtt() is throttled
    // and a no-op when disconnected): socket-only clients such as the HA integration rely on it.
    void _emitScheduleState(uint8_t id);
    void checkSchedules();
    void executeAction(const pending_action_t &act);
    void checkVerifications();
    // Today's sunrise/sunset in LOCAL minutes since midnight (-1 = unavailable: no location or
    // polar day/night), recomputed once per tm_yday (_recomputeSolarTimes). _solarCacheTZ/Lat/Lon
    // catch a time zone or location change during the day; otherwise the cache keeps the old
    // values until the next day and a solar rule may target a time already past.
    int16_t _sunriseLocalMin = -1;
    int16_t _sunsetLocalMin = -1;
    int16_t _solarCacheYday = -1;
    char _solarCacheTZ[64] = "";
    float _solarCacheLat = 999.0f;
    float _solarCacheLon = 999.0f;
    void _recomputeSolarTimes(const struct tm &dt);
    bool _getEffectiveTime(ScheduleRule *rule, uint8_t &hour, uint8_t &minute);
    // Guards schedules[]/isDirty/schedules.cfg between async_tcp (HTTP handlers /addSchedule,
    // /saveSchedule...) and loop() on loopTask. See lock()/unlock().
    SemaphoreHandle_t _mutex = nullptr;
    TaskHandle_t _ownerTask = nullptr;  // loopTask, the only writer of schedules.cfg (see commit())
  public:
    bool isDirty = false;
    ScheduleRule schedules[SOMFY_MAX_SCHEDULES];
    bool begin();
    void loop();
    void commit();
    uint8_t scheduleCount();
    uint8_t getNextScheduleId();
    ScheduleRule *addSchedule();
    ScheduleRule *addSchedule(JsonObject &obj);
    ScheduleRule *getScheduleById(uint8_t id);
    bool deleteSchedule(uint8_t id);
    uint8_t deleteSchedulesForTarget(schedule_target_t targetType, uint8_t targetId);
    void toJSONSchedules(JsonFormatter &json);
    // Rule + nextTime + lastRun; the caller holds the lock.
    void toJSONSchedule(JsonFormatter &json, ScheduleRule &rule);
    // Recursive: commit()/addSchedule() lock themselves, and WebShadesRest::handleSaveSchedule (the
    // only external mutator of a ScheduleRule*) wraps getScheduleById()+fromJSON()+commit() in one lock.
    void lock();
    void unlock();
    void markMqttResync();
    void markMqttDirty(uint8_t id);
    void unpublishDisco();
};
#endif
