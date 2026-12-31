// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef SOMFY_RADIO_JOBS_H
#define SOMFY_RADIO_JOBS_H
#include <Arduino.h>
#include "SomfyRadioCodec.h"
#include "Scene.h"

#define RADIO_JOBS_MAX 32
#define RADIO_REPEAT_DEFAULT 255

enum class radio_job_t : uint8_t {
  ShadeCmd, ShadeTarget, ShadeTilt, ShadeTiltTarget, ShadeSensor, ShadeHalt, RawFrame,
  GroupCmd, GroupTarget, GroupTiltOnly, GroupEach, GroupHalt, GroupSensor, SceneApply,
  // Tilt by steps that waited for the motor to come to rest (SomfyShade::checkMovement()). Carries
  // no target: it sends what the shade still has waiting, so clearing that also cancels the job.
  ShadeTiltStep,
  ShadeMy
};

class SomfyGroup;

struct radio_job {
  radio_job_t kind = radio_job_t::ShadeCmd;
  uint8_t id = 255;
  somfy_commands cmd = somfy_commands::My;
  uint8_t repeat = RADIO_REPEAT_DEFAULT;
  uint8_t stepSize = 0;
  bool again = false;   // My only: reliability repeat, see SomfyShade::repeatMy()
  int8_t windy = -1;
  int8_t sunny = -1;
  uint8_t cursor = 0;
  uint16_t seq = 0;
  uint16_t rcode = 0;
  uint8_t encKey = 0xA7;
  uint32_t address = 0;
  uint32_t skipMask = 0;
  float pos = -1.0f;
  float tilt = -1.0f;
};

class RadioJobQueue {
  public:
    bool shadeCommand(uint8_t id, somfy_commands cmd, uint8_t repeat = RADIO_REPEAT_DEFAULT, uint8_t stepSize = 0);
    bool shadeRepeatMy(uint8_t id);
    bool shadeGoToMy(uint8_t id);
    bool shadeTarget(uint8_t id, float pos, float tilt = -1.0f);
    bool shadeTilt(uint8_t id, somfy_commands cmd);
    bool shadeTiltTarget(uint8_t id, float tilt);
    bool shadeTiltStep(uint8_t id);
    bool shadeSensor(uint8_t id, int8_t windy, int8_t sunny, uint8_t repeat);
    bool groupCommand(uint8_t id, somfy_commands cmd, uint8_t repeat = RADIO_REPEAT_DEFAULT, uint8_t stepSize = 0);
    bool groupStop(uint8_t id);
    bool groupMy(uint8_t id, bool again = false);
    bool groupTarget(uint8_t id, float pos, float tilt = -1.0f);
    bool groupTiltOnly(uint8_t id, float tilt);
    bool groupSensor(uint8_t id, int8_t windy, int8_t sunny, uint8_t repeat);
    uint8_t homeCommand(somfy_commands cmd, uint8_t roomId);
    bool sceneApply(uint8_t id);
    bool rawFrame(uint32_t address, somfy_commands cmd, uint16_t rcode, uint8_t encKey, uint8_t repeat);
    void loop();
    uint8_t pending();
    uint32_t dropped() { return this->droppedCount; }
    // Every frame sent, in or outside the queue: the gap to the next device is counted from it.
    void frameSent(uint32_t addr) { this->lastAddr = addr; this->lastEndMs = millis(); }
  private:
    radio_job items[RADIO_JOBS_MAX];
    uint8_t len = 0;
    uint32_t lastAddr = 0;
    uint32_t lastEndMs = 0;
    uint32_t droppedCount = 0;
    uint32_t rxWaitSince = 0;
    uint16_t nextSeq = 1;
    scene_step_t sceneStep;
    portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
    bool push(const radio_job &job);
    void insertAt(uint8_t at, const radio_job &job);
    void removeAt(uint8_t at);
    int8_t indexOf(uint16_t seq);
    void cancelGroupStarts(uint32_t stopped);
    bool groupBusy(SomfyGroup *group);
    bool groupHalt(SomfyGroup *group);
    uint32_t nextAddress(radio_job &job, uint8_t &member);
    void run(radio_job &job, uint8_t member);
    void emitSceneProgress(uint8_t id, uint8_t step, bool done);
};

extern RadioJobQueue radioJobs;
#endif
