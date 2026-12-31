// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include "ConfigSettings.h"
#include "Somfy.h"
#include "Sockets.h"

// Turns a radio frame (processFrame) or a software command (processInternalCommand: web,
// schedule, MQTT) into target/tiltTarget, then hands over to setMovement() (SomfyPositioning.cpp).
// processWaitingFrame() decides commands that need a delay first, e.g. a short "My" press versus a
// long press that stores the favorite position.

extern SomfyShadeController somfy;
extern ConfigSettings settings;
extern SocketEmitter sockEmit;

void SomfyShade::processWaitingFrame() {
  if(this->shadeId == 255) {
    this->lastFrame.await = 0;
    return;
  }
  if(this->lastFrame.processed) return;
  if(this->lastFrame.await > 0 && (int32_t)(millis() - this->lastFrame.await) >= 0) {
    somfy_commands cmd = this->transformCommand(this->lastFrame.cmd);
    switch(cmd) {
      case somfy_commands::StepUp:
          this->lastFrame.processed = true;
          // Simply move the shade up by 1%.
          if(this->currentPos > 0) {
            this->p_target(floor(this->currentPos) - 1);
            this->setMovement(-1);
            this->emitCommand(cmd, "remote", this->lastFrame.remoteAddress);
          }
          break;
      case somfy_commands::StepDown:
          this->lastFrame.processed = true;
          // Simply move the shade down by 1%.
          if(this->currentPos < 100) {
            this->p_target(floor(this->currentPos) + 1);
            this->setMovement(1);
            this->emitCommand(cmd, "remote", this->lastFrame.remoteAddress);
          }
          break;
      case somfy_commands::Down:
      case somfy_commands::Up:
        if(this->tiltType == tilt_types::tiltmotor) {
          if(this->lastFrame.repeats >= TILT_REPEATS) {
            int8_t dir = cmd == somfy_commands::Up ? -1 : 1;
            this->p_tiltTarget(dir > 0 ? 100.0f : 0.0f);
            this->setTiltMovement(dir);
            this->lastFrame.processed = true;
            DBG_PRINT(this->name);
            DBG_PRINT(" Processing tilt ");
            DBG_PRINT(translateSomfyCommand(this->lastFrame.cmd));
            DBG_PRINT(" after ");
            DBG_PRINT(this->lastFrame.repeats);
            DBG_PRINTLN(" repeats");
            this->emitCommand(cmd, "remote", this->lastFrame.remoteAddress);
          }
          else {
            int8_t dir = cmd == somfy_commands::Up ? -1 : 1;
            this->p_target(dir > 0 ? 100 : 0);
            this->setMovement(dir);
            this->lastFrame.processed = true;
            this->emitCommand(cmd, "remote", this->lastFrame.remoteAddress);
          }
        }
        else if(this->tiltType == tilt_types::euromode) {
          if(this->lastFrame.repeats >= TILT_REPEATS) {
            int8_t dir = cmd == somfy_commands::Up ? -1 : 1;
            this->p_target(dir > 0 ? 100.0f : 0.0f);
            this->setMovement(dir);
            this->lastFrame.processed = true;
            DBG_PRINT(this->name);
            DBG_PRINT(" Processing ");
            DBG_PRINT(translateSomfyCommand(this->lastFrame.cmd));
            DBG_PRINT(" after ");
            DBG_PRINT(this->lastFrame.repeats);
            DBG_PRINTLN(" repeats");
            this->emitCommand(cmd, "remote", this->lastFrame.remoteAddress);
          }
          else {
            int8_t dir = cmd == somfy_commands::Up ? -1 : 1;
            this->p_tiltTarget(dir > 0 ? 100 : 0);
            this->setTiltMovement(dir);
            this->lastFrame.processed = true;
            this->emitCommand(cmd, "remote", this->lastFrame.remoteAddress);
          }
        }
        break;
      case somfy_commands::My:
        if(this->lastFrame.repeats >= SETMY_REPEATS && this->isIdle()) {
          const bool tiltOnly = this->tiltType == tilt_types::tiltonly;
          const bool sameLift = tiltOnly || floor(this->myPos) == floor(this->currentPos);
          const bool sameTilt = floor(this->myTiltPos) == floor(this->currentTiltPos) || (!tiltOnly && this->myTiltPos < 0.0f);
          if(sameLift && sameTilt) {
            // We are clearing it.
            this->p_myPos(-1);
            this->p_myTiltPos(-1);
          }
          else {
            this->p_myPos(this->currentPos);
            this->p_myTiltPos(this->currentTiltPos);
          }
          this->commitMyPosition();
          this->lastFrame.processed = true;
          this->emitState();
        }
        else if(this->isIdle()) {
          if(this->simMy())
            this->moveToMyPosition(); // Call out like this (instead of move to target) so that we don't get some of the goofy tilt only problems.
          else {
            if(this->myPos >= 0.0f && this->myPos <= 100.0f) this->p_target(this->myPos);
            if(this->myTiltPos >= 0.0f && this->myTiltPos <= 100.0f) this->p_tiltTarget(this->myTiltPos);
          }
          this->setMovement(0);
          this->lastFrame.processed = true;
          this->emitCommand(cmd, "remote", this->lastFrame.remoteAddress);
        }
        else {
          this->p_target(this->currentPos);
          this->p_tiltTarget(this->currentTiltPos);
        }
        if(this->lastFrame.repeats > SETMY_REPEATS + 2) this->lastFrame.processed = true;
        if(this->lastFrame.processed) {
          DBG_PRINT(this->name);
          DBG_PRINT(" Processing MY after ");
          DBG_PRINT(this->lastFrame.repeats);
          DBG_PRINTLN(" repeats");
        }
        break;
      default:
        break;
    }
  }
}
// Targets of a step command. An integrated motor uses the steps on the tilt first, then on the lift.
// Returns false when there is nothing to move or no time configured.
bool SomfyShade::stepTargets(int8_t dir, uint8_t steps) {
  this->settingPos = this->settingTiltPos = false;
  if(this->hasTiltSteps() && this->tiltTimeUp > 0 && this->tiltTimeDown > 0) {
    // Tilt by steps: counted in steps, not in ms. A step down turns the slats by 100/tiltSteps, a
    // step up by tiltTimeDown/tiltTimeUp of that; the steps beyond the end of the tilt go to the
    // lift, with stepSize.
    if(this->direction != 0 && !this->stepMove) {
      // A step frame during a lift move, from a remote, the board or a group: the motor stops where
      // it is and the slats don't turn (seen on Somfy J4 RTS), so it only stops the estimate.
      this->p_target(this->currentPos);
      this->p_tiltTarget(this->currentTiltPos);
      return true;
    }
    // While the motor still runs from earlier steps, new steps add to where those take it, or two
    // quick frames would lose part of the first one.
    const bool stepping = this->direction != 0 || this->tiltDirection != 0;
    float left = steps == 0 ? 1.0f : (float)steps;
    if(dir < 0 && this->tiltExtraLeft > 0) {
      // After a lift move down, the first steps up don't turn the slats yet, but they do lift the
      // blind: they count for the lift. Only the tilt itself is kept out of the lift, the same
      // amount both ways (tilt_first going down), or every lift down and steps up would leave the
      // lift estimate lower than the blind.
      const uint8_t idle = (uint8_t)min(left, (float)this->tiltExtraLeft);
      this->tiltExtraLeft -= idle;
      left -= idle;
      // Straight into the position (a few steps, well under 1 %), not as a lift move: a move up
      // would make checkMovement() call p_direction(-1), which clears the extra steps still left.
      // At the bottom the position stays at 100, so that the blind still reads as closed: the next
      // move down runs to the end stop anyway.
      if(this->stepSize > 0 && this->upTime > 0 && this->currentPos < 100.0f)
        this->p_currentPos(max(0.0f, this->currentPos - (float)idle * (float)this->stepSize * 100.0f / (float)this->usefulUpTime()));
    }
    const float end = dir > 0 ? 100.0f : 0.0f;
    const float perStep = 100.0f / this->tiltSteps * (dir > 0 ? 1.0f : (float)this->tiltTimeDown / (float)this->tiltTimeUp);
    float tilt = stepping ? this->tiltTarget : this->currentTiltPos;
    const float pos = stepping ? this->target : this->currentPos;
    if(tilt != end && left > 0.0f) {
      const float need = fabsf(end - tilt) / perStep;
      if(left <= need) { tilt += dir * left * perStep; left = 0.0f; }
      else {
        tilt = end;
        left -= need;
        // The step beyond open that stepToTiltTarget() adds as a margin, plus up to half a step of
        // rounding: at the bottom they don't take the position off 100 either.
        if(dir < 0 && pos >= 100.0f) left = max(0.0f, left - 1.5f);
      }
    }
    this->p_target(pos);
    this->p_tiltTarget(min(100.0f, max(0.0f, tilt)));
    const uint32_t liftTime = dir > 0 ? this->usefulDownTime() : this->usefulUpTime();
    if(left > 0.0f && this->stepSize > 0 && (dir > 0 ? this->downTime : this->upTime) > 0)
      this->p_target(min(100.0f, max(0.0f, pos + dir * left * (float)this->stepSize * 100.0f / (float)liftTime)));
    this->stepMove = this->target != this->currentPos;
    return true;
  }
  if(this->stepSize == 0) return false;
  const float ms = (float)this->stepSize * (steps == 0 ? 1 : steps);
  const float end = dir > 0 ? 100.0f : 0.0f;
  const uint32_t tiltTime = dir > 0 ? this->tiltTimeDown : this->tiltTimeUp;
  const bool canLift = (dir > 0 ? this->downTime : this->upTime) > 0;
  const uint32_t liftTime = dir > 0 ? this->usefulDownTime() : this->usefulUpTime();
  auto shift = [dir](float from, float t, uint32_t full) { return min(100.0f, max(0.0f, from + dir * t * 100.0f / (float)full)); };
  if(this->tiltType == tilt_types::tiltonly) {
    if(tiltTime == 0) return false;
    this->p_tiltTarget(shift(this->currentTiltPos, ms, tiltTime));
    return true;
  }
  float tilt = this->currentTiltPos, left = ms;
  if(this->tiltType == tilt_types::integrated) {
    if(tilt == end && this->currentPos == end) return false;
    if(tilt != end) {
      this->p_target(this->currentPos);
      if(tiltTime == 0) return false;
      left = ms - fabsf(end - tilt) * (float)tiltTime / 100.0f;
      tilt = shift(tilt, ms, tiltTime);
    }
    else if(!canLift) return false;
    this->p_tiltTarget(tilt);
  }
  else if(this->currentPos == end) return true;
  else if(!canLift) return false;
  if(canLift && left >= 1.0f) this->p_target(shift(this->currentPos, left, liftTime));
  return true;
}
void SomfyShade::processFrame(somfy_frame_t &frame, bool internal, bool stale) {
  // The reason why we are processing all frames here is so
  // any linked remotes that may happen to be on the same ESPSomfy RTS
  // device can trigger the appropriate actions.
  if(this->shadeId == 255) return;
  bool hasRemote = this->getRemoteAddress() == frame.remoteAddress;
  if(!hasRemote) {
    for(uint8_t i = 0; i < SOMFY_MAX_LINKED_REMOTES; i++) {
      if(this->linkedRemotes[i].getRemoteAddress() == frame.remoteAddress) {
        if(frame.cmd != somfy_commands::Sensor) this->linkedRemotes[i].setRollingCode(frame.rollingCode);
        // Live RSSI, RAM only: refreshed on every valid frame from this remote, not only at link time.
        this->linkedRemotes[i].lastRssi = (int8_t)frame.rssi;
        this->linkedRemotes[i].lastRxMs = millis() | 1;
        hasRemote = true;
        break;
      }
    }
  }
  // stale: the motor ignores this press, so the device stays as it is (see SomfyGroup::followRemote()).
  if(!hasRemote || stale) return;
  const uint32_t curTime = millis();
  this->lastFrame.copy(frame);
  int8_t dir = 0;
  this->moveStart = this->tiltStart = curTime;
  this->startPos = this->currentPos;
  this->startTiltPos = this->currentTiltPos;
  // If the command is coming from a remote then we are aborting all these positioning operations.
  if(!internal) {
    this->settingMyPos = this->settingPos = this->settingTiltPos = false;
    this->clearTiltStepPending();
  }
  else if(this->isIdle()) this->settingPos = this->settingTiltPos = false;
  somfy_commands cmd = this->transformCommand(frame.cmd);
  // Any other command takes over the lift: a step frame during its move is a stop again.
  if(cmd != somfy_commands::StepUp && cmd != somfy_commands::StepDown && cmd != somfy_commands::Sensor) this->stepMove = false;
  // At this point we are not processing the combo buttons
  // will need to see what the shade does when you press both.
  switch(cmd) {
    case somfy_commands::Sensor:
      this->lastFrame.processed = true;
      if(this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2) return;
      {
        const uint8_t prevFlags = this->flags;
        const bool wasSunny = prevFlags & static_cast<uint8_t>(somfy_flags_t::Sunny);
        const bool wasWindy = prevFlags & static_cast<uint8_t>(somfy_flags_t::Windy);
        const uint16_t status = frame.rollingCode << 4;
        if (status & static_cast<uint8_t>(somfy_flags_t::Sunny))
          this->p_sunny(true);
        else
          this->p_sunny(false);
        if (status & static_cast<uint8_t>(somfy_flags_t::Windy))
          this->p_windy(true);
        else
          this->p_windy(false);
        if(frame.rollingCode & static_cast<uint8_t>(somfy_flags_t::DemoMode))
          this->flags |= static_cast<uint8_t>(somfy_flags_t::DemoMode);
        else
          this->flags &= ~(static_cast<uint8_t>(somfy_flags_t::DemoMode));
        const bool isSunny = this->flags & static_cast<uint8_t>(somfy_flags_t::Sunny);
        const bool isWindy = this->flags & static_cast<uint8_t>(somfy_flags_t::Windy);
        if (isSunny)
        {
          this->noSunStart = 0;
          this->noSunDone = true;
        }
        else
        {
          this->sunStart = 0;
          this->sunDone = true;
        }
        if (isWindy)
        {
          this->noWindStart = 0;
          this->noWindDone = true;
          this->windLast = curTime;
        }
        else
        {
          this->windStart = 0;
          this->windDone = true;
        }
        if (isSunny && !wasSunny)
        {
          this->sunStart = curTime;
          this->sunDone = false;
          DBG_PRINTF("[%u] Sun -> start\r\n", this->shadeId);
        }
        else if (!isSunny && wasSunny)
        {
          this->noSunStart = curTime;
          this->noSunDone = false;
          DBG_PRINTF("[%u] No Sun -> start\r\n", this->shadeId);
        }
        if (isWindy && !wasWindy)
        {
          this->windStart = curTime;
          this->windDone = false;
          DBG_PRINTF("[%u] Wind -> start\r\n", this->shadeId);
        }
        else if (!isWindy && wasWindy)
        {
          this->noWindStart = curTime;
          this->noWindDone = false;
          DBG_PRINTF("[%u] No Wind -> start\r\n", this->shadeId);
        }
        this->emitState();
        somfy.updateGroupFlags();
      }
      break;
    case somfy_commands::Prog:
    case somfy_commands::MyUp:
    case somfy_commands::MyDown:
    case somfy_commands::MyUpDown:
    case somfy_commands::UpDown:
      this->lastFrame.processed = true;
      if(this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2) return;
      this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      break;

    case somfy_commands::Flag:
      this->lastFrame.processed = true;
      if(this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2) return;
      if(this->lastFrame.rollingCode & 0x8000) return; // Some sensors send bogus frames with a rollingCode >= 32768 that cause them to change the state.
      this->p_sunFlag(false);
      somfy.isDirty = true;
      this->emitState();
      this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      somfy.updateGroupFlags();
      break;
    case somfy_commands::SunFlag:
      if(this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2) return;
      if(this->lastFrame.rollingCode & 0x8000) return; // Some sensors send bogus frames with a rollingCode >= 32768 that cause them to change the state.
      {
        const bool isWindy = this->flags & static_cast<uint8_t>(somfy_flags_t::Windy);
        this->p_sunFlag(true);
        if (!isWindy)
        {
          const bool isSunny = this->flags & static_cast<uint8_t>(somfy_flags_t::Sunny);
          if (isSunny && this->sunDone) {
            if(this->tiltType == tilt_types::tiltonly)
              this->p_tiltTarget(this->myTiltPos >= 0 ? this->myTiltPos : 100.0f);
            else
              this->p_target(this->myPos >= 0 ? this->myPos : 100.0f);
          }
          else if (!isSunny && this->noSunDone) {
            if(this->tiltType == tilt_types::tiltonly)
              this->p_tiltTarget(0.0f);
            else
              this->p_target(0.0f);
          }
        }
        somfy.isDirty = true;
        this->emitState();
        this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
        somfy.updateGroupFlags();
      }
      break;
    case somfy_commands::Up:
      if(this->shadeType == shade_types::drycontact) {
        this->lastFrame.processed = true;
        return;
      }
      else if(this->shadeType == shade_types::drycontact2) {
        if(this->lastFrame.processed) return;
        this->lastFrame.processed = true;
        if(this->currentPos != 0.0f) this->p_target(0);
        this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
        return;
      }
      if(this->tiltType == tilt_types::tiltmotor || this->tiltType == tilt_types::euromode) {
        // Wait another half second just in case we are potentially processing a tilt.
        if(!internal) this->lastFrame.await = curTime + 500;
        else this->lastFrame.processed = true;
      }
      else {
        // If from a remote we will simply be going up.
        if(this->tiltType == tilt_types::tiltonly && !internal) this->p_tiltTarget(0.0f);
        else if(!internal) {
          if(this->tiltType != tilt_types::tiltonly) this->p_target(0.0f);
          this->p_tiltTarget(0.0f);
        }
        this->lastFrame.processed = true;
        this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      }
      break;
    case somfy_commands::Down:
      if(this->shadeType == shade_types::drycontact) {
        this->lastFrame.processed = true;
        return;
      }
      else if(this->shadeType == shade_types::drycontact2) {
        if(this->lastFrame.processed) return;
        this->lastFrame.processed = true;
        if(this->currentPos != 100.0f) this->p_target(100);
        this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
        return;
      }
      if (!this->windLast || (curTime - this->windLast) >= SOMFY_NO_WIND_REMOTE_TIMEOUT) {
        if(this->tiltType == tilt_types::tiltmotor || this->tiltType == tilt_types::euromode) {
          // Wait another half second just in case we are potentially processing a tilt.
          if(!internal) this->lastFrame.await = curTime + 500;
          else this->lastFrame.processed = true;
        }
        else {
          this->lastFrame.processed = true;
          if(!internal) {
            if(this->tiltType != tilt_types::tiltonly) this->p_target(100.0f);
            if(this->tiltType != tilt_types::none) this->p_tiltTarget(100.0f);
          }
        }
        this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      }
      break;
    case somfy_commands::My:
      if(this->shadeType == shade_types::drycontact2) return;
      if(this->isToggle()) { // This is a one button device
        if(this->lastFrame.processed) return;
        this->lastFrame.processed = true;
        if(!this->isIdle()) this->p_target(this->currentPos);
        else if(this->currentPos == 100.0f) this->p_target(0.0f);
        else if(this->currentPos == 0.0f) this->p_target(100.0f);
        else this->p_target(this->lastMovement == -1 ? 100 : 0);
        this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
        return;
      }
      else if(this->shadeType == shade_types::drycontact) {
        // In this case we need to toggle the contact but we only should do this if
        // this is not a repeat.
        if(this->lastFrame.processed) return;
        this->lastFrame.processed = true;
        if(this->currentPos == 100.0f) this->p_target(0);
        else if(this->currentPos == 0.0f) this->p_target(100);
        else this->p_target(this->lastMovement == -1 ? 100 : 0);
        this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
        return;
      }
      if(this->isIdle()) {
        if(!internal) {
          // This frame is coming from a remote. We are potentially setting
          // the my position.
          this->lastFrame.await = curTime + 500;
        }
        else {
          if(this->lastFrame.processed) return;
          DBG_PRINTLN("Moving to My target");
          this->lastFrame.processed = true;
          if(this->myTiltPos >= 0.0f && this->myTiltPos <= 100.0f) this->p_tiltTarget(this->myTiltPos);
          if(this->myPos >= 0.0f && this->myPos <= 100.0f && this->tiltType != tilt_types::tiltonly) this->p_target(this->myPos);
          this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
        }
      }
      else {
        if(this->lastFrame.processed) return;
        this->lastFrame.processed = true;
        if(!internal) {
          if(this->tiltType != tilt_types::tiltonly) this->p_target(this->currentPos);
          this->p_tiltTarget(this->currentTiltPos);
        }
        this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      }
      break;
    case somfy_commands::StepUp:
      if(this->lastFrame.processed) return;
      this->lastFrame.processed = true;
      if(this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2) return;
      dir = 0;
      if(!this->stepTargets(-1, this->lastFrame.stepSize)) return;
      this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      break;
    case somfy_commands::StepDown:
      if(this->lastFrame.processed) return;
      this->lastFrame.processed = true;
      if(this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2) return;
      dir = 1;
      if(!this->stepTargets(1, this->lastFrame.stepSize)) return;
      this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      break;
    case somfy_commands::Toggle:
      if(this->lastFrame.processed) return;
      this->lastFrame.processed = true;
      if(!this->isIdle()) this->p_target(this->currentPos);
      else if(this->currentPos == 100.0f) this->p_target(0);
      else if(this->currentPos == 0.0f) this->p_target(100);
      else this->p_target(this->lastMovement == -1 ? 100 : 0);
      this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      break;
    case somfy_commands::Stop:
      if(this->lastFrame.processed) return;
      this->lastFrame.processed = true;
      this->p_target(this->currentPos);
      this->p_tiltTarget(this->currentTiltPos);
      this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      break;
    case somfy_commands::Favorite:
      if(this->lastFrame.processed) return;
      this->lastFrame.processed = true;
      if(this->simMy()) {
        this->moveToMyPosition();
      }
      else {
        if(this->myTiltPos >= 0.0f && this->myTiltPos <= 100.0f) this->p_tiltTarget(this->myTiltPos);
        if(this->myPos >= 0.0f && this->myPos <= 100.0f && this->tiltType != tilt_types::tiltonly) this->p_target(this->myPos);
        this->emitCommand(cmd, internal ? "internal" : "remote", frame.remoteAddress);
      }
      break;
    default:
      dir = 0;
      break;
  }
  this->setMovement(dir);
}
void SomfyShade::processInternalCommand(somfy_commands cmd, uint8_t repeat, uint8_t steps) {
  if(this->shadeId == 255) return;
  // A group command: whatever it does, a tilt waiting for this motor no longer applies.
  this->clearTiltStepPending();
  this->cancelMySetting();
  const uint32_t curTime = millis();
  int8_t dir = 0;
  this->moveStart = this->tiltStart = curTime;
  this->startPos = this->currentPos;
  this->startTiltPos = this->currentTiltPos;
  if(this->isIdle()) this->settingPos = this->settingTiltPos = false;
  if(cmd != somfy_commands::StepUp && cmd != somfy_commands::StepDown) this->stepMove = false;
  switch(cmd) {
    case somfy_commands::Up:
      if(this->tiltType == tilt_types::tiltmotor) {
        if(repeat >= TILT_REPEATS)
          this->p_tiltTarget(0.0f);
        else
          this->p_target(0.0f);
      }
      else if(this->tiltType == tilt_types::tiltonly) {
        this->p_target(100.0f);
        this->p_currentPos(100.0f);
        this->p_tiltTarget(0.0f);
      }
      else {
        this->p_target(0.0f);
        this->p_tiltTarget(0.0f);
      }
      break;
    case somfy_commands::Down:
      if (!this->windLast || (curTime - this->windLast) >= SOMFY_NO_WIND_REMOTE_TIMEOUT) {
        if(this->tiltType == tilt_types::tiltmotor) {
          if(repeat >= TILT_REPEATS)
            this->p_tiltTarget(100.0f);
          else
            this->p_target(100.0f);
        }
        else if(this->tiltType == tilt_types::tiltonly) {
          this->p_target(100.0f);
          this->p_currentPos(100.0f);
          this->p_tiltTarget(100.0f);
        }
        else {
            this->p_target(100.0f);
            if(this->tiltType != tilt_types::none) this->p_tiltTarget(100.0f);
        }
      }
      break;
    case somfy_commands::My:
      if(this->isIdle()) {
        DBG_PRINTF("Shade #%d is idle\n", this->getShadeId());
        if(this->simMy()) {
          this->moveToMyPosition();
        }
        else {
          if(this->myTiltPos >= 0.0f && this->myTiltPos <= 100.0f) this->p_tiltTarget(this->myTiltPos);
          if(this->myPos >= 0.0f && this->myPos <= 100.0f && this->tiltType != tilt_types::tiltonly) this->p_target(this->myPos);
        }
      }
      else {
        if(this->tiltType == tilt_types::tiltonly) {
          this->p_target(100.0f);
        }
        else this->p_target(this->currentPos);
        this->p_tiltTarget(this->currentTiltPos);
      }
      break;
    case somfy_commands::StepUp:
      if(!this->stepTargets(-1, steps)) return;
      break;
    case somfy_commands::StepDown:
      dir = 1;
      if(!this->stepTargets(1, steps)) return;
      break;
    case somfy_commands::Flag:
      this->p_sunFlag(false);
      if(this->hasSunSensor()) {
        somfy.isDirty = true;
        this->emitState();
      }
      else {
        DBG_PRINTF("Shade does not have sensor %d\n", this->flags);
      }
      break;
    case somfy_commands::SunFlag:
      if(this->hasSunSensor()) {
        const bool isWindy = this->flags & static_cast<uint8_t>(somfy_flags_t::Windy);
        this->p_sunFlag(true);
        if (!isWindy)
        {
          const bool isSunny = this->flags & static_cast<uint8_t>(somfy_flags_t::Sunny);
          if (isSunny && this->sunDone) {
            if(this->tiltType == tilt_types::tiltonly) this->p_tiltTarget(this->myTiltPos >= 0 ? this->myTiltPos : 100.0f);
            else this->p_target(this->myPos >= 0 ? this->myPos : 100.0f);
          }
          else if (!isSunny && this->noSunDone) {
            if(this->tiltType == tilt_types::tiltonly) this->p_tiltTarget(0.0f);
            else this->p_target(0.0f);
          }
        }
        somfy.isDirty = true;
        this->emitState();
      }
      else
        DBG_PRINTF("Shade does not have sensor %d\n", this->flags);
      break;
    default:
      dir = 0;
      break;
  }
  this->setMovement(dir);
}
// Code equal to a known one, or a few presses after it.
static bool followsCode(uint16_t code, uint16_t known) { return known != 0 && (uint16_t)(code - known) <= 100; }
// A paired group may use the address of a physical remote its motors already know. Both then share
// one rolling code on the motor side, so the group moves up to the code of each press it hears: that
// sets it up, and keeps it working after the remote was used. Never down: the motors know the higher
// of the two. A corrupted code taken as is would put the group out of the motors' reach, so a code far
// from the group's needs a second frame, repeated or from the next press. Not for a near one: a short
// press may leave a single readable frame.
// Returns true for a press the motors ignore: the group has already used its code.
bool SomfyGroup::followRemote(somfy_frame_t &frame) {
  if(this->isFree() || frame.cmd == somfy_commands::Sensor) return false;
  // Group just created: a code may be stored already for this address, from an earlier group.
  if(this->lastRollingCode == 0) {
    Preferences pref;  // LOCAL instance, see the invariant at the top of ConfigSettings.h
    pref.begin("ShadeCodes", true);
    this->p_lastRollingCode(pref.getUShort(this->getRemotePrefId(), 0));
    pref.end();
  }
  const uint16_t code = frame.rollingCode;
  const bool sure = followsCode(code, this->lastRollingCode) || followsCode(code, this->heardCode);
  this->heardCode = code;
  if(this->lastRollingCode != 0) {
    const int16_t ahead = (int16_t)(code - this->lastRollingCode);
    // Same code: a repeat of the press just taken, or a code the group has sent itself.
    if(ahead <= 0) return ahead < 0 || code != this->takenCode;
  }
  if(sure) {
    this->setRollingCode(code);
    this->takenCode = code;
  }
  return false;
}
// New group with the address of a remote heard since startup: its code is known, no press to wait for.
// The stored code alone (an earlier group) would not do, the remote may have been used since.
void SomfyGroup::takeKnownCode() {
  if(this->isFree() || this->lastRollingCode != 0) return;
  uint16_t code = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES && this->linkedShades[i] != 0; i++) {
    SomfyShade *shade = somfy.getShadeById(this->linkedShades[i]);
    if(!shade) continue;
    for(uint8_t j = 0; j < SOMFY_MAX_LINKED_REMOTES; j++) {
      SomfyLinkedRemote &remote = shade->linkedRemotes[j];
      if(remote.getRemoteAddress() != this->getRemoteAddress() || remote.lastRollingCode == 0) continue;
      if(code == 0 || (int16_t)(remote.lastRollingCode - code) > 0) code = remote.lastRollingCode;
    }
  }
  if(code == 0) return;
  Preferences pref;  // LOCAL instance, see the invariant at the top of ConfigSettings.h
  pref.begin("ShadeCodes", true);
  const uint16_t stored = pref.getUShort(this->getRemotePrefId(), 0);
  pref.end();
  if(stored != 0 && (int16_t)(stored - code) > 0) code = stored;
  this->setRollingCode(code);
}
void SomfyShadeController::processFrame(somfy_frame_t &frame, bool internal) {
  SomfyGroup *sender = nullptr;
  bool stale = false;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    if(this->groups[i].getGroupId() == 255 || this->groups[i].getRemoteAddress() != frame.remoteAddress) continue;
    if(internal) sender = &this->groups[i];
    else stale = this->groups[i].followRemote(frame);
    break;
  }
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() == 255) continue;
    // SomfyGroup::sendCommand() updates its members itself. If the group has the address of one of
    // their linked remotes, the frame would count twice: a My would start the move, then stop it.
    if(sender && sender->hasShadeId(this->shades[i].getShadeId())) continue;
    this->shades[i].processFrame(frame, internal, stale);
  }
}
// Press on a listened remote. Only radio-received frames: internal frames are the ones this device
// sends, and linkListener() refuses its own addresses. A held button repeats the same frame,
// rolling code included, so the rolling code (not time) separates two presses. Inequality rather
// than "greater than" survives the 65535 -> 0 wrap and a resynchronized remote. After a reboot the
// first press always passes (lastRx is 0).
void SomfyShadeController::processListenerFrame(somfy_frame_t &frame) {
  // Sun/wind sensors carry a state in the rolling code field, not a counter.
  if(frame.cmd == somfy_commands::Sensor) return;
  somfy_listener_t *l = this->findListener(frame.remoteAddress);
  if(!l) return;
  // Like SomfyLinkedRemote::lastRssi: refreshed on every frame, repeats included.
  l->lastRssi = (int8_t)frame.rssi;
  if(l->lastRx != 0 && l->lastRcode == frame.rollingCode) return;
  l->lastRcode = frame.rollingCode;
  l->lastCmd = frame.cmd;
  l->lastRx = millis() | 1;
  JsonSockEvent *json = sockEmit.beginEmit("listenerEvent");
  json->beginObject();
  json->addElem("address", (uint32_t)l->address);
  json->addElem("name", l->name);
  json->addElem("command", translateSomfyCommand(frame.cmd));
  json->addElem("rssi", (int32_t)frame.rssi);
  json->endObject();
  sockEmit.endEmit();
  this->publishListenerEvent(l, frame.rssi);
}
void SomfyShadeController::processWaitingFrame() {
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++)
    if(this->shades[i].getShadeId() != 255) this->shades[i].processWaitingFrame();
}
