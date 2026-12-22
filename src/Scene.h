// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef SCENE_H
#define SCENE_H
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/semphr.h>
#include <ArduinoJson.h>
#include "web/WResp.h"

#define SOMFY_MAX_SCENES 16
#define SCENE_MAX_STEPS 32

#define SCENE_FLAG_DASH 0x01
#define SCENE_FLAG_CONFIRM 0x02

// Same values as schedule_position_mode_t.
enum class scene_step_mode_t : uint8_t { POSITION = 0, MY = 1, TILT_ONLY = 2 };

struct scene_step_t {
  uint8_t shadeId = 0; // 0 = empty
  scene_step_mode_t mode = scene_step_mode_t::POSITION;
  uint8_t pos = 0;
  int8_t tilt = -1;
};

// Steps are kept packed from index 0: the first empty one ends the list.
class SomfyScene {
  protected:
    uint8_t id = 255;
  public:
    char name[21] = "";
    uint8_t roomId = 0;
    uint8_t flags = SCENE_FLAG_DASH;
    uint8_t sortOrder = 0;
    scene_step_t steps[SCENE_MAX_STEPS];

    void setId(uint8_t v) { this->id = v; }
    uint8_t getId() { return this->id; }
    void clear();
    void sanitize();
    uint8_t stepCount();
    bool removeShade(uint8_t shadeId);
    int8_t fromJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
};

class SceneController {
  protected:
    uint32_t lastCommit = 0;
    SemaphoreHandle_t _mutex = nullptr;
    TaskHandle_t _ownerTask = nullptr;
    uint16_t _mqttDirty = 0;
    uint16_t _mqttPublished = 0;
    bool _mqttIndexDirty = false;
    uint32_t _lastMqttPub = 0;
    void _processMqtt();
    void _publishDisco(uint8_t id, const char *name);
    void _unpublishDisco(uint8_t id);
  public:
    bool isDirty = false;
    SomfyScene scenes[SOMFY_MAX_SCENES];
    bool begin();
    void loop();
    void commit();
    uint8_t sceneCount();
    uint8_t getNextSceneId();
    SomfyScene *addScene();
    SomfyScene *getSceneById(uint8_t id);
    bool deleteScene(uint8_t id);
    uint8_t removeShade(uint8_t shadeId);
    void clearRoom(uint8_t roomId);
    void lock();
    void unlock();
    void markMqttResync();
    void unpublishDisco();
};
#endif
