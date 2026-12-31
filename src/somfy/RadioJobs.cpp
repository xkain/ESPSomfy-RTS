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
#define GROUP_HALT_GUARD_MS 2000

static bool isGroupJob(const radio_job &j) { return j.kind >= radio_job_t::GroupCmd && j.kind <= radio_job_t::GroupSensor; }
static bool isSceneJob(const radio_job &j) { return j.kind == radio_job_t::SceneApply; }
static uint32_t shadeBit(uint8_t id) { return id >= 1 && id <= 32 ? 1UL << (id - 1) : 0; }
static bool isStop(const radio_job &j) {
  if(j.kind == radio_job_t::ShadeHalt || j.kind == radio_job_t::GroupHalt) return true;
  return (j.kind == radio_job_t::ShadeCmd || j.kind == radio_job_t::GroupCmd || j.kind == radio_job_t::ShadeTilt) && j.cmd == somfy_commands::My;
}
static bool isMove(const radio_job &j) {
  if(j.kind == radio_job_t::ShadeTarget || j.kind == radio_job_t::GroupTarget) return true;
  if(j.kind == radio_job_t::GroupEach) return j.cmd == somfy_commands::Up || j.cmd == somfy_commands::Down || j.cmd == somfy_commands::My;
  return (j.kind == radio_job_t::ShadeCmd || j.kind == radio_job_t::GroupCmd) && (j.cmd == somfy_commands::Up || j.cmd == somfy_commands::Down);
}
static bool isTiltMove(const radio_job &j) {
  if(j.kind == radio_job_t::ShadeTiltTarget || j.kind == radio_job_t::ShadeTiltStep || j.kind == radio_job_t::GroupTiltOnly) return true;
  return j.kind == radio_job_t::ShadeTilt && (j.cmd == somfy_commands::Up || j.cmd == somfy_commands::Down);
}
static bool isGroupMove(const radio_job &j) {
  return j.kind == radio_job_t::GroupTarget || j.kind == radio_job_t::GroupTiltOnly
    || (j.kind == radio_job_t::GroupEach && (isMove(j) || j.cmd == somfy_commands::StepUp || j.cmd == somfy_commands::StepDown || j.cmd == somfy_commands::Toggle));
}
static bool isGroupFanOut(const radio_job &j) { return isGroupMove(j) || j.kind == radio_job_t::GroupEach || j.kind == radio_job_t::GroupHalt; }
// Members of g that this pending job has yet to send to, as a mask of device ids.
static uint32_t pendingMembers(const radio_job &j, SomfyGroup *g) {
  uint32_t mask = 0;
  for(uint8_t k = j.cursor; g && k < SOMFY_MAX_GROUPED_SHADES && g->linkedShades[k] != 0; k++)
    if(!(j.skipMask & (1UL << k))) mask |= shadeBit(g->linkedShades[k]);
  return mask;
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
// Mutex held by the caller. A paired group sends a single frame, so its pending start is dropped only
// when every member is being stopped.
void RadioJobQueue::cancelGroupStarts(uint32_t stopped) {
  for(int16_t i = this->len - 1; i >= 0; i--) {
    const radio_job &it = this->items[i];
    if(it.kind != radio_job_t::GroupCmd || !isMove(it)) continue;
    const uint32_t members = pendingMembers(it, somfy.getGroupById(it.id));
    if(members != 0 && (members & ~stopped) == 0) this->removeAt(i);
  }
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
      bool cancel = sameEntity(it, job) && (isMove(it) || isTiltMove(it) || isStop(it) || isGroupMove(it));
      if(!cancel && grp && !isGroupJob(it) && (isMove(it) || isTiltMove(it)) && grp->hasShadeId(it.id)) cancel = true;
      if(cancel) { this->removeAt(i); continue; }
      if(isGroupMove(it) && (grp || !isGroupJob(job))) {
        SomfyGroup *g = somfy.getGroupById(it.id);
        for(uint8_t k = 0; g && k < SOMFY_MAX_GROUPED_SHADES && g->linkedShades[k] != 0; k++)
          if(grp ? grp->hasShadeId(g->linkedShades[k]) : g->linkedShades[k] == job.id) it.skipMask |= (1UL << k);
      }
      if(isSceneJob(it)) {
        if(!isGroupJob(job)) it.skipMask |= shadeBit(job.id);
        else if(grp) for(uint8_t k = 0; k < SOMFY_MAX_GROUPED_SHADES; k++) it.skipMask |= shadeBit(grp->linkedShades[k]);
      }
    }
    if(grp) this->cancelGroupStarts(pendingMembers(radio_job(), grp));
    uint8_t at = 0;
    while(at < this->len && isStop(this->items[at])) at++;
    if(this->len >= RADIO_JOBS_MAX) { this->len--; this->droppedCount++; }
    if(at > this->len) at = this->len;
    this->insertAt(at, job);
    // A group only partly stopped still sends its frame: stop again right after it.
    if(job.kind == radio_job_t::GroupHalt && grp) {
      const uint32_t members = pendingMembers(job, grp);
      for(int16_t i = this->len - 1; i > at && this->len < RADIO_JOBS_MAX; i--) {
        const radio_job &it = this->items[i];
        if(it.kind != radio_job_t::GroupCmd || !isMove(it) || !(pendingMembers(it, somfy.getGroupById(it.id)) & members)) continue;
        job.seq = this->nextSeq++;
        if(this->nextSeq == 0) this->nextSeq = 1;
        this->insertAt(i + 1, job);
        break;
      }
    }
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

static bool memberTakes(const radio_job &job, SomfyShade *shade) {
  if(job.kind == radio_job_t::GroupTiltOnly) return shade->tiltType != tilt_types::none;
  if(job.kind == radio_job_t::GroupHalt) return !shade->isDryContact() && !shade->isIdle();
  if(job.kind != radio_job_t::GroupEach) return true;
  switch(job.cmd) {
    // My toggles a contact or a one-button gate, and stops a moving device: only the others go to My.
    case somfy_commands::My: return shade->supportsMyPosition() && shade->isIdle() && !shade->hasPendingTiltStep();
    case somfy_commands::StepUp:
    case somfy_commands::StepDown: return shade->supportsMyPosition();
    case somfy_commands::Toggle: return shade->isToggle() || shade->shadeType == shade_types::drycontact;
    case somfy_commands::SunFlag:
    case somfy_commands::Flag:
    case somfy_commands::Sensor: return shade->hasSunSensor();
    default: return true;
  }
}
// In a free group, open means on for a contact, whose own scale is 0 = off.
static float memberTarget(SomfyGroup *group, SomfyShade *shade, float pos) { return group->isFree() && shade->isDryContact() ? 100.0f - pos : pos; }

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
  if(!isGroupFanOut(job)) return group->getRemoteAddress();
  for(uint8_t k = job.cursor; k < SOMFY_MAX_GROUPED_SHADES; k++) {
    if(group->linkedShades[k] == 0 || (job.skipMask & (1UL << k))) continue;
    SomfyShade *shade = somfy.getShadeById(group->linkedShades[k]);
    if(!shade) continue;
    // As for ShadeHalt: a member at rest may still have a tilt by steps waiting.
    if(job.kind == radio_job_t::GroupHalt) shade->clearTiltStepPending();
    if(!memberTakes(job, shade)) continue;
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
    if(st.mode == scene_step_mode_t::MY) {
      // My stops a moving motor, and only cancels a tilt by steps still waiting: go to the stored
      // position instead. Not stored, there is nowhere to go and My is sent as before.
      const bool tiltOnly = shade->tiltType == tilt_types::tiltonly;
      const float pos = tiltOnly ? 100.0f : shade->myPos;
      const float tilt = shade->tiltType != tilt_types::none ? shade->myTiltPos : -1.0f;
      const bool waiting = shade->hasPendingTiltStep();
      if((!shade->isIdle() || waiting) && shade->supportsMyPosition() && (tiltOnly ? tilt : pos) >= 0.0f) {
        // Already on its way: a timed move would replace the motor's own favorite, more exact.
        // Not in the wind, whose sensor frames cancel the stop of a timed move but keep its target.
        if(!waiting && !shade->ignoresDown() && shade->target == pos && (tilt < 0.0f || shade->tiltTarget == tilt)) { shade->cancelMySetting(); return; }
        // Just leaving it: moveToTarget() sees no lift move to do and would let the motor run on.
        if(shade->target != pos && shade->currentPos == pos) shade->sendCommand(somfy_commands::My, shade->repeats);
        shade->moveToTarget(pos, tilt);
      }
      else shade->sendCommand(somfy_commands::My, shade->repeats);
    }
    else if(st.mode == scene_step_mode_t::TILT_ONLY) { if(st.tilt >= 0) shade->moveToTarget(shade->currentPos, st.tilt); }
    else shade->moveToTarget(st.pos, shade->tiltType != tilt_types::none && st.tilt >= 0 ? st.tilt : -1.0f);
    return;
  }
  if(!isGroupJob(job)) {
    SomfyShade *shade = somfy.getShadeById(job.id);
    if(!shade) return;
    uint8_t rep = job.repeat == RADIO_REPEAT_DEFAULT ? shade->repeats : job.repeat;
    switch(job.kind) {
      case radio_job_t::ShadeCmd:
        if(job.again) shade->repeatMy();
        else shade->sendCommand(job.cmd, rep, job.stepSize);
        break;
      case radio_job_t::ShadeTarget: shade->moveToTarget(job.pos < 0.0f ? shade->currentPos : job.pos, job.tilt); break;
      case radio_job_t::ShadeTilt: shade->sendTiltCommand(job.cmd); break;
      case radio_job_t::ShadeTiltTarget: shade->cancelMySetting(); shade->moveToTiltTarget(job.pos); break;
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
    if(job.kind == radio_job_t::GroupTarget) shade->moveToTarget(memberTarget(group, shade, job.pos), shade->tiltType != tilt_types::none ? job.tilt : -1.0f);
    else if(job.kind == radio_job_t::GroupHalt) shade->sendCommand(somfy_commands::My, shade->repeats);
    else if(job.kind == radio_job_t::GroupEach) {
      const bool up = job.cmd == somfy_commands::Up;
      rep = job.repeat == RADIO_REPEAT_DEFAULT ? shade->repeats : job.repeat;
      if(job.again) shade->repeatMy();
      else if(job.cmd == somfy_commands::Sensor) { shade->sendSensorCommand(job.windy, job.sunny, rep); shade->emitState(); }
      else if((up || job.cmd == somfy_commands::Down) && (shade->isDryContact() || shade->isToggle())) shade->moveToTarget(memberTarget(group, shade, up ? 0.0f : 100.0f));
      else shade->sendCommand(job.cmd, rep, job.stepSize);
    }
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
  bool fanOut = isGroupFanOut(job) || isSceneJob(job);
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
    if(group) {
      if(job.kind == radio_job_t::GroupHalt) group->haltAt = millis();
      group->updateFlags();
      group->emitState();
    }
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
bool RadioJobQueue::shadeRepeatMy(uint8_t id) {
  radio_job j; j.kind = radio_job_t::ShadeCmd; j.id = id; j.cmd = somfy_commands::My; j.again = true;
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
// Moving, or about to: the start may also come from the whole home, a scene, a device or another group.
bool RadioJobQueue::groupBusy(SomfyGroup *group) {
  bool busy = false;
  const uint32_t members = pendingMembers(radio_job(), group);
  portENTER_CRITICAL(&this->mux);
  for(uint8_t i = 0; i < this->len && !busy; i++) {
    const radio_job &it = this->items[i];
    if(isSceneJob(it)) {
      SomfyScene *scene = scenes.getSceneById(it.id);
      for(uint8_t k = it.cursor; scene && k < SCENE_MAX_STEPS; k++) if(shadeBit(scene->steps[k].shadeId) & members & ~it.skipMask) busy = true;
    }
    else if(!isGroupJob(it)) busy = (isMove(it) || isTiltMove(it)) && (shadeBit(it.id) & members);
    else if(it.id == group->getGroupId()) busy = isGroupMove(it) || isMove(it) || it.kind == radio_job_t::GroupHalt;
    else if(isGroupMove(it) || isMove(it)) busy = (pendingMembers(it, somfy.getGroupById(it.id)) & members) != 0;
  }
  portEXIT_CRITICAL(&this->mux);
  for(uint8_t k = 0; !busy && k < SOMFY_MAX_GROUPED_SHADES && group->linkedShades[k] != 0; k++) {
    SomfyShade *shade = somfy.getShadeById(group->linkedShades[k]);
    if(shade && !shade->isDryContact() && (!shade->isIdle() || shade->hasPendingTiltStep())) busy = true;
  }
  return busy;
}
static bool allMoving(SomfyGroup *group) {
  for(uint8_t k = 0; k < SOMFY_MAX_GROUPED_SHADES && group->linkedShades[k] != 0; k++) {
    SomfyShade *shade = somfy.getShadeById(group->linkedShades[k]);
    if(shade && (shade->isDryContact() || shade->isIdle())) return false;
  }
  return true;
}
bool RadioJobQueue::groupHalt(SomfyGroup *group) {
  group->haltAt = millis();
  radio_job j; j.kind = radio_job_t::GroupHalt; j.id = group->getGroupId();
  return this->push(j);
}
bool RadioJobQueue::groupStop(uint8_t id) {
  SomfyGroup *group = somfy.getGroupById(id);
  if(!group || !group->isFree()) return this->groupCommand(id, somfy_commands::My);
  return this->groupHalt(group);
}
bool RadioJobQueue::groupMy(uint8_t id, bool again) {
  SomfyGroup *group = somfy.getGroupById(id);
  radio_job j; j.id = id; j.cmd = somfy_commands::My; j.again = again;
  j.kind = group && group->isFree() ? radio_job_t::GroupEach : radio_job_t::GroupCmd;
  return this->push(j);
}
bool RadioJobQueue::groupCommand(uint8_t id, somfy_commands cmd, uint8_t repeat, uint8_t stepSize) {
  SomfyGroup *group = somfy.getGroupById(id);
  // Prog goes out with the group address, even from a free group: that is how it becomes paired.
  if(group && group->isFree() && cmd != somfy_commands::Prog) {
    switch(cmd) {
      case somfy_commands::My:
        if(this->groupBusy(group)) return this->groupStop(id);
        // A second tap on Stop, once everything is still, would send the whole group to My.
        if(group->haltAt != 0 && millis() - group->haltAt < GROUP_HALT_GUARD_MS) return true;
        return this->groupMy(id);
      case somfy_commands::Up:
      case somfy_commands::Down:
      case somfy_commands::StepUp:
      case somfy_commands::StepDown:
      case somfy_commands::Toggle:
      case somfy_commands::SunFlag:
      case somfy_commands::Flag: break;
      default: return true;
    }
    radio_job e; e.kind = radio_job_t::GroupEach; e.id = id; e.cmd = cmd; e.repeat = repeat; e.stepSize = stepSize;
    return this->push(e);
  }
  // The My frame of a paired group stops the members that move, but sends those at rest to My.
  if(group && cmd == somfy_commands::My) {
    if(this->groupBusy(group)) { if(!allMoving(group)) return this->groupHalt(group); }
    else if(group->haltAt != 0 && millis() - group->haltAt < GROUP_HALT_GUARD_MS) return true;
  }
  radio_job j; j.kind = radio_job_t::GroupCmd; j.id = id; j.cmd = cmd; j.repeat = repeat; j.stepSize = stepSize;
  return this->push(j);
}
// Full travel of a paired group: one frame starts every motor together, if it means the same thing to
// all of them. Slats are left out: a full travel may also tilt them, which was not tried on a motor.
static bool movesAsOne(SomfyGroup *group) {
  if(group->isFree() || group->linkedShades[0] == 0) return false;
  for(uint8_t k = 0; k < SOMFY_MAX_GROUPED_SHADES && group->linkedShades[k] != 0; k++) {
    SomfyShade *shade = somfy.getShadeById(group->linkedShades[k]);
    if(!shade) continue;
    if(shade->tiltType != tilt_types::none || shade->isDryContact() || shade->isToggle()) return false;
    if(shade->proto != group->proto || shade->flipCommands != group->flipCommands) return false;
    if(shade->ignoresDown()) return false;
  }
  return true;
}
bool RadioJobQueue::groupTarget(uint8_t id, float pos, float tilt) {
  SomfyGroup *group = somfy.getGroupById(id);
  if(group && (pos == 0.0f || pos == 100.0f) && movesAsOne(group)) return this->groupCommand(id, pos == 0.0f ? somfy_commands::Up : somfy_commands::Down);
  radio_job j; j.kind = radio_job_t::GroupTarget; j.id = id; j.pos = pos; j.tilt = tilt;
  return this->push(j);
}
bool RadioJobQueue::groupTiltOnly(uint8_t id, float tilt) {
  radio_job j; j.kind = radio_job_t::GroupTiltOnly; j.id = id; j.tilt = tilt;
  return this->push(j);
}
bool RadioJobQueue::groupSensor(uint8_t id, int8_t windy, int8_t sunny, uint8_t repeat) {
  SomfyGroup *group = somfy.getGroupById(id);
  radio_job j; j.kind = radio_job_t::GroupSensor; j.id = id; j.windy = windy; j.sunny = sunny; j.repeat = repeat;
  if(group && group->isFree()) { j.kind = radio_job_t::GroupEach; j.cmd = somfy_commands::Sensor; }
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
  uint32_t stopped = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade &shade = somfy.shades[i];
    uint8_t id = shade.getShadeId();
    if(id == 255 || (roomId != 255 && shade.roomId != roomId)) continue;
    radio_job j; j.id = id;
    if(cmd == somfy_commands::My) { j.kind = radio_job_t::ShadeHalt; stopped |= shadeBit(id); }
    else if(isHomeType(shade.shadeType)) { j.kind = radio_job_t::ShadeCmd; j.cmd = cmd; }
    else continue;
    if(!this->push(j)) refused++;
  }
  if(stopped != 0) {
    portENTER_CRITICAL(&this->mux);
    this->cancelGroupStarts(stopped);
    portEXIT_CRITICAL(&this->mux);
  }
  return refused;
}
