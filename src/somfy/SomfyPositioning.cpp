// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include "Somfy.h"
#include "StatusLed.h"
#include "RadioJobs.h"

// Positioning engine: position/tilt tracking during a movement (checkMovement(), every loop pass)
// and the targets sent to the radio, for SomfyShade and SomfyGroup.
//
// RTS returns no state: currentPos/currentTiltPos are only estimated from elapsed time against
// upTime/downTime/tiltTimeUp/tiltTimeDown. checkMovement() runs on loopTask while commands arrive
// from other tasks (async_tcp), without a lock, so the ORDER of assignments matters (see the
// "after the call" comments below). Test any change on real devices.

extern SomfyShadeController somfy;
extern ConfigSettings settings;

// Rolled curtain travel: constant motor speed but a varying roll radius, hence an exponential
// speed. f(tau) = fraction of travel at relative time tau; k > 0 slows down (descent), k < 0
// speeds up (ascent), k = 0 is linear.
static float curveFrac(float tau, float k) { return k == 0.0f ? tau : (1.0f - expf(-k * tau)) / (1.0f - expf(-k)); }
static float curveTau(float frac, float k) { return k == 0.0f ? frac : -logf(1.0f - frac * (1.0f - expf(-k))) / k; }
// k such that mid-travel falls at midMs. Bisection rather than Newton: from a fixed start point,
// Newton leaves the domain once the high/low speed ratio exceeds ~5.
static float curveFor(uint32_t midMs, int32_t useful) {
  if(midMs == 0 || (int32_t)midMs >= useful) return 0.0f;
  const float r = (float)midMs / (float)useful;
  if(fabsf(r - 0.5f) < 0.005f) return 0.0f;
  float lo = -30.0f, hi = 30.0f;
  for(uint8_t i = 0; i < 32; i++) {
    const float m = (lo + hi) / 2.0f;
    if(curveFrac(r, m) < 0.5f) lo = m; else hi = m;
  }
  return (lo + hi) / 2.0f;
}

// Reaction time included in a slack timed by hand, same value as SETUP_REACT_MS (72-setup.js).
static const uint32_t SLOTS_REACT_MS = 300;
// Fraction of useful travel <-> position, see SomfyShade::hasSlots().
static float travelPos(float frac, bool slots) { return slots && frac > 0.98f ? 98.0f + (frac - 0.98f) * 50.0f : frac * 100.0f; }
static float travelFrac(float pos, bool slots) { return slots && pos > 98.0f ? min(1.0f, 0.98f + (pos - 98.0f) / 50.0f) : pos / 100.0f; }
static bool samePos(float a, float b) { return fabs(a - b) < .00001f; }

void SomfyShade::checkMovement() {
  if(this->txHold) return;
  // Read before the move's end clears it: only a move the board started to a position (with
  // settingPos) leaves a tilt for the steps to finish.
  const bool settingPosAtStart = this->settingPos;
  // Tilt by steps: once the motor is at rest, the waiting tilt goes to the radio queue, so it keeps
  // the gap to other devices and a Stop can still cancel it.
  if(this->tiltStepBusy && (int32_t)(millis() - this->tiltStepBusyUntil) >= 0) this->tiltStepBusy = false;
  if(this->tiltStepPending >= 0.0f && !this->tiltStepQueued && !this->tiltStepBusy && this->direction == 0 && this->currentPos == this->target)
    this->tiltStepQueued = radioJobs.shadeTiltStep(this->shadeId);
  const uint32_t curTime = millis();
  const bool sunFlag = this->flags & static_cast<uint8_t>(somfy_flags_t::SunFlag);
  const bool isSunny = this->flags & static_cast<uint8_t>(somfy_flags_t::Sunny);
  const bool isWindy = this->flags & static_cast<uint8_t>(somfy_flags_t::Windy);
  int32_t downTime = (int32_t)this->downTime;
  int32_t upTime = (int32_t)this->upTime;
  // tiltTimeUp: slats -> flat (tiltDirection < 0, opening). tiltTimeDown: slats -> closed
  // (tiltDirection > 0, closing). Not symmetric on every motor, hence calibrated separately.
  int32_t tiltTimeUp = (int32_t)this->tiltTimeUp;
  int32_t tiltTimeDown = (int32_t)this->tiltTimeDown;
  // A tilt by steps counts the extra steps instead of a delay.
  const int32_t tiltDead = this->tiltType == tilt_types::integrated && !this->hasTiltSteps() ? (int32_t)this->tiltDeadTime : 0;
  // Lift slack (see Somfy.h): upTime/downTime stay the full MOTOR travel; the USEFUL travel is
  // derived from them and is what maps to 0-100 %.
  int32_t slackUp = (int32_t)this->slackUp;
  int32_t slackDown = (int32_t)this->slackDown;
  if(this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2) {
    downTime = upTime = tiltTimeUp = tiltTimeDown = 1;
    // A dry contact has no travel: zero its slack too, or the subtraction below would make the
    // useful travel zero.
    slackUp = slackDown = 0;
    // Pulse mode: the contact closes normally (everything follows `currentPos`, from setGPIOs()
    // to MQTT/HA) and is reopened here after pulseTime. In GPIO the pin really drops; in RTS the
    // ESTIMATED state drops, which is what this setting declares.
    // The timer starts on the observed closing, not on the command: a command refused by the
    // dispatcher must not schedule a reopening. No somfy.isDirty: the rest position is 0, and
    // marking the file dirty on every pulse would wear the flash.
    if(this->outputMode == switch_output_t::pulse && this->currentPos >= 50.0f) {
      if(this->pulseExpires == 0) this->pulseExpires = curTime + this->pulseTime;
      else if((int32_t)(curTime - this->pulseExpires) >= 0) {
        this->pulseExpires = 0;
        this->p_target(0.0f);
        this->p_currentPos(0.0f);
        this->emitState();
      }
    }
    else this->pulseExpires = 0;
  }
  // 1 ms floor: slack >= travel time must not divide by zero below. The `downTime == 0` /
  // `upTime == 0` guards mean "no travel time configured" and stay on the raw values.
  const int32_t usefulDown = max((int32_t)1, downTime - slackDown);
  const int32_t usefulUp = max((int32_t)1, upTime - slackUp);
  const bool slots = this->hasSlots();
  const int32_t usefulTiltUp = max((int32_t)1, tiltTimeUp - tiltDead);
  const int32_t usefulTiltDown = max((int32_t)1, tiltTimeDown - tiltDead);
  // Ascent mid-travel is timed from the bottom stop, so the leading slack is subtracted.
  const int32_t midUp = this->upMidTime > (uint32_t)slackUp ? (int32_t)this->upMidTime - slackUp : 0;
  const uint32_t sig = (uint32_t)midUp * 2654435761u ^ this->downMidTime * 40503u ^ (uint32_t)usefulUp * 97u ^ (uint32_t)usefulDown;
  if(sig != this->curveSig) {
    this->curveSig = sig;
    this->curveUp = curveFor(midUp, usefulUp);
    this->curveDown = curveFor(this->downMidTime, usefulDown);
  }


  // Integrated tilt tilts in the direction of travel first, then moves (tilt_first).
  // tiltFirstOnOpen/tiltFirstOnClose make this per direction: some motors move first and tilt only
  // at the stop. When false, the !tilt_first branch below already moves then tilts once the
  // position is reached (stop + moveToTiltTarget).
  // Known gap, left on purpose: an 80-bit integrated motor opening from a mid position does not
  // tilt at all, while tilt_first fires whenever currentTiltPos != 0. It only affects the
  // displayed position of an interrupted movement, never the full open/close alignment.
  int8_t currDir = this->direction;
  int8_t currTiltDir = this->tiltDirection;
  this->p_direction(this->currentPos == this->target ? 0 : this->currentPos > this->target ? -1 : 1);
  if(this->direction == 0) this->stepMove = false;
  bool tilt_first = this->tiltType == tilt_types::integrated &&
    ((this->direction == -1 && this->tiltFirstOnOpen && this->currentTiltPos != 0.0f) ||
     (this->direction == 1 && this->tiltFirstOnClose && this->currentTiltPos != 100.0f));

  this->p_tiltDirection(this->currentTiltPos == this->tiltTarget ? 0 : this->currentTiltPos > this->tiltTarget ? -1 : 1);
  if(tilt_first) this->p_tiltDirection(this->direction);
  else if(this->direction != 0) this->p_tiltDirection(0);
  uint8_t currPos = floor(this->currentPos);
  uint8_t currTiltPos = floor(this->currentTiltPos);
  if(this->direction != 0) this->lastMovement = this->direction;
  if (sunFlag) {
    if (isSunny && !isWindy) {  // It is sunny and there is no wind so we should be extended
      if (this->noWindDone
          && !this->sunDone
          && this->sunStart
          && (curTime - this->sunStart) >= SOMFY_SUN_TIMEOUT)
      {
        if(this->tiltType == tilt_types::tiltonly) this->p_tiltTarget(this->myTiltPos >= 0 ? this->myTiltPos : 100.0f);
        else this->p_target(this->myPos >= 0 ? this->myPos : 100.0f);
        this->sunDone = true;
        this->abortPositioning();
        DBG_PRINTF("[%u] Sun -> done\r\n", this->shadeId);
      }
      if (!this->noWindDone
          && this->noWindStart
          && (curTime - this->noWindStart) >= SOMFY_NO_WIND_TIMEOUT)
      {
        if(this->tiltType == tilt_types::tiltonly) this->p_tiltTarget(this->myTiltPos >= 0 ? this->myTiltPos : 100.0f);
        else this->p_target(this->myPos >= 0 ? this->myPos : 100.0f);
        this->noWindDone = true;
        this->abortPositioning();
        DBG_PRINTF("[%u] No Wind -> done\r\n", this->shadeId);
      }
    }
    if (!isSunny
        && !this->noSunDone
        && this->noSunStart
        && (curTime - this->noSunStart) >= SOMFY_NO_SUN_TIMEOUT)
    {
      if(this->tiltType == tilt_types::tiltonly) this->p_tiltTarget(0.0f);
      this->p_target(0.0f);
      this->noSunDone = true;
      this->abortPositioning();
      DBG_PRINTF("[%u] No Sun -> done\r\n", this->shadeId);
    }
  }

  if (isWindy
      && !this->windDone
      && this->windStart
      && (curTime - this->windStart) >= SOMFY_WIND_TIMEOUT)
  {
    if(this->tiltType == tilt_types::tiltonly) this->p_tiltTarget(0.0f);
    this->p_target(0.0f);
    this->windDone = true;
    this->abortPositioning();
    DBG_PRINTF("[%u] Wind -> done\r\n", this->shadeId);
  }

  if(!tilt_first && this->direction > 0) {
    if(downTime == 0) {
      this->p_currentPos(100.0);
    }
    else {
      // usefulDown, not downTime: the descent slack is at the END of travel, outside 0-100 %.
      // A 100 % target sends no My (see below), so the motor runs to its own stop.
      // With slots, that slack is the 99-100 % range.
      int32_t msFrom0 = (int32_t)floor(curveTau(travelFrac(this->startPos, slots), this->curveDown) * usefulDown);
      if(slots && this->startPos > 99.0f) msFrom0 = usefulDown + (int32_t)((this->startPos - 99.0f) * slackDown);

      msFrom0 += (curTime - this->moveStart);
      if(slots && msFrom0 >= usefulDown) {
        this->p_currentPos(min(100.0f, 99.0f + (float)(msFrom0 - usefulDown) / (float)slackDown));
      }
      else if(msFrom0 >= usefulDown) {
        this->p_currentPos(100.0f);
      }
      else {

        this->p_currentPos(travelPos(min(max((float)0.0, curveFrac((float)msFrom0 / (float)usefulDown, this->curveDown)), (float)1.0), slots));
        if(this->currentPos >= 100) {
          this->p_currentPos(100.0);
        }
      }
    }
    if(this->currentPos >= this->target) {
      this->p_currentPos(this->target);
      // Stop the shade before clearing direction, otherwise the My function kicks in.
      if(this->settingPos) {
        if(!isAtTarget()) {
          DBG_PRINTF("We are not at our tilt target: %.2f\n", this->tiltTarget);
          if(this->target != 100.0) SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
          // We now need to move the tilt to the position we requested. By steps, it waits without
          // blocking for the motor to come to rest (stepTiltAfter(), end of this function).
          if(!this->hasTiltSteps()) {
            delay(100);
            this->moveToTiltTarget(this->tiltTarget);
          }
        }
        else
          if(this->target != 100.0) SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
      }
      // Target reached: without this reset the next internal movement (web step, group) would send
      // a My on arrival, which a stopped motor takes as "go to favorite". Only remote frames reset
      // it otherwise (processFrame).
      this->settingPos = false;
      this->p_direction(0);
      this->tiltStart = millis();
      this->startTiltPos = this->currentTiltPos;
      if(this->isAtTarget()) this->commitShadePosition();
    }
  }
  else if(!tilt_first && this->direction < 0) {
    if(upTime == 0) {
      this->p_currentPos(0);
    }
    else {
      int32_t elapsed = (int32_t)(curTime - this->moveStart);
      // Ascent slack is at the START of travel, inside 0-100 %, so the timer start is shifted
      // instead. It only exists from the bottom stop (exactly 100 %, where both branches clamp):
      // from any mid position the curtain is taut and moves at once.
      // With slots it is the 100-99 % range, and may start part-way.
      int32_t slackLeft = slots ? (int32_t)(max(0.0f, this->startPos - 99.0f) * slackUp) : this->startPos >= 100.0f ? slackUp : 0;
      // Stopping there: too early leaves the slots a little less open, too late lifts the bottom.
      if(slots && this->settingPos && this->target == 99.0f) slackLeft = max(slackLeft / 2, slackLeft - (int32_t)this->slotsLead);
      const bool inSlack = slots && elapsed < slackLeft;
      const float slackPos = inSlack ? 99.0f + (this->startPos - 99.0f) * (float)(slackLeft - elapsed) / (float)slackLeft : 0.0f;
      elapsed = max((int32_t)0, elapsed - slackLeft);
      const float startFrac = travelFrac(this->startPos, slots);
      // Without a curve, the linear expression (identical to the millisecond).
      int32_t msFrom100 = this->curveUp == 0.0f ? usefulUp - (int32_t)floor(startFrac * usefulUp)
                                                : (int32_t)floor(curveTau(1.0f - startFrac, this->curveUp) * usefulUp);
      msFrom100 += elapsed;
      msFrom100 = min(usefulUp, msFrom100);
      if(inSlack) this->p_currentPos(slackPos);
      else if(msFrom100 >= usefulUp) {
        this->p_currentPos(0.0f);
      }
      else {
        float fpos = travelPos((float)1.0 - min(max((float)0.0, curveFrac((float)msFrom100 / (float)usefulUp, this->curveUp)), (float)1.0), slots);
        if(fpos <= 0.0) {
          this->p_currentPos(0.0f);
        }
        else
          this->p_currentPos(fpos);
      }
    }
    if(this->currentPos <= this->target) {
      this->p_currentPos(this->target);

      // Stop the shade before clearing direction, otherwise the My function kicks in.
      if(this->settingPos) {
        if(!isAtTarget()) {
          DBG_PRINTF("We are not at our tilt target: %.2f\n", this->tiltTarget);
          if(this->target != 0.0) SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
          // We now need to move the tilt to the position we requested. By steps, it waits without
          // blocking for the motor to come to rest (stepTiltAfter(), end of this function).
          if(!this->hasTiltSteps()) {
            delay(100);
            this->moveToTiltTarget(this->tiltTarget);
          }
        }
        else
          if(this->target != 0.0) SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
      }
      // Target reached: without this reset the next internal movement (web step, group) would send
      // a My on arrival, which a stopped motor takes as "go to favorite". Only remote frames reset
      // it otherwise (processFrame).
      this->settingPos = false;
      this->p_direction(0);
      this->tiltStart = millis();
      this->startTiltPos = this->currentTiltPos;
      if(this->isAtTarget()) this->commitShadePosition();
    }
  }
  if(this->tiltDirection > 0) {
    if(tilt_first) this->moveStart = curTime;
    int32_t msFrom0 = (int32_t)floor((this->startTiltPos/100) * usefulTiltDown);
    msFrom0 += max((int32_t)0, (int32_t)(curTime - this->tiltStart) - tiltDead);
    msFrom0 = min(usefulTiltDown, msFrom0);
    if(msFrom0 >= usefulTiltDown) {
      this->p_currentTiltPos(100.0f);
    }
    else {
      float fpos = (min(max((float)0.0, (float)msFrom0 / (float)usefulTiltDown), (float)1.0)) * 100;

      if(fpos > 100.0f) {
        this->p_currentTiltPos(100.0f);
      }
      else this->p_currentTiltPos(fpos);
    }
    if(tilt_first) {
      if(this->currentTiltPos >= 100.0f) {
        this->p_currentTiltPos(100.0f);
        this->moveStart = curTime;
        this->startPos = this->currentPos;
      }
    }
    else if(this->currentTiltPos >= this->tiltTarget) {
      this->p_currentTiltPos(this->tiltTarget);
      // Stop the shade before clearing direction, otherwise the My function kicks in.
      if(this->settingTiltPos) {
        if(this->tiltType == tilt_types::integrated) {
          // Integrated tilt: let it finish at the end stop, otherwise stop it.
          if(this->tiltTarget != 100.0f || this->currentPos != 100.0f) SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
        }
        else {
          // This is a tilt motor so let it complete if it is going to 100.
          if(this->tiltTarget != 100.0f) SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
        }
      }
      this->p_tiltDirection(0);
      this->settingTiltPos = false;
      if(this->isAtTarget()) this->commitShadePosition();
    }
  }
  else if(this->tiltDirection < 0) {
    if(tilt_first) this->moveStart = curTime;
    if(tiltTimeUp == 0) {
      this->p_tiltDirection(0);
      this->p_currentTiltPos(0.0f);
    }
    else {
      int32_t msFrom100 = usefulTiltUp - (int32_t)floor((this->startTiltPos/100) * usefulTiltUp);
      msFrom100 += max((int32_t)0, (int32_t)(curTime - this->tiltStart) - tiltDead);
      msFrom100 = min(usefulTiltUp, msFrom100);
      float fpos = ((float)1.0 - min(max((float)0.0, (float)msFrom100 / (float)usefulTiltUp), (float)1.0)) * 100;
      if(fpos <= 0.0f) {
        this->p_currentTiltPos(0.0f);
      }
      else this->p_currentTiltPos(fpos);
    }
    if(tilt_first) {
      if(this->currentTiltPos <= 0.0f) {
        this->p_currentTiltPos(0.0f);
        this->moveStart = curTime;
        this->startPos = this->currentPos;
      }
    }
    else if(this->currentTiltPos <= this->tiltTarget) {
      this->p_currentTiltPos(this->tiltTarget);
      // Stop the shade before clearing direction, otherwise the My function kicks in.
      if(this->settingTiltPos) {
        if(this->tiltType == tilt_types::integrated) {
          // Integrated tilt: let it finish at the end stop, otherwise stop it.
          if(this->tiltTarget != 0.0 || this->currentPos != 0.0) SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
        }
        else {
          // This is a tilt motor so let it complete if it is going to 0.
          if(this->tiltTarget != 0.0) SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
        }
      }
      this->p_tiltDirection(0);
      this->settingTiltPos = false;
      DBG_PRINTLN("Stopping at tilt position");
      if(this->isAtTarget()) this->commitShadePosition();
    }
  }
  // Any end of a lift move on a step shade, at its target or stopped on the way: the steps wait for
  // the motor to come to rest. At an end position no My stops it: it runs to its stop by itself,
  // which takes longer, and later still if the estimate was short (a step frame would then stop it
  // on the way). So there the wait grows with the move: a share of its time (lift part, from
  // moveStart) covers an estimate short by as much.
  if(this->hasTiltSteps() && currDir != 0 && this->direction == 0) {
    if(this->currentPos == 0.0f || this->currentPos == 100.0f) {
      // Signed: moveStart may have been set by another task after curTime was taken.
      const int32_t moved = max((int32_t)0, (int32_t)(curTime - this->moveStart));
      this->stepTiltAfter(TILT_STEP_END_PAUSE_MS + (uint32_t)moved * TILT_STEP_END_SHARE / 100, settingPosAtStart);
    }
    else this->stepTiltAfter(TILT_STEP_PAUSE_MS, settingPosAtStart);
  }
  if(this->settingMyPos && this->isAtTarget() && this->tiltStepPending < 0.0f && !this->tiltStepBusy) {
    delay(200);
    // Set this position before sending the command.  If you don't the processFrame function
    // will send the shade back to its original My position.
    if(this->tiltType != tilt_types::none) {
      if(samePos(this->myTiltPos, this->currentTiltPos) && (this->tiltType == tilt_types::tiltonly || samePos(this->myPos, this->currentPos))) { this->p_myPos(-1); this->p_myTiltPos(-1); }
      else {
        this->p_myPos(this->currentPos);
        this->p_myTiltPos(this->currentTiltPos);
      }
    }
    else {
      this->p_myTiltPos(-1);
      if(samePos(this->myPos, this->currentPos)) this->p_myPos(-1);
      else this->p_myPos(this->currentPos);
    }
    SomfyRemote::sendCommand(somfy_commands::My, SETMY_REPEATS);
    this->settingMyPos = false;
    this->commitMyPosition();
    this->emitState();
  }
  else if(currDir != this->direction || currPos != floor(this->currentPos) || currTiltDir != this->tiltDirection || currTiltPos != floor(this->currentTiltPos)) {
    this->emitState();
  }
}
void SomfyShade::setTiltMovement(int8_t dir) {
  int8_t currDir = this->tiltDirection;
  if(dir == 0) {
    this->startTiltPos = this->currentTiltPos;
    this->tiltStart = 0;
    this->p_tiltDirection(dir);
    if(currDir != dir) {
      this->commitTiltPosition();
    }
  }
  else if(this->tiltDirection != dir) {
    this->tiltStart = millis();
    this->startTiltPos = this->currentTiltPos;
    this->p_tiltDirection(dir);
  }
  if(this->tiltDirection != currDir) {
    this->emitState();
  }
}
void SomfyShade::setMovement(int8_t dir) {
  int8_t currDir = this->direction;
  int8_t currTiltDir = this->tiltDirection;
  if(dir == 0) {
    if(currDir != dir || currTiltDir != dir) this->commitShadePosition();
  }
  else {
    this->tiltStart = this->moveStart = millis();
    this->startPos = this->currentPos;
    this->startTiltPos = this->currentTiltPos;
  }
  if(this->direction != currDir || currTiltDir != this->tiltDirection) {
    this->emitState();
  }
}
void SomfyShade::setMyPosition(float pos, float tilt) {
  if(!this->supportsMyPosition()) return;
  if(!this->isIdle()) return; // Don't do this if it is moving.
  // simMy: no motor memory to respect, My is just a percentage kept for moveToTarget(), so it is
  // stored at once instead of the native "move there, then commit on arrival in checkMovement()".
  if(this->simMy()) {
    if(this->tiltType == tilt_types::tiltonly) {
      this->p_myPos(-1.0f);
      if(this->sameShown(tilt, this->myTiltPos)) this->p_myTiltPos(-1.0f); // already stored: toggle off
      else this->p_myTiltPos(tilt);
    }
    else if(this->tiltType != tilt_types::none) {
      if(tilt < 0) tilt = 0;
      if(this->sameShown(pos, this->myPos) && this->sameShown(tilt, this->myTiltPos)) {
        this->p_myPos(-1.0f);
        this->p_myTiltPos(-1.0f);
      }
      else {
        this->p_myPos(pos);
        this->p_myTiltPos(tilt);
      }
    }
    else {
      if(this->sameShown(pos, this->myPos)) this->p_myPos(-1.0f);
      else this->p_myPos(pos);
      this->p_myTiltPos(-1.0f);
    }
    this->commitMyPosition();
    this->emitState();
    return;
  }
  if(this->tiltType == tilt_types::tiltonly) {
    this->p_myPos(-1.0f);
    if(!this->sameShown(tilt, this->currentTiltPos)) {
      // settingMyPos set AFTER the call: checkMovement() runs on another task (loopTask vs the
      // HTTP handler). Set before, it could see settingMyPos true with the old tiltTarget, which
      // equals currentTiltPos on an idle device, and commit myTiltPos on the START position.
      if(this->sameShown(tilt, this->myTiltPos))
        this->moveToMyPosition();
      else
        this->moveToTarget(100, tilt);
      this->settingMyPos = true;
    }
    else if(this->sameShown(tilt, this->myTiltPos)) {
      // Clearing My: these motors are finicky, so first make sure we are at the My position
      // with a My command, then send the clear command.
      if(this->currentTiltPos != this->myTiltPos) {
        this->moveToMyPosition();
        this->settingMyPos = true;
      }
      else {
        SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
        this->settingPos = false;
        this->settingMyPos = true;
      }
    }
    else {
      this->p_myTiltPos(this->currentTiltPos);
      SomfyRemote::sendCommand(somfy_commands::My, SETMY_REPEATS);
    }
    this->commitMyPosition();
    this->emitState();
  }
  else if(this->tiltType != tilt_types::none) {
      if(tilt < 0) tilt = 0;
      if(!this->sameShown(pos, this->currentPos) || !this->sameShown(tilt, this->currentTiltPos)) {
        // settingMyPos AFTER the call: same race with checkMovement() as in the tiltonly branch.
        if(this->sameShown(pos, this->myPos) && this->sameShown(tilt, this->myTiltPos))
          this->moveToMyPosition();
        else
          this->moveToTarget(pos, tilt);
        this->settingMyPos = true;
      }
      else if(this->sameShown(pos, this->myPos) && this->sameShown(tilt, this->myTiltPos)) {
        // Clearing My: same sequence as in the tiltonly branch.
        if(this->currentPos != this->myPos || this->currentTiltPos != this->myTiltPos) {
          this->moveToMyPosition();
          this->settingMyPos = true;
        }
        else {
          SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
          this->settingPos = false;
          this->settingMyPos = true;
        }
      }
      else {
        this->p_myPos(this->currentPos);
        this->p_myTiltPos(this->currentTiltPos);
        SomfyRemote::sendCommand(somfy_commands::My, SETMY_REPEATS);
      }
      this->commitMyPosition();
      this->emitState();
  }
  else {
    if(!this->sameShown(pos, this->currentPos)) {
      // settingMyPos AFTER the call: same race with checkMovement() as in the tiltonly branch.
      if(this->sameShown(pos, this->myPos))
        this->moveToMyPosition();
      else
        this->moveToTarget(pos);
      this->settingMyPos = true;
    }
    else if(this->sameShown(pos, this->myPos)) {
      // Clearing My: same sequence as in the tiltonly branch.
      if(this->myPos != this->currentPos) {
        this->moveToMyPosition();
        this->settingMyPos = true;
      }
      else {
        SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
        this->settingPos = false;
        this->settingMyPos = true;
      }
    }
    else {
      this->p_myPos(currentPos);
      this->p_myTiltPos(-1);
      SomfyRemote::sendCommand(somfy_commands::My, SETMY_REPEATS);
      this->commitMyPosition();
      this->emitState();
    }
  }
}
// Forgets the My position. A motor that stores its own only does so with a long My press while it is
// there: setMyPosition() called with the stored values goes there, then sends that press.
void SomfyShade::clearMyPosition() {
  if(!this->supportsMyPosition() || !this->isIdle()) return;
  if(this->simMy()) {
    this->p_myPos(-1.0f);
    this->p_myTiltPos(-1.0f);
    this->commitMyPosition();
    this->emitState();
    return;
  }
  if(this->tiltType == tilt_types::tiltonly) {
    if(this->myTiltPos < 0.0f) return;
  }
  else {
    if(this->myPos < 0.0f && (this->tiltType == tilt_types::none || this->myTiltPos < 0.0f)) return;
    // Only one half stored: complete it, or setMyPosition() would see a new favorite and store it.
    if(this->tiltType != tilt_types::none) {
      if(this->myPos < 0.0f) this->p_myPos(this->currentPos);
      if(this->myTiltPos < 0.0f) this->p_myTiltPos(this->currentTiltPos);
    }
  }
  this->setMyPosition(this->myPos, this->myTiltPos);
}
// Learns the My position of a motor that ALREADY has one, without transmitting: a long My press
// there (setMyPosition path) would erase it. The device is physically stopped there, hence the
// current position is reset too.
bool SomfyShade::learnMyPosition(int8_t pos, int8_t tilt) {
  if(!this->supportsMyPosition() || this->simMy() || this->tiltType == tilt_types::tiltonly) return false;
  if(pos < 0 || pos > 100 || !this->isIdle()) return false;
  this->p_myPos(pos);
  this->p_currentPos(pos);
  this->p_target(pos);
  if(this->tiltType != tilt_types::none && tilt >= 0 && tilt <= 100) {
    this->p_myTiltPos(tilt);
    this->p_currentTiltPos(tilt);
    this->p_tiltTarget(tilt);
    this->commitTiltPosition();
  }
  this->commitMyPosition();
  this->commitShadePosition();
  this->emitState();
  return true;
}
void SomfyShade::repeatMy() {
  // My stops a moving motor.
  if(!this->isIdle() || this->hasPendingTiltStep()) return;
  const bool onFavorite = this->supportsMyPosition() && !this->simMy() && this->tiltType != tilt_types::tiltonly
    && this->myPos >= 0.0f && this->currentPos == this->myPos
    && (this->tiltType == tilt_types::none || this->currentTiltPos == this->myTiltPos);
  // moveToMyPosition() would send nothing here.
  if(onFavorite) SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
  else this->sendCommand(somfy_commands::My, this->repeats);
}
void SomfyShade::goToMy() {
  // My stops a moving motor, and only cancels a tilt by steps still waiting: go to the stored
  // position instead. Not stored, there is nowhere to go and My is sent as before.
  const bool tiltOnly = this->tiltType == tilt_types::tiltonly;
  const float pos = tiltOnly ? 100.0f : this->myPos;
  const float tilt = this->tiltType != tilt_types::none ? this->myTiltPos : -1.0f;
  const bool waiting = this->hasPendingTiltStep();
  if((!this->isIdle() || waiting) && this->supportsMyPosition() && (tiltOnly ? tilt : pos) >= 0.0f) {
    // Already on its way: a timed move would replace the motor's own favorite, more exact.
    // Not in the wind, whose sensor frames cancel the stop of a timed move but keep its target.
    if(!waiting && !this->ignoresDown() && this->target == pos && (tilt < 0.0f || this->tiltTarget == tilt)) { this->cancelMySetting(); return; }
    // Just leaving it: moveToTarget() sees no lift move to do and would let the motor run on.
    if(this->target != pos && this->currentPos == pos) this->sendCommand(somfy_commands::My, this->repeats);
    this->moveToTarget(pos, tilt);
  }
  else this->sendCommand(somfy_commands::My, this->repeats);
}
void SomfyShade::moveToMyPosition() {
  if(!this->isIdle()) return;
  DBG_PRINTLN("Moving to My Position");
  if(this->tiltType == tilt_types::tiltonly) {
    this->p_currentPos(100.0f);
    this->p_myPos(-1.0f);
  }
  if(this->currentPos == this->myPos) {
    if(this->tiltType != tilt_types::none) {
      if(this->currentTiltPos == this->myTiltPos) return;
    }
    else
      return;
  }
  if(this->myPos == -1 && (this->tiltType == tilt_types::none || this->myTiltPos == -1)) return;
  this->settingPos = this->settingTiltPos = false;
  if(this->simMy()) {
    DBG_PRINT("Moving to simulated favorite\n");
    // Do NOT set target here: moveToTarget() sets it together with moveStart/startPos. A new
    // target with a stale moveStart makes checkMovement() jump straight to the My position.
    this->moveToTarget(this->myPos, this->myTiltPos);
  }
  else {
    if(this->tiltType != tilt_types::tiltonly && this->myPos >= 0.0f && this->myPos <= 100.0f) this->p_target(this->myPos);
    if(this->myTiltPos >= 0.0f && this->myTiltPos <= 100.0f) this->p_tiltTarget(this->myTiltPos);
    SomfyRemote::sendCommand(somfy_commands::My, this->repeats);
  }
}
void SomfyShade::sendCommand(somfy_commands cmd) { this->sendCommand(cmd, this->repeats); }
void SomfyShade::sendCommand(somfy_commands cmd, uint8_t repeat, uint8_t stepSize) {
  // External entry point; SomfyRemote::sendCommand is the internal one.
  if(this->bitLength == 0) this->bitLength = somfy.transceiver.config.type;
  this->cancelMySetting();
  if(this->hasTiltSteps()) {
    // Any command replaces a tilt waiting for the motor. A My (Stop) with a tilt waiting and the
    // motor at rest then must not transmit: it would send it to its favorite position.
    const bool waiting = this->tiltStepPending >= 0.0f;
    this->clearTiltStepPending();
    if(cmd == somfy_commands::My && waiting && this->isIdle()) {
      this->p_target(this->currentPos);
      this->p_tiltTarget(this->currentTiltPos);
      return;
    }
  }
  // Status LED blink here, at the external entry point, not per repeat. A group does not
  // retransmit to its members, so one blink per group command.
  if(this->ledFeedback) statusLed.blink();
  // Web header indicator: showRadioActivity is global, its guard is inside emitRadioActivity().
  emitRadioActivity();
  if(cmd == somfy_commands::Up) {
    if(this->tiltType == tilt_types::euromode) {
      // Euromode needs a 2 s long press.
      SomfyRemote::sendCommand(cmd, TILT_REPEATS);
      this->p_target(0.0f);
    }
    else {
      SomfyRemote::sendCommand(cmd, repeat);
      if(this->tiltType == tilt_types::tiltonly) {
        this->p_target(100.0f);
        this->p_tiltTarget(0.0f);
        this->p_currentPos(100.0f);
      }
      else this->p_target(0.0f);
      if(this->tiltType == tilt_types::integrated) this->p_tiltTarget(0.0f);
    }
  }
  else if(cmd == somfy_commands::Down) {
    if(this->tiltType == tilt_types::euromode) {
      // Euromode needs a 2 s long press.
      SomfyRemote::sendCommand(cmd, TILT_REPEATS);
      this->p_target(100.0f);
    }
    else {
      SomfyRemote::sendCommand(cmd, repeat);
      if(this->tiltType == tilt_types::tiltonly) {
        this->p_target(100.0f);
        this->p_tiltTarget(100.0f);
        this->p_currentPos(100.0f);
      }
      else this->p_target(100.0f);
      if(this->tiltType == tilt_types::integrated) this->p_tiltTarget(100.0f);
    }
  }
  else if(cmd == somfy_commands::My) {
    if(this->isToggle() || this->shadeType == shade_types::drycontact)
      SomfyRemote::sendCommand(cmd, repeat);
    else if(this->shadeType == shade_types::drycontact2) return;
    else if(this->isIdle()) {
      if(!this->simMy() && this->myPos < 0.0f && (this->tiltType == tilt_types::none || this->myTiltPos < 0.0f))
        SomfyRemote::sendCommand(cmd, repeat);
      else
        this->moveToMyPosition();
      return;
    }
    else {
      SomfyRemote::sendCommand(cmd, repeat);
      if(this->tiltType != tilt_types::tiltonly) this->p_target(this->currentPos);
      this->p_tiltTarget(this->currentTiltPos);
    }
  }
  else if(cmd == somfy_commands::Toggle) {
    if(this->bitLength != 80) SomfyRemote::sendCommand(somfy_commands::My, repeat, stepSize);
    else SomfyRemote::sendCommand(somfy_commands::Toggle, repeat);
  }
  else if(this->isToggle() && cmd == somfy_commands::Prog) {
    SomfyRemote::sendCommand(somfy_commands::Toggle, repeat, stepSize);
  }
  else {
    SomfyRemote::sendCommand(cmd, repeat, stepSize);
  }
}
void SomfyGroup::sendCommand(somfy_commands cmd) { this->sendCommand(cmd, this->repeats); }
void SomfyGroup::sendCommand(somfy_commands cmd, uint8_t repeat, uint8_t stepSize) {
  this->haltAt = 0;
  // External entry point; SomfyRemote::sendCommand is the internal one.
  if(this->bitLength == 0) this->bitLength = somfy.transceiver.config.type;
  // Status LED blink here, at the external entry point, not per repeat. A group does not
  // retransmit to its members, so one blink per group command.
  if(this->ledFeedback) statusLed.blink();
  // Web header indicator: showRadioActivity is global, its guard is inside emitRadioActivity().
  emitRadioActivity();
  SomfyRemote::sendCommand(cmd, repeat, stepSize);

  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    if(this->linkedShades[i] != 0) {
      SomfyShade *shade = somfy.getShadeById(this->linkedShades[i]);
      if(shade) {
        if(shade->proto == radio_proto::GP_Remote && (cmd == somfy_commands::Up || cmd == somfy_commands::Down || cmd == somfy_commands::My)) {
          somfy_frame_t frame;
          frame.cmd = shade->transformCommand(cmd);
          frame.repeats = repeat;
          shade->triggerGPIOs(frame);
        }
        shade->markSent(cmd);
        shade->processInternalCommand(cmd, repeat, stepSize);
        shade->emitCommand(cmd, "group", this->getRemoteAddress());
      }
    }
  }
  this->updateFlags();
  this->emitState();

}
void SomfyGroup::moveToTarget(float pos, float tilt) {
  // Unlike sendCommand (one frame on the group channel), each member may need a different
  // direction to reach the same percentage, so each one goes through SomfyShade::moveToTarget().
  // tilt is passed only to members with tilt: a member without tilt already at the target could
  // otherwise read a leftover tilt comparison as a movement request.
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    if(this->linkedShades[i] != 0) {
      SomfyShade *shade = somfy.getShadeById(this->linkedShades[i]);
      if(shade) shade->moveToTarget(pos, (shade->tiltType != tilt_types::none) ? tilt : -1.0f);
    }
  }
  this->updateFlags();
  this->emitState();
}
// Tilt only: each member gets its CURRENT position as `pos`, which SomfyShade::moveToTarget()
// reads as "lift unchanged, tilt only". Members without tilt are skipped.
void SomfyGroup::moveTiltOnly(float tilt) {
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    if(this->linkedShades[i] != 0) {
      SomfyShade *shade = somfy.getShadeById(this->linkedShades[i]);
      if(shade && shade->tiltType != tilt_types::none) shade->moveToTarget(shade->currentPos, tilt);
    }
  }
  this->updateFlags();
  this->emitState();
}
void SomfyShade::sendTiltCommand(somfy_commands cmd) {
  this->cancelMySetting();
  if(this->hasTiltSteps()) {
    // Tilt buttons on a step shade: no plain Up/Down, which an integrated motor takes as a full
    // lift move, and no My that a motor at rest takes as "go to favorite".
    if(cmd == somfy_commands::Up) this->moveToTiltTarget(0.0f);
    else if(cmd == somfy_commands::Down) this->moveToTiltTarget(100.0f);
    else if(cmd == somfy_commands::My) this->sendCommand(somfy_commands::My, this->repeats);
    return;
  }
  if(cmd == somfy_commands::Up) {
    SomfyRemote::sendCommand(cmd, this->tiltType == tilt_types::tiltmotor ? TILT_REPEATS : this->repeats);
    this->p_tiltTarget(0.0f);
  }
  else if(cmd == somfy_commands::Down) {
    SomfyRemote::sendCommand(cmd, this->tiltType == tilt_types::tiltmotor ? TILT_REPEATS : this->repeats);
    this->p_tiltTarget(100.0f);
  }
  else if(cmd == somfy_commands::My) {
    SomfyRemote::sendCommand(cmd, this->tiltType == tilt_types::tiltmotor ? TILT_REPEATS : this->repeats);
    this->p_tiltTarget(this->currentTiltPos);
  }
}
// Tilt by steps: how long one step keeps the motor running.
uint32_t SomfyShade::tiltStepMs() {
  return max((uint32_t)this->stepSize, this->tiltSteps > 0 ? this->tiltTimeDown / this->tiltSteps : (uint32_t)0);
}
// A lift move just ended on a step shade: the motor needs a moment to come to rest before it can
// take steps. If the board started the move to a position (ownMove), a tilt still to do waits for
// it; checkMovement() then hands it to the radio queue. Any other move only sets the wait, and the
// tilt target stays: after a My to a favorite or a remote command the motor turns the slats by
// itself, and steps that also moved the lift have already been sent.
void SomfyShade::stepTiltAfter(uint32_t pause, bool ownMove) {
  // Never shortens a wait already running (steps that also moved the lift end here too).
  const uint32_t until = millis() + pause;
  if(!this->tiltStepBusy || (int32_t)(until - this->tiltStepBusyUntil) > 0) this->tiltStepBusyUntil = until;
  this->tiltStepBusy = true;
  if(!ownMove) return;
  if(this->tiltStepPending < 0.0f && fabsf(this->tiltTarget - this->currentTiltPos) > 0.0001f) this->tiltStepPending = this->tiltTarget;
  this->settingTiltPos = false;
  this->p_tiltTarget(this->currentTiltPos);
}
void SomfyShade::sendPendingTiltStep() {
  const float target = this->tiltStepPending;
  this->clearTiltStepPending();
  if(target >= 0.0f) this->moveToTiltTarget(target);
}
// One StepUp/StepDown frame to the tilt target. The step count is rounded from the current
// estimate, which then follows the steps actually sent (stepTargets(), via processFrame()), so the
// rounding remainder carries over to the next move instead of adding up.
void SomfyShade::stepToTiltTarget(float target) {
  const int8_t dir = target > this->currentTiltPos ? 1 : -1;
  const float ratio = dir > 0 || this->tiltTimeUp == 0 ? 1.0f : (float)this->tiltTimeDown / (float)this->tiltTimeUp;
  const float perStep = 100.0f / this->tiltSteps * ratio;
  int32_t steps = lroundf(fabsf(target - this->currentTiltPos) / perStep);
  if(steps > 0) {
    // After a lift move down, the first steps up don't turn the slats yet: send them as well.
    if(dir < 0) steps += this->tiltExtraLeft;
    // To an end of the tilt, a margin re-syncs the slats against their stop: closed, the extra
    // steps (at the bottom of the lift they do nothing; elsewhere they lower it by as many steps);
    // open, one step.
    if(target >= 100.0f) steps += this->tiltExtraSteps;
    else if(target <= 0.0f) steps += 1;
  }
  steps = min(steps, (int32_t)TILT_STEPS_MAX); // 7 bits in the frame
  this->settingTiltPos = false;
  if(steps == 0) {
    this->p_tiltTarget(this->currentTiltPos);
    return;
  }
  DBG_PRINTF("Moving Tilt to %.2f%% from %.2f%% using %d steps\n", target, this->currentTiltPos, (int)steps);
  this->txHold = true;
  SomfyRemote::sendCommand(dir < 0 ? somfy_commands::StepUp : somfy_commands::StepDown, this->repeats, (uint8_t)steps);
  this->txHold = false;
  // The motor stops on its own after the steps: no My. Until then a new tilt waits.
  this->tiltStepBusy = true;
  this->tiltStepBusyUntil = millis() + (uint32_t)steps * this->tiltStepMs() + TILT_STEP_MARGIN_MS;
}
void SomfyShade::moveToTiltTarget(float target) {
  if(this->hasTiltSteps() && target >= 0.0f && target <= 100.0f) {
    this->clearTiltStepPending();
    // A step command while the motor still turns stops it and reverses: wait until it is at rest.
    if(this->tiltStepBusy || this->direction != 0 || this->currentPos != this->target) this->tiltStepPending = target;
    else this->stepToTiltTarget(target);
    return;
  }
  somfy_commands cmd = somfy_commands::My;
  if(target < this->currentTiltPos)
    cmd = somfy_commands::Up;
  else if(target > this->currentTiltPos)
    cmd = somfy_commands::Down;
  if(target >= 0.0f && target <= 100.0f) {
    // Rearm tiltStart/startTiltPos with the target, as in moveToTarget(): otherwise
    // checkMovement() sees the tilt travel as already elapsed and jumps.
    if(cmd != somfy_commands::My) this->setTiltMovement(cmd == somfy_commands::Up ? -1 : 1);
    // Only send a command if the lift is not moving.
    if(this->currentPos == this->target || this->tiltType == tilt_types::tiltmotor) {
      if(cmd != somfy_commands::My) {
        DBG_PRINT("Moving Tilt to ");
        DBG_PRINT(target);
        DBG_PRINT("% from ");
        DBG_PRINT(this->currentTiltPos);
        DBG_PRINT("% using ");
        DBG_PRINTLN(translateSomfyCommand(cmd));
        this->txHold = true;
        SomfyRemote::sendCommand(cmd, this->tiltType == tilt_types::tiltmotor ? TILT_REPEATS : this->repeats);
        this->txHold = false;
      }
      // If the blind is currently moving then the command to stop it
      // will occur on its own when the tilt target is set.
    }
    this->p_tiltTarget(target);
    // Inside the guard: outside [0,100] nothing was set and the flag would send an unwanted My.
    if(cmd != somfy_commands::My) this->settingTiltPos = true;
  }
}
void SomfyShade::moveToTarget(float pos, float tilt) {
  this->cancelMySetting();
  somfy_commands cmd = somfy_commands::My;
  // Dry contact: no mid position, any target maps to on/off. SomfyDispatch ignores Up and Down for
  // a drycontact, so the generic code below would only toggle when nothing should happen.
  // Handled here so group members, the dashboard slider, REST, MQTT and schedules are all covered.
  // Goes through SomfyShade::sendCommand(), which has the per-type handling.
  if(this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2) {
    bool wantOn = pos >= 50.0f;
    if(this->shadeType == shade_types::drycontact2) {
      // Two distinct commands: reasserting the state when already right corrects estimate drift.
      this->sendCommand(wantOn ? somfy_commands::Down : somfy_commands::Up);
    }
    else if((this->currentPos >= 50.0f) != wantOn) {
      // A single toggling command: send it only when the state differs, or "off at 23:00" would
      // turn on something already off.
      this->sendCommand(somfy_commands::My);
    }
    return;
  }
  if(this->isToggle()) {
    if(this->isIdle() && (this->currentPos >= 50.0f) != (pos >= 50.0f)) this->sendCommand(somfy_commands::My);
    return;
  }
  if(this->hasTiltSteps()) {
    // Schedules, scenes, groups and positions with a tilt come here, not to moveToTiltTarget().
    if(pos == this->currentPos && tilt >= 0.0f) {
      this->moveToTiltTarget(tilt);
      return;
    }
    // A lift move replaces a tilt waiting for the motor; its own tilt follows once it is there.
    if(pos != this->currentPos) this->clearTiltStepPending();
  }
  if(this->tiltType == tilt_types::tiltonly) {
    this->p_target(100.0f);
    this->p_myPos(-1.0f);
    this->p_currentPos(100.0f);
    pos = 100;
    if(tilt < this->currentTiltPos) cmd = somfy_commands::Up;
    else if(tilt > this->currentTiltPos) cmd = somfy_commands::Down;
  }
  else {
    if(pos < this->currentPos)
      cmd = somfy_commands::Up;
    else if(pos > this->currentPos)
      cmd = somfy_commands::Down;
    else if(tilt >= 0 && tilt < this->currentTiltPos)
      cmd = somfy_commands::Up;
    else if(tilt >= 0 && tilt > this->currentTiltPos)
      cmd = somfy_commands::Down;
    // End stop requested while the estimate is already there: send anyway to correct drift (the
    // motor ignores a stop it is at). Not with a tilt request nor on integrated/Euro motors, where
    // Down at the stop tilts the slats.
    else if(tilt < 0 && (this->tiltType == tilt_types::none || this->tiltType == tilt_types::tiltmotor) && (pos == 0.0f || pos == 100.0f))
      cmd = pos == 0.0f ? somfy_commands::Up : somfy_commands::Down;
  }
  if(cmd != somfy_commands::My) {
    DBG_PRINT("Moving to ");
    DBG_PRINT(pos);
    DBG_PRINT("% from ");
    DBG_PRINT(this->currentPos);
    if(tilt >= 0) {
      DBG_PRINT(" tilt ");
      DBG_PRINT(tilt);
      DBG_PRINT("% from ");
      DBG_PRINT(this->currentTiltPos);
    }
    DBG_PRINT("% using ");
    DBG_PRINTLN(translateSomfyCommand(cmd));
    // target/tiltTarget MUST be set BEFORE SomfyRemote::sendCommand(): it runs
    // processFrame(frame, true), which resets moveStart/startPos while the HTTP handlers run on
    // another task than loopTask. Set after, checkMovement() could see the OLD target (equal to the
    // idle position), conclude isAtTarget() and commit on the START position.
    // The dead-reckoning timer (moveStart/startPos) MUST be rearmed here together with target:
    // otherwise it is only rearmed when processWaitingFrame() handles the frame, and a new target
    // with a stale timer makes checkMovement() jump instead of animating.
    this->setMovement(cmd == somfy_commands::Up ? -1 : 1);
    this->settingPos = true;
    this->p_target(pos);
    if(tilt >= 0) {
      this->p_tiltTarget(tilt);
      this->settingTiltPos = true;
    }
    this->txHold = true;
    // The motor starts on the first frame, moveStart is taken after the last one.
    const uint32_t txStart = millis();
    SomfyRemote::sendCommand(cmd, this->tiltType == tilt_types::euromode ? TILT_REPEATS : this->repeats);
    this->slotsLead = millis() - txStart + SLOTS_REACT_MS;
    this->txHold = false;
  }
}
