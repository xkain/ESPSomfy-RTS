// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include "RadioJobs.h"
#include "Somfy.h"
#include "Sockets.h"

extern SomfyShadeController somfy;
extern SceneController scenes;
extern SocketEmitter sockEmit;
RadioJobQueue radioJobs;

#define RX_WAIT_MAX_MS 300

static bool isGroupJob(const radio_job &j) { return j.kind >= radio_job_t::GroupCmd && j.kind <= radio_job_t::GroupSensor; }
static bool isSceneJob(const radio_job &j) { return j.kind == radio_job_t::SceneApply; }
static uint32_t shadeBit(uint8_t id) { return id >= 1 && id <= 32 ? 1UL << (id - 1) : 0; }
static bool isStop(const radio_job &j) {
  if(j.kind == radio_job_t::ShadeHalt) return true;
  return (j.kind == radio_job_t::ShadeCmd || j.kind == radio_job_t::GroupCmd || j.kind == radio_job_t::ShadeTilt) && j.cmd == somfy_commands::My;
}
static bool isMove(const radio_job &j) {
  if(j.kind == radio_job_t::ShadeTarget || j.kind == radio_job_t::GroupTarget) return true;
  return (j.kind == radio_job_t::ShadeCmd || j.kind == radio_job_t::GroupCmd) && (j.cmd == somfy_commands::Up || j.cmd == somfy_commands::Down);
}
static bool isTiltMove(const radio_job &j) {
  if(j.kind == radio_job_t::ShadeTiltTarget || j.kind == radio_job_t::ShadeTiltStep || j.kind == radio_job_t::GroupTiltOnly) return true;
  return j.kind == radio_job_t::ShadeTilt && (j.cmd == somfy_commands::Up || j.cmd == somfy_commands::Down);
}
static bool sameEntity(const radio_job &a, const radio_job &b) { return a.id == b.id && isGroupJob(a) == isGroupJob(b) && isSceneJob(a) == isSceneJob(b); }

void RadioJobQueue::insertAt(uint8_t at, const radio_job &job) {
  for(uint8_t i = this->len; i > at; i--) this->items[i] = this->items[i - 1];
  this->items[at] = job;
  this->len++;
}
void RadioJobQueue::removeAt(uint8_t at) {
  for(uint8_t i = at; i + 1 < this->len; i++) this->items[i] = this->items[i + 1];
  this->len--;
}
int8_t RadioJobQueue::indexOf(uint16_t seq) {
  for(uint8_t i = 0; i < this->len; i++) if(this->items[i].seq == seq) return i;
  return -1;
}
uint8_t RadioJobQueue::pending() {
  portENTER_CRITICAL(&this->mux);
  uint8_t n = this->len;
  portEXIT_CRITICAL(&this->mux);
  return n;
}

bool RadioJobQueue::push(const radio_job &src) {
  radio_job job = src;
  bool ok = true;
  portENTER_CRITICAL(&this->mux);
  job.seq = this->nextSeq++;
  if(this->nextSeq == 0) this->nextSeq = 1;
  if(isStop(job)) {
    SomfyGroup *grp = isGroupJob(job) ? somfy.getGroupById(job.id) : nullptr;
    for(int16_t i = this->len - 1; i >= 0; i--) {
      radio_job &it = this->items[i];
      bool cancel = sameEntity(it, job) && (isMove(it) || isTiltMove(it) || isStop(it));
      if(!cancel && grp && !isGroupJob(it) && (isMove(it) || isTiltMove(it)) && grp->hasShadeId(it.id)) cancel = true;
      if(cancel) { this->removeAt(i); continue; }
      if(!isGroupJob(job) && (it.kind == radio_job_t::GroupTarget || it.kind == radio_job_t::GroupTiltOnly)) {
        SomfyGroup *g = somfy.getGroupById(it.id);
        if(g) for(uint8_t k = 0; k < SOMFY_MAX_GROUPED_SHADES; k++) if(g->linkedShades[k] == job.id) it.skipMask |= (1UL << k);
      }
      if(isSceneJob(it)) {
        if(!isGroupJob(job)) it.skipMask |= shadeBit(job.id);
        else if(grp) for(uint8_t k = 0; k < SOMFY_MAX_GROUPED_SHADES; k++) it.skipMask |= shadeBit(grp->linkedShades[k]);
      }
    }
    uint8_t at = 0;
    while(at < this->len && isStop(this->items[at])) at++;
    if(this->len >= RADIO_JOBS_MAX) { this->len--; this->droppedCount++; }
    if(at > this->len) at = this->len;
    this->insertAt(at, job);
  }
  else {
    int8_t same = -1;
    if(isMove(job) || isTiltMove(job) || isSceneJob(job)) {
      for(uint8_t i = 0; i < this->len; i++) {
        const radio_job &it = this->items[i];
        if(sameEntity(it, job) && isMove(it) == isMove(job) && isTiltMove(it) == isTiltMove(job)) { same = i; break; }
      }
    }
    // A tilt by steps that waited for its motor is older than any tilt job of the same shade still
    // waiting: that job wins, and clears the waiting tilt when it runs.
    if(same >= 0 && job.kind == radio_job_t::ShadeTiltStep) {}
    else if(same >= 0) this->items[same] = job;
    else if(this->len >= RADIO_JOBS_MAX) { this->droppedCount++; ok = false; }
    else this->items[this->len++] = job;
  }
  portEXIT_CRITICAL(&this->mux);
  return ok;
}

uint32_t RadioJobQueue::nextAddress(radio_job &job, uint8_t &member) {
  member = 255;
  if(job.kind == radio_job_t::RawFrame) return job.address;
  if(isSceneJob(job)) {
    uint32_t addr = 0;
    scenes.lock();
    SomfyScene *scene = scenes.getSceneById(job.id);
    for(uint8_t k = job.cursor; scene && k < SCENE_MAX_STEPS && scene->steps[k].shadeId != 0; k++) {
      const scene_step_t &st = scene->steps[k];
      if(job.skipMask & shadeBit(st.shadeId)) continue;
      SomfyShade *shade = somfy.getShadeById(st.shadeId);
      if(!shade) continue;
      this->sceneStep = st;
      member = k;
      addr = shade->getRemoteAddress();
      break;
    }
    scenes.unlock();
    return addr;
  }
  if(!isGroupJob(job)) {
    SomfyShade *shade = somfy.getShadeById(job.id);
    if(!shade) return 0;
    // A Stop also drops a tilt by steps waiting for the motor, and must not transmit when the motor
    // is at rest: a My would send it to its favorite position.
    if(job.kind == radio_job_t::ShadeHalt) shade->clearTiltStepPending();
    if(job.kind == radio_job_t::ShadeHalt && shade->isIdle()) return 0;
    if(job.kind == radio_job_t::ShadeTiltStep && !shade->hasPendingTiltStep()) return 0;
    return shade->getRemoteAddress();
  }
  SomfyGroup *group = somfy.getGroupById(job.id);
  if(!group) return 0;
  if(job.kind != radio_job_t::GroupTarget && job.kind != radio_job_t::GroupTiltOnly) return group->getRemoteAddress();
  for(uint8_t k = job.cursor; k < SOMFY_MAX_GROUPED_SHADES; k++) {
    if(group->linkedShades[k] == 0 || (job.skipMask & (1UL << k))) continue;
    SomfyShade *shade = somfy.getShadeById(group->linkedShades[k]);
    if(!shade) continue;
    if(job.kind == radio_job_t::GroupTiltOnly && shade->tiltType == tilt_types::none) continue;
    member = k;
    return shade->getRemoteAddress();
  }
  return 0;
}

void RadioJobQueue::run(radio_job &job, uint8_t member) {
  if(job.kind == radio_job_t::RawFrame) {
    somfy_frame_t frame;
    frame.remoteAddress = job.address;
    frame.cmd = job.cmd;
    frame.rollingCode = job.rcode;
    frame.encKey = job.encKey;
    somfy.sendFrame(frame, job.repeat);
    return;
  }
  if(isSceneJob(job)) {
    const scene_step_t &st = this->sceneStep;
    SomfyShade *shade = somfy.getShadeById(st.shadeId);
    if(!shade) return;
    if(st.mode == scene_step_mode_t::MY) shade->sendCommand(somfy_commands::My, shade->repeats);
    else if(st.mode == scene_step_mode_t::TILT_ONLY) { if(st.tilt >= 0) shade->moveToTarget(shade->currentPos, st.tilt); }
    else shade->moveToTarget(st.pos, shade->tiltType != tilt_types::none && st.tilt >= 0 ? st.tilt : -1.0f);
    return;
  }
  if(!isGroupJob(job)) {
    SomfyShade *shade = somfy.getShadeById(job.id);
    if(!shade) return;
    uint8_t rep = job.repeat == RADIO_REPEAT_DEFAULT ? shade->repeats : job.repeat;
    switch(job.kind) {
      case radio_job_t::ShadeCmd: shade->sendCommand(job.cmd, rep, job.stepSize); break;
      case radio_job_t::ShadeTarget: shade->moveToTarget(job.pos < 0.0f ? shade->currentPos : job.pos, job.tilt); break;
      case radio_job_t::ShadeTilt: shade->sendTiltCommand(job.cmd); break;
      case radio_job_t::ShadeTiltTarget: shade->moveToTiltTarget(job.pos); break;
      case radio_job_t::ShadeTiltStep: shade->sendPendingTiltStep(); break;
      case radio_job_t::ShadeSensor: shade->sendSensorCommand(job.windy, job.sunny, rep); shade->emitState(); break;
      case radio_job_t::ShadeHalt: if(!shade->isIdle()) shade->sendCommand(somfy_commands::My, rep); break;
      default: break;
    }
    return;
  }
  SomfyGroup *group = somfy.getGroupById(job.id);
  if(!group) return;
  uint8_t rep = job.repeat == RADIO_REPEAT_DEFAULT ? group->repeats : job.repeat;
  if(job.kind == radio_job_t::GroupCmd) group->sendCommand(job.cmd, rep, job.stepSize);
  else if(job.kind == radio_job_t::GroupSensor) { group->sendSensorCommand(job.windy, job.sunny, rep); group->emitState(); }
  else if(member < SOMFY_MAX_GROUPED_SHADES) {
    SomfyShade *shade = somfy.getShadeById(group->linkedShades[member]);
    if(!shade) return;
    if(job.kind == radio_job_t::GroupTarget) shade->moveToTarget(job.pos, shade->tiltType != tilt_types::none ? job.tilt : -1.0f);
    else shade->moveToTarget(shade->currentPos, job.tilt);
  }
}

void RadioJobQueue::loop() {
  portENTER_CRITICAL(&this->mux);
  bool empty = this->len == 0;
  radio_job job;
  if(!empty) job = this->items[0];
  portEXIT_CRITICAL(&this->mux);
  if(empty) return;
  if(somfy.transceiver.rxBusy()) {
    if(this->rxWaitSince == 0) this->rxWaitSince = millis();
    if(millis() - this->rxWaitSince < RX_WAIT_MAX_MS) return;
  }
  this->rxWaitSince = 0;
  uint8_t member;
  uint32_t addr = this->nextAddress(job, member);
  bool fanOut = job.kind == radio_job_t::GroupTarget || job.kind == radio_job_t::GroupTiltOnly || isSceneJob(job);
  if(addr != 0) {
    if(addr != this->lastAddr && millis() - this->lastEndMs < somfy.transceiver.config.txGap) return;
    this->run(job, member);
    this->lastAddr = addr;
    this->lastEndMs = millis();
    if(isSceneJob(job)) this->emitSceneProgress(job.id, member + 1, false);
  }
  else if(isSceneJob(job)) this->emitSceneProgress(job.id, 0, true);
  else if(fanOut) {
    SomfyGroup *group = somfy.getGroupById(job.id);
    if(group) { group->updateFlags(); group->emitState(); }
  }
  portENTER_CRITICAL(&this->mux);
  int8_t i = this->indexOf(job.seq);
  if(i >= 0) {
    if(fanOut && addr != 0) this->items[i].cursor = member + 1;
    else this->removeAt(i);
  }
  portEXIT_CRITICAL(&this->mux);
}

bool RadioJobQueue::shadeCommand(uint8_t id, somfy_commands cmd, uint8_t repeat, uint8_t stepSize) {
  radio_job j; j.kind = radio_job_t::ShadeCmd; j.id = id; j.cmd = cmd; j.repeat = repeat; j.stepSize = stepSize;
  return this->push(j);
}
bool RadioJobQueue::shadeTarget(uint8_t id, float pos, float tilt) {
  radio_job j; j.kind = radio_job_t::ShadeTarget; j.id = id; j.pos = pos; j.tilt = tilt;
  return this->push(j);
}
bool RadioJobQueue::shadeTilt(uint8_t id, somfy_commands cmd) {
  radio_job j; j.kind = radio_job_t::ShadeTilt; j.id = id; j.cmd = cmd;
  return this->push(j);
}
bool RadioJobQueue::shadeTiltTarget(uint8_t id, float tilt) {
  radio_job j; j.kind = radio_job_t::ShadeTiltTarget; j.id = id; j.pos = tilt;
  return this->push(j);
}
bool RadioJobQueue::shadeTiltStep(uint8_t id) {
  radio_job j; j.kind = radio_job_t::ShadeTiltStep; j.id = id;
  return this->push(j);
}
bool RadioJobQueue::shadeSensor(uint8_t id, int8_t windy, int8_t sunny, uint8_t repeat) {
  radio_job j; j.kind = radio_job_t::ShadeSensor; j.id = id; j.windy = windy; j.sunny = sunny; j.repeat = repeat;
  return this->push(j);
}
bool RadioJobQueue::groupCommand(uint8_t id, somfy_commands cmd, uint8_t repeat, uint8_t stepSize) {
  radio_job j; j.kind = radio_job_t::GroupCmd; j.id = id; j.cmd = cmd; j.repeat = repeat; j.stepSize = stepSize;
  return this->push(j);
}
bool RadioJobQueue::groupTarget(uint8_t id, float pos, float tilt) {
  radio_job j; j.kind = radio_job_t::GroupTarget; j.id = id; j.pos = pos; j.tilt = tilt;
  return this->push(j);
}
bool RadioJobQueue::groupTiltOnly(uint8_t id, float tilt) {
  radio_job j; j.kind = radio_job_t::GroupTiltOnly; j.id = id; j.tilt = tilt;
  return this->push(j);
}
bool RadioJobQueue::groupSensor(uint8_t id, int8_t windy, int8_t sunny, uint8_t repeat) {
  radio_job j; j.kind = radio_job_t::GroupSensor; j.id = id; j.windy = windy; j.sunny = sunny; j.repeat = repeat;
  return this->push(j);
}
bool RadioJobQueue::sceneApply(uint8_t id) {
  radio_job j; j.kind = radio_job_t::SceneApply; j.id = id;
  return this->push(j);
}
void RadioJobQueue::emitSceneProgress(uint8_t id, uint8_t step, bool done) {
  scenes.lock();
  SomfyScene *scene = scenes.getSceneById(id);
  uint8_t steps = scene ? scene->stepCount() : 0;
  scenes.unlock();
  JsonSockEvent *json = sockEmit.beginEmit("sceneProgress");
  json->beginObject();
  json->addElem("sceneId", id);
  json->addElem("step", done ? steps : step);
  json->addElem("steps", steps);
  json->addElem("done", done);
  json->endObject();
  sockEmit.endEmit();
}
bool RadioJobQueue::rawFrame(uint32_t address, somfy_commands cmd, uint16_t rcode, uint8_t encKey, uint8_t repeat) {
  radio_job j; j.kind = radio_job_t::RawFrame; j.address = address; j.cmd = cmd; j.rcode = rcode; j.encKey = encKey; j.repeat = repeat;
  return this->push(j);
}

static bool isHomeType(shade_types t) {
  return t == shade_types::roller || t == shade_types::blind || t == shade_types::ldrapery
    || t == shade_types::shutter || t == shade_types::rdrapery || t == shade_types::cdrapery;
}
uint8_t RadioJobQueue::homeCommand(somfy_commands cmd, uint8_t roomId) {
  uint8_t refused = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade &shade = somfy.shades[i];
    uint8_t id = shade.getShadeId();
    if(id == 255 || (roomId != 255 && shade.roomId != roomId)) continue;
    radio_job j; j.id = id;
    if(cmd == somfy_commands::My) j.kind = radio_job_t::ShadeHalt;
    else if(isHomeType(shade.shadeType)) { j.kind = radio_job_t::ShadeCmd; j.cmd = cmd; }
    else continue;
    if(!this->push(j)) refused++;
  }
  return refused;
}
