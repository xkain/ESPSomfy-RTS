// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef SOMFY_H
#define SOMFY_H
#include "ConfigSettings.h"
#include "web/WResp.h"
#include <atomic>
// The radio layer (low-level RTS protocol, CC1101 driver) has its own headers; this file holds the
// domain model (Room/Remote/Shade/Group/ShadeController) built on top of it.
#include "SomfyRadioCodec.h"
#include "SomfyRadioDriver.h"

#define SOMFY_MAX_SHADES 32
#define SOMFY_MAX_GROUPS 16
#define SOMFY_MAX_LINKED_REMOTES 15
// Slots 1..7 at their original position in shades.cfg, 8..15 at the end of the version-27 block.
#define SOMFY_LEGACY_LINKED_REMOTES 7
// A literal, not a subtraction: check_config_layout.py only resolves numeric #defines.
#define SOMFY_EXTRA_LINKED_REMOTES 8
static_assert(SOMFY_LEGACY_LINKED_REMOTES + SOMFY_EXTRA_LINKED_REMOTES == SOMFY_MAX_LINKED_REMOTES,
  "linked slots");
#define SOMFY_MAX_GROUPED_SHADES 32
#define SOMFY_MAX_FAVS 6
#define SOMFY_MAX_ROOMS 32
#define SOMFY_MAX_REPEATERS 7
#define SOMFY_MAX_LISTENERS 14
#define SOMFY_MAX_REMOTE_NAMES 32

#define SECS_TO_MILLIS(x) ((x) * 1000)
#define MINS_TO_MILLIS(x) SECS_TO_MILLIS((x) * 60)

#define SOMFY_SUN_TIMEOUT MINS_TO_MILLIS(2)
#define SOMFY_NO_SUN_TIMEOUT MINS_TO_MILLIS(20)

#define SOMFY_WIND_TIMEOUT SECS_TO_MILLIS(2)
#define SOMFY_NO_WIND_TIMEOUT MINS_TO_MILLIS(12)
#define SOMFY_NO_WIND_REMOTE_TIMEOUT SECS_TO_MILLIS(30)

// Frame repeats for commands that must emulate a long press: My learning (SETMY_REPEATS) and
// tilt/euromode toggle (TILT_REPEATS). Here because SomfyDispatch.cpp and SomfyPositioning.cpp use them.
#define SETMY_REPEATS 35
#define TILT_REPEATS 15
// The group wizard's long Prog press asks for 40; beyond that a burst would hold the calling task
// for more than 6 s.
#define MAX_TX_REPEATS 40

// Domain-model enums; the radio protocol ones (radio_proto, somfy_commands) are in SomfyRadioCodec.h.
enum class group_types : byte {
  channel = 0x00, // paired: every motor knows the group address, one frame moves them all
  free = 0x01     // not paired: one command per member, with its own address
};
inline group_types toGroupType(uint8_t v) { return v == 0x01 ? group_types::free : group_types::channel; }
enum class shade_types : byte {
  roller = 0x00,
  blind = 0x01,
  ldrapery = 0x02,
  awning = 0x03,
  shutter = 0x04,
  garage1 = 0x05,
  garage3 = 0x06,
  rdrapery = 0x07,
  cdrapery = 0x08,
  drycontact = 0x09,
  drycontact2 = 0x0A,
  lgate = 0x0B,
  cgate = 0x0C,
  rgate = 0x0D,
  lgate1 = 0x0E,
  cgate1 = 0x0F,
  rgate1 = 0x10
};
enum class tilt_types : byte {
  none = 0x00,
  tiltmotor = 0x01,
  integrated = 0x02,
  tiltonly = 0x03,
  euromode = 0x04
};
// Values from the network or read from a file: out of range -> default, never a blind cast.
inline shade_types toShadeType(uint8_t v) { return v <= static_cast<uint8_t>(shade_types::rgate1) ? static_cast<shade_types>(v) : shade_types::roller; }
inline tilt_types toTiltType(uint8_t v) { return v <= static_cast<uint8_t>(tilt_types::euromode) ? static_cast<tilt_types>(v) : tilt_types::none; }
inline radio_proto toRadioProto(uint8_t v) {
  switch(v) {
    case 0x00: case 0x01: case 0x02: case 0x08: case 0x09: return static_cast<radio_proto>(v);
    default: return radio_proto::RTS;
  }
}
enum class somfy_flags_t : byte {
    SunFlag = 0x01,
    SunSensor = 0x02,
    DemoMode = 0x04,
    Windy = 0x10,
    Sunny = 0x20,
    SimMy = 0x80
};
enum class gpio_flags_t : byte {
  LowLevelTrigger = 0x01
};
// Output mode of a switch (drycontact, drycontact2), a device property whatever the protocol.
// In RTS the transmitted frame does NOT change: only state tracking follows, `currentPos` falling
// back by itself in pulse mode. It DECLARES how the receiver is configured; it is not a command.
// Pulse duration bounds: the floor rejects a value too short for a mechanical relay to pull in;
// the ceiling keeps an absurd input from holding a contact closed for a minute.
#define SWITCH_PULSE_MIN_MS 50
#define SWITCH_PULSE_MAX_MS 10000
#define TILT_DEAD_MAX_MS 5000
// Tilt by motor steps (80-bit RTS, integrated tilt): a step frame carries at most 127 steps.
#define TILT_STEPS_MAX 127
// Pause after a lift move before the first step frame, so that the motor is at rest when the
// steps arrive. Without it, a step frame in the other direction while the motor still runs
// would stop the motor and reverse it, and part of the steps would be lost.
#define TILT_STEP_PAUSE_MS 500       // after a stop with My
#define TILT_STEP_END_PAUSE_MS 1500  // after the motor ran to its end position and stopped by itself
#define TILT_STEP_END_SHARE 25       // ... plus this share (%) of the move's time, for a short estimate
#define TILT_STEP_MARGIN_MS 300      // added to the time a step move takes
enum class switch_output_t : byte {
  latching = 0x00,
  pulse = 0x01
};
// Displayed state wording (a lamp is lit, a gate open, a pump running). Presentation only: the UI
// goes through a single point, shadeStateLabel() in 70-somfy.js.
enum class switch_vocab_t : byte {
  onOff = 0x00,       // On / Off
  litUnlit = 0x01,    // Lit / Unlit
  openClosed = 0x02,  // Open / Closed
  activeIdle = 0x03   // Active / Idle
};

class SomfyRoom {
  public:
    uint8_t roomId = 0;
    char name[21] = "";
    int8_t sortOrder = 0;
    void clear();
    bool save();
    bool fromJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
    void emitState(const char *evt = "roomState");
    void emitState(uint8_t num, const char *evt = "roomState");
    void publish();
    void unpublish();
    static void unpublish(uint8_t id);
};

class SomfyRemote {
  // These sizes for the data have been
  // confirmed.  The address is actually 24bits
  // and the rolling code is 16 bits.
  protected:
    char m_remotePrefId[11] = "";
    uint32_t m_remoteAddress = 0;
  public:
    radio_proto proto = radio_proto::RTS;
    uint8_t gpioFlags = 0;
    int8_t gpioDir = 0;
    uint8_t gpioUp = 0;
    uint8_t gpioDown = 0;
    uint8_t gpioMy = 0;
    uint32_t gpioRelease = 0;
    somfy_frame_t lastFrame;
    bool flipCommands = false;
    // LED blink on each command sent to THIS device / group. A dedicated field, not a free bit of
    // `flags`: SomfyGroup::updateFlags() rebuilds that byte from the member devices and would
    // silently erase a group preference stored there.
    bool ledFeedback = false;
    // Chosen virtual remote, a pack id (../audit/CONTRAT-TELECOMMANDES-v1.md). Empty = the one the
    // UI derives from the type. The firmware only stores it.
    char remoteModel[33] = "";
    bool setRemoteModel(const char *id);
    uint16_t lastRollingCode = 0;
    uint8_t flags = 0;
    uint8_t bitLength = 0;
    uint8_t repeats = 1;
    virtual void markSent(somfy_commands cmd) {}
    virtual void touchSent() {}
    virtual bool isLastCommand(somfy_commands cmd);
    char *getRemotePrefId() {return m_remotePrefId;}
    virtual void toJSON(JsonFormatter &json);
    virtual void setRemoteAddress(uint32_t address);
    virtual uint32_t getRemoteAddress();
    virtual uint16_t getNextRollingCode();
    virtual uint16_t setRollingCode(uint16_t code);
    bool hasSunSensor();
    bool simMy();
    void setSunSensor(bool bHasSensor);
    void setSimMy(bool bSimMy);
    virtual void sendCommand(somfy_commands cmd);
    virtual void sendCommand(somfy_commands cmd, uint8_t repeat, uint8_t stepSize = 0);
    void sendSensorCommand(int8_t isWindy, int8_t isSunny, uint8_t repeat);
    void repeatFrame(uint8_t repeat);
    virtual uint16_t p_lastRollingCode(uint16_t code);
    somfy_commands transformCommand(somfy_commands cmd);
    virtual void triggerGPIOs(somfy_frame_t &frame);
   
};
// Received, never transmitted: kept out of SomfyRemote, whose transmit state (lastFrame, gpio*...)
// would make each slot 80 bytes instead of 12, times 32 x SOMFY_MAX_LINKED_REMOTES.
class SomfyLinkedRemote {
  protected:
    uint32_t m_remoteAddress = 0;
  public:
    // Last received RSSI (dBm), updated in RAM on each valid frame (see SomfyShade::processFrame).
    // -128 (INT8_MIN) = no frame received since boot.
    static const int8_t RSSI_UNKNOWN = -128;
    uint32_t lastRxMs = 0;
    // Displayed, never compared: RAM only. One NVS key per slot filled up the NVS at 15 slots.
    uint16_t lastRollingCode = 0;
    int8_t lastRssi = RSSI_UNKNOWN;
    // What the MQTT broker holds for remotes/N/rssi; 127 = never published.
    int8_t pubRssi = 127;
    void setRemoteAddress(uint32_t address) { this->m_remoteAddress = address; }
    uint32_t getRemoteAddress() { return this->m_remoteAddress; }
    void setRollingCode(uint16_t code) { this->lastRollingCode = code; }
    int32_t lastRxAgo();
    void toJSON(JsonFormatter &json);
};
struct SomfyLastSent {
  uint32_t ms = 0;
  somfy_commands cmd = somfy_commands::My;
  void mark(somfy_commands c) { this->ms = millis() | 1; this->cmd = c; }
  void touch() { this->ms = millis() | 1; }
  int32_t ago() const { return this->ms ? (int32_t)((millis() - this->ms) / 1000) : -1; }
};
class SomfyShade : public SomfyRemote {
  protected:
    uint8_t shadeId = 255;
    // millis()-based timestamps: kept at 32 bits to match millis()'s own wraparound modulus
    // (~49.7 days). Widening these to 64 bits would silently break the unsigned-subtraction
    // rollover-safe comparisons used against them (curTime - this->xxx), since the subtraction
    // would then wrap at 2^64 instead of at the 2^32 boundary millis() itself wraps at.
    uint32_t moveStart = 0;
    uint32_t tiltStart = 0;
    uint32_t noSunStart = 0;
    uint32_t sunStart = 0;
    uint32_t windStart = 0;
    uint32_t windLast = 0;
    uint32_t noWindStart = 0;
    bool noSunDone = true;
    bool sunDone = true;
    bool windDone = true;
    bool noWindDone = true;
    float startPos = 0.0f;
    float startTiltPos = 0.0f;
    bool settingMyPos = false;
    bool settingPos = false;
    bool settingTiltPos = false;
    volatile bool txHold = false;
    uint32_t awaitMy = 0;
    // Tilt by steps, runtime only. While the motor is busy with steps or still coming to rest after
    // a lift move, a tilt request is kept in tiltStepPending (-1 = none); checkMovement() hands it to
    // the radio queue once the motor is at rest.
    bool tiltStepBusy = false;
    uint32_t tiltStepBusyUntil = 0;
    float tiltStepPending = -1.0f;
    bool tiltStepQueued = false; // a ShadeTiltStep job for tiltStepPending is in the radio queue
    // The lift move in progress comes from steps (more steps than the slats take), not from a lift
    // command: a step frame then adds to it instead of stopping it.
    bool stepMove = false;
    void stepTiltAfter(uint32_t pause, bool ownMove);
    void stepToTiltTarget(float target);
    uint32_t tiltStepMs();
  public:
    SomfyLastSent lastSent;
    void markSent(somfy_commands cmd) override { this->lastSent.mark(cmd); }
    void touchSent() override { this->lastSent.touch(); }
    uint8_t roomId = 0;
    int8_t sortOrder = 0;
    bool flipPosition = false;
    shade_types shadeType = shade_types::roller;
    tilt_types tiltType = tilt_types::none;
    float currentPos = 0.0f;
    float currentTiltPos = 0.0f;
    int8_t lastMovement = 0;
    int8_t direction = 0; // 0 = stopped, 1=down, -1=up.
    int8_t tiltDirection = 0; // 0=stopped, 1=clockwise, -1=counter clockwise
    float target = 0.0f;
    float tiltTarget = 0.0f;
    float myPos = -1.0f;
    float myTiltPos = -1.0f;
    uint8_t favPos[SOMFY_MAX_FAVS] = {25, 50, 75, 255, 255, 255};
    uint8_t favTilt[SOMFY_MAX_FAVS] = {25, 50, 75, 255, 255, 255};
    SomfyLinkedRemote linkedRemotes[SOMFY_MAX_LINKED_REMOTES];
    bool paired = false;
    int8_t validateJSON(JsonObject &obj);
    void toJSONRef(JsonFormatter &json);
    // Maskable variant of the light format: it serves a group's `linkedShades`, so it also goes
    // through the discovery document.
    void toJSONRef(JsonFormatter &json, bool secrets);
    int8_t fromJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json) override;
    // Maskable variant: `secrets = false` zeroes `remoteAddress` and `lastRollingCode` and empties
    // `linkedRemotes`, never removing a key (see SomfySerialize.cpp). That pair is enough to forge a
    // valid RTS frame and drive the devices around the PIN. The one-argument overload delegates here
    // with secrets = true: one serialization body, two would drift apart.
    void toJSON(JsonFormatter &json, bool secrets);
    
    char name[21] = "";
    void setShadeId(uint8_t id) { shadeId = id; }
    uint8_t getShadeId() { return shadeId; }
    uint32_t upTime = 10000;
    uint32_t downTime = 10000;
    // tiltTimeUp = time to bring the slats flat (tiltDirection < 0), tiltTimeDown = time to close
    // them (tiltDirection > 0), same mapping as upTime/downTime. A v26 or older file gives both the
    // single legacy tiltTime (see ConfigFile.cpp).
    uint32_t tiltTimeUp = 7000;
    uint32_t tiltTimeDown = 7000;
    uint16_t tiltDeadTime = 0;
    // Travel dead zone: with a physical bottom limit the motor runs a few seconds AFTER the bottom
    // bar has landed (the slats compress, the position no longer changes); going up they decompress
    // BEFORE the bar lifts. One mechanical dead zone at the bottom, crossed both ways.
    //   slackDown: end of descent, position already at 100 % while the motor finishes.
    //   slackUp:   start of ascent, position held at 100 % until the slack is taken up --
    //              applied ONLY when the move starts from the bottom stop (see checkMovement).
    // upTime/downTime keep their meaning: full motor travel, stop to stop. The USEFUL travel (mapped
    // to 0-100 %) is derived from them. 0 = no dead zone, the default.
    uint32_t slackUp = 0;
    uint32_t slackDown = 0;
    // USEFUL travel: the part of the motor travel that actually moves the device, the only part
    // mapped to 0-100 %. Every TIME to PERCENT conversion must go through here -- checkMovement() and
    // also SomfyDispatch's step commands. 1 ms floor: an inconsistent config (dead zone >= travel
    // time) must never divide by zero. Callers' `if(upTime == 0) return;` guards test the raw value:
    // they mean "no travel time configured", a different question.
    uint32_t usefulUpTime() const { return this->upTime > this->slackUp ? this->upTime - this->slackUp : 1; }
    uint32_t usefulDownTime() const { return this->downTime > this->slackDown ? this->downTime - this->slackDown : 1; }
    // Both slacks timed on a roller shutter: 99 % = bottom landed with the slots open, 100 % = slats
    // packed. The last 2 % of travel then map to 98-99 %, 0-98 % is unchanged.
    bool hasSlots() const { return this->shadeType == shade_types::shutter && this->tiltType == tilt_types::none && this->slackUp > 0 && this->slackDown > 0; }
    // How much earlier the My is sent when only opening the slots (see moveToTarget). Runtime only.
    uint32_t slotsLead = 0;
    // Variable speed of a rolled-up curtain: time at which mid-travel is reached, measured from the
    // motor start (bottom stop for upMidTime, top for downMidTime). 0 = linear.
    uint32_t upMidTime = 0;
    uint32_t downMidTime = 0;
    // For tilt_types::integrated, tilt/lift order per direction: true = tilt first, then lift. Some
    // motors (80-bit remotes) lift first when closing and only tilt at the stop. With false for a
    // direction, checkMovement() (SomfyPositioning.cpp) takes the tilt_types::tiltmotor path: normal
    // lift, then stop + moveToTiltTarget() once the position is reached.
    bool tiltFirstOnOpen = true;
    bool tiltFirstOnClose = true;
    uint16_t stepSize = 100;
    // Tilt by motor steps, for 80-bit RTS motors with integrated tilt (hasTiltSteps()). A tilt target
    // is reached with one StepUp/StepDown frame instead of a timed move stopped by My.
    //   tiltSteps:      steps from fully open to fully closed slats. 0 = off, tilt by time.
    //   tiltExtraSteps: steps up that don't turn the slats yet, on the first tilt up after a lift
    //                   move down (they only start to turn after these). They do lift the blind,
    //                   like any step, and count for the lift. tiltSteps + tiltExtraSteps <= 127.
    // One tilt step turns the slats by 100/tiltSteps going down, and by tiltTimeDown/tiltTimeUp of
    // that going up: a step is a fixed stretch of motor running time, and the motor turns less in it
    // going up. stepSize stays the duration of a step for the lift.
    uint8_t tiltSteps = 0;
    uint8_t tiltExtraSteps = 0;
    // Extra steps still to take up, set by a lift move down, cleared by a lift move up or by
    // slats that open. Runtime only.
    uint8_t tiltExtraLeft = 0;
    bool hasTiltSteps() const;
    // Every write goes through here (API, backup, shades.cfg): both fit one step frame together.
    void setTiltSteps(int32_t steps, int32_t extra) {
      this->tiltSteps = (uint8_t)constrain(steps, (int32_t)0, (int32_t)TILT_STEPS_MAX);
      this->tiltExtraSteps = (uint8_t)constrain(extra, (int32_t)0, (int32_t)(TILT_STEPS_MAX - this->tiltSteps));
    }
    // A Stop, a lift command or a frame from a remote: the waiting tilt no longer applies.
    void clearTiltStepPending() { this->tiltStepPending = -1.0f; this->tiltStepQueued = false; }
    bool hasPendingTiltStep() const { return this->tiltStepPending >= 0.0f; }
    // Radio queue, job ShadeTiltStep: sends the waiting tilt, if there still is one.
    void sendPendingTiltStep();
    // Switches only (drycontact, drycontact2); ignored by every other type.
    switch_output_t outputMode = switch_output_t::latching;
    uint16_t pulseTime = 200;
    switch_vocab_t stateVocab = switch_vocab_t::onOff;
    // Commissioning steps done, one bit per step (SETUP_BIT in 72-setup.js). The card's "to finish"
    // badge comes from the gap with what the type requires.
    uint8_t setupSteps = 0;
    // Pulse-mode release deadline. Runtime only: never written to shades.cfg, a released contact
    // being the only state worth restoring at boot.
    uint32_t pulseExpires = 0;
    // Travel curve derived from the mid-travel times. Written by loopTask only (checkMovement),
    // recomputed when the times' signature changes: async_tcp only writes the inputs.
    float curveUp = 0.0f;
    float curveDown = 0.0f;
    uint32_t curveSig = 0xFFFFFFFFu;
    bool save();
    bool isIdle();
    bool isInGroup();
    void checkMovement();
    void processFrame(somfy_frame_t &frame, bool internal = false, bool stale = false);
    void processInternalCommand(somfy_commands cmd, uint8_t repeat = 1, uint8_t steps = 1);
    bool stepTargets(int8_t dir, uint8_t steps);
    void setTiltMovement(int8_t dir);
    void setMovement(int8_t dir);
    void setTarget(float target);
    bool isAtTarget();
    bool isToggle();
    bool isDryContact();
    bool ignoresDown() { return this->windLast && millis() - this->windLast < SOMFY_NO_WIND_REMOTE_TIMEOUT; }
    bool supportsMyPosition();
    void moveToTarget(float pos, float tilt = -1.0f);
    void moveToTiltTarget(float target);
    void sendTiltCommand(somfy_commands cmd);
    void sendCommand(somfy_commands cmd);
    void sendCommand(somfy_commands cmd, uint8_t repeat, uint8_t stepSize = 0);
    bool isLastCommand(somfy_commands cmd) override;
    // 0, or -19 when all SOMFY_MAX_LINKED_REMOTES slots are taken.
    int8_t linkRemote(uint32_t remoteAddress, uint16_t rollingCode = 0);
    bool unlinkRemote(uint32_t remoteAddress);
    void emitState(const char *evt = "shadeState");
    void emitState(uint8_t num, const char *evt = "shadeState");
    void emitCommand(somfy_commands cmd, const char *source, uint32_t sourceAddress, const char *evt = "shadeCommand");
    void emitCommand(uint8_t num, somfy_commands cmd, const char *source, uint32_t sourceAddress, const char *evt = "shadeCommand");
    void setMyPosition(float pos, float tilt = -1.0f);
    void clearMyPosition();
    // Any other command before the favorite is reached: the My press on arrival no longer applies.
    void cancelMySetting() { this->settingMyPos = false; }
    static void setFavorites(uint8_t *dst, JsonArray arr);
    bool learnMyPosition(int8_t pos, int8_t tilt = -1);
    void moveToMyPosition();
    // Reliability repeat of a My: also sent when the estimate is already on the favorite, since the
    // motor may have missed the first one. A motor resting on its favorite ignores it.
    void repeatMy();
    void processWaitingFrame();
    void publish();
    void unpublish();
    static void unpublish(uint8_t id);
    static void unpublish(uint8_t id, const char *topic);
    void publishState();
    // SINGLE publisher of the `flags`-derived topics (`sunFlag`, `sunny`, `windy`), called by both
    // publishState() and publishMovementState(): publishState() only runs when a device is saved
    // and on broker connect, so a runtime flag change (sun/wind sensor, remote, MQTT) would never
    // be published. `sunFlag`/`sunny` only if hasSunSensor() (removed otherwise), `windy` always.
    void publishFlags();
    void publishSlots(bool force);
    void publishSlotsDisco();
    static void unpublishSlotsDisco(uint8_t id);
    // MQTT publish of the six topics that change during a move, plus the flags. Called on every
    // SomfyShadeController::loop() pass: compares the current state to what was ACTUALLY published
    // and sends only the difference (as SomfyExpose.cpp's masks: never assume what the broker holds).
    void publishMovementState();
    // What the broker holds for these six topics. -2 = never published: transformPosition() returns
    // -1..100 and directions are -1..1. Refreshed by publishState(), which republishes these topics
    // when a device is saved and on broker connect.
    int8_t pubPosition = -2;
    int8_t pubTarget = -2;
    int8_t pubSlots = -2;
    int8_t pubClosure = -2;
    int8_t pubDirection = -2;
    int8_t pubTiltPosition = -2;
    int8_t pubTiltTarget = -2;
    int8_t pubTiltDirection = -2;
    // What the broker holds for the `flags`-derived topics. int16_t, not uint8_t: the "never
    // published" sentinel (-1) must lie outside 0..255.
    int16_t pubFlags = -1;
    // Time of the last position publish, to throttle during a move.
    uint32_t lastMqttMove = 0;
    uint32_t lastMqttRssi = 0;
    // Slots for which the broker may hold retained topics (bit i = slot i+1), all set at boot: only
    // those are cleared, instead of 4 messages per empty slot on each connect.
    uint16_t pubRemoteSlots = 0xFFFF;
    void publishRemotes();
    void publishRemoteState();
    void publishRemoteDisco(uint8_t slot, bool present);
    static void unpublishRemoteDisco(uint8_t id);
    void commit();
    void commitShadePosition();
    void commitTiltPosition();
    void commitMyPosition();
    void clear();
    int8_t transformPosition(float fpos);
    // Same percentage once displayed. floor() alone differs by one on a flipped position (37.6 shows 62, read back as 38).
    bool sameShown(float a, float b) { return this->transformPosition(a) == this->transformPosition(b); }
    void setGPIOs();
    // Sets up a relay device's output pins; an unusable pin read from a file is discarded (255)
    // instead of crashing the device at boot.
    void applyGpioModes();
    void triggerGPIOs(somfy_frame_t &frame);
    bool usesPin(uint8_t pin);
    // State Setters
    int8_t p_direction(int8_t dir);
    int8_t p_tiltDirection(int8_t dir);
    float p_target(float target);
    float p_tiltTarget(float target);
    float p_myPos(float pos);
    float p_myTiltPos(float pos);
    bool p_flag(somfy_flags_t flag, bool val);
    bool p_sunFlag(bool val);
    bool p_sunny(bool val);
    bool p_windy(bool val);
    float p_currentPos(float pos);
    float p_currentTiltPos(float pos);
    uint16_t p_lastRollingCode(uint16_t code);
    bool publish(const char *topic, const char *val, bool retain = false);
    bool publish(const char *topic, uint8_t val, bool retain = false);
    bool publish(const char *topic, int8_t val, bool retain = false);
    bool publish(const char *topic, uint32_t val, bool retain = false);
    bool publish(const char *topic, uint16_t val, bool retain = false);
    bool publish(const char *topic, bool val, bool retain = false);
    void publishDisco();
    void unpublishDisco();
};
class SomfyGroup : public SomfyRemote {
  protected:
    uint8_t groupId = 255;
  public:
    uint8_t roomId = 0;
    int8_t sortOrder = 0;
    group_types groupType = group_types::channel;
    int8_t direction = 0; // 0 = stopped, 1=down, -1=up.
    char name[21] = "";
    uint8_t linkedShades[SOMFY_MAX_GROUPED_SHADES];
    uint32_t haltAt = 0; // RAM only: last stop sent member by member, 0 once the group sends a frame
    bool isFree() { return this->groupType == group_types::free; }
    // Group sharing the address of a physical remote, RAM only: code of the last frame heard from it,
    // and last code the group took from it.
    uint16_t heardCode = 0;
    uint16_t takenCode = 0;
    bool followRemote(somfy_frame_t &frame);
    void takeKnownCode();
    // Free group being paired: bit (shadeId - 1) = this motor already knows the group address.
    uint32_t pairedShades = 0;
    static uint32_t shadeBit(uint8_t shadeId) { return shadeId > 0 && shadeId <= 32 ? 1UL << (shadeId - 1) : 0; }
    bool isPairedWith(uint8_t shadeId) { return this->hasShadeId(shadeId) && (!this->isFree() || (this->pairedShades & shadeBit(shadeId)) != 0); }
    bool pairShade(uint8_t shadeId);
    void settleType();
    void setGroupId(uint8_t id) { groupId = id; }
    uint8_t getGroupId() { return groupId; }
    bool save();
    void clear();
    // Returns an error code, 0 = accepted.
    int8_t validateJSON(JsonObject &obj);
    int8_t fromJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
    // Same maskable variant as SomfyShade, for the same reason.
    void toJSON(JsonFormatter &json, bool secrets);
    // Scalars only, without `linkedShades`: for bounded-buffer emitters, see WebChunkedJson.h.
    void toJSONHead(JsonFormatter &json, bool secrets);
    void toJSONRef(JsonFormatter &json);
    void toJSONRef(JsonFormatter &json, bool secrets);
    
    bool linkShade(uint8_t shadeId);
    bool unlinkShade(uint8_t shadeId);
    bool hasShadeId(uint8_t shadeId);
    void compressLinkedShadeIds();
    void publish();
    void unpublish();
    static void unpublish(uint8_t id);
    static void unpublish(uint8_t id, const char *topic);
    void publishState();
    void updateFlags();
    void emitState(const char *evt = "groupState");
    void emitState(uint8_t num, const char *evt = "groupState");
    void sendCommand(somfy_commands cmd);
    void sendCommand(somfy_commands cmd, uint8_t repeat, uint8_t stepSize = 0);
    void moveToTarget(float pos, float tilt = -1.0f);
    void moveTiltOnly(float tilt);
    int8_t p_direction(int8_t dir);
    // The STRING overload is required: without it `publish("name", this->name, true)` still
    // compiles, `char*` having one viable conversion to the other overloads, to bool -- the broker
    // would then receive `groups/1/name = true`.
    bool publish(const char *topic, const char *val, bool retain = false);
    bool publish(const char *topic, uint8_t val, bool retain = false);
    bool publish(const char *topic, int8_t val, bool retain = false);
    bool publish(const char *topic, uint32_t val, bool retain = false);
    bool publish(const char *topic, uint16_t val, bool retain = false);
    bool publish(const char *topic, bool val, bool retain = false);
};
struct somfy_remote_name_t {
  uint32_t address = 0;
  char name[21] = "";
};
// Listened remote: paired with no device of this unit, its presses are only relayed to Home
// Assistant as events (automation trigger). Indexed by address, not by id: address 0 = free slot,
// so the real capacity is SOMFY_MAX_LISTENERS (no getNextXId()-style reservation). Fields ordered
// widest to narrowest; lastRssi takes it from 32 to 36 bytes (3 padding bytes at the end). Only
// address and name are persisted; the rest is reception state, RAM only, reset at each reboot.
struct somfy_listener_t {
  uint32_t address = 0;
  uint32_t lastRx = 0;      // millis() of the last accepted press, 0 = none since boot.
  uint16_t lastRcode = 0;   // Rolling code of the last accepted press, used for deduplication.
  somfy_commands lastCmd = somfy_commands::Unknown0;
  char name[21] = "";
  int8_t lastRssi = SomfyLinkedRemote::RSSI_UNKNOWN; // Same meaning as SomfyLinkedRemote::lastRssi.
};
static_assert(sizeof(somfy_listener_t) == 36, "somfy_listener_t: expected 36 bytes, check field order");
class SomfyShadeController {
  protected:
    uint8_t m_shadeIds[SOMFY_MAX_SHADES];
    uint32_t lastCommit = 0;
    TaskHandle_t ownerTask = nullptr;   // loopTask, the only writer of shades.cfg (see commit())
  public:
    bool isDirty = false;
    uint32_t startingAddress = 0;  // actual value set by begin(), see SomfyRegistry.cpp
    uint8_t getNextRoomId();
    uint8_t getNextShadeId();
    uint8_t getNextGroupId();
    // Republish the INDEX topics `shades` and `groups` (array of existing ids); call them whenever a
    // device/group is created or deleted while MQTT is connected. Built only in publish() (called
    // from MQTTClass::connect()), the index would stay stale until the next reconnect.
    void publishShadeIndex();
    void publishGroupIndex();
    // `rooms` index, same as above (see SomfyExpose.cpp for the MQTT publish/cleanup mechanism).
    void publishRoomIndex();
    // Removes the Home Assistant discovery entries of every device. Called by /connectmqtt before
    // applying settings that disable discovery or change its prefix: afterwards nothing could
    // address the entries already published.
    void unpublishDisco();
    int8_t getMaxRoomOrder();
    int8_t getMaxShadeOrder();
    int8_t getMaxGroupOrder();
    uint32_t getNextRemoteAddress(uint8_t shadeId);
    // Own addresses of devices and groups, listened remotes and repeaters (not linkedRemotes).
    // exceptShadeId/exceptGroupId 255 = the caller is not of that type.
    bool isRemoteAddressInUse(uint32_t address, uint8_t exceptShadeId, uint8_t exceptGroupId);
    bool fixRemoteAddresses();
    SomfyShadeController();
    Transceiver transceiver;
    SomfyRoom *addRoom();
    SomfyRoom *addRoom(JsonObject &obj);
    SomfyShade *addShade();
    // `err` = validation code; returns null as soon as it is non-zero, the slot freed by clear().
    SomfyShade *addShade(JsonObject &obj, int8_t &err);
    SomfyGroup *addGroup();
    SomfyGroup *addGroup(JsonObject &obj, int8_t &err);
    bool deleteRoom(uint8_t roomId);
    bool deleteShade(uint8_t shadeId);
    bool deleteGroup(uint8_t groupId);
    bool begin();
    void loop();
    void end();
    // Restore requested by /restore (async_tcp) and run on the next loop() pass: the model is only
    // rewritten on loopTask, and the reboot follows the commit.
    std::atomic<bool> restorePending{false};
    restore_options_t restoreOpts;
    void requestRestore(const restore_options_t &opts);
    // Same mechanism for /updateShadeConfig: loop() reloads /shades.tmp, no reboot.
    std::atomic<bool> loadPending{false};
    void requestLoadShadesFile() { this->loadPending = true; }
    void compressRepeaters();
    uint32_t repeaters[SOMFY_MAX_REPEATERS] = {0};
    // Same index as repeaters[]: compressRepeaters() moves both together.
    char repeaterNames[SOMFY_MAX_REPEATERS][21] = {};
    SomfyRoom rooms[SOMFY_MAX_ROOMS];
    SomfyShade shades[SOMFY_MAX_SHADES];
    SomfyGroup groups[SOMFY_MAX_GROUPS];
    bool linkRepeater(uint32_t address);
    bool unlinkRepeater(uint32_t address);
    bool renameRepeater(uint32_t address, const char *name);
    // Linked remotes' names, by ADDRESS (a remote linked to two devices has one name), not per slot:
    // 32 x 25 bytes instead of 32 x 15 x 21. Written by async_tcp (/renameRemote) without a lock,
    // like repeaterNames.
    somfy_remote_name_t remoteNames[SOMFY_MAX_REMOTE_NAMES];
    const char *remoteName(uint32_t address);
    // False when the table is full even after forgetting the addresses no longer linked.
    bool renameRemote(uint32_t address, const char *name);
    bool isLinkedRemote(uint32_t address);
    somfy_listener_t listeners[SOMFY_MAX_LISTENERS];
    void compressListeners();
    // 0 if added (or already there: its name is then updated), else a refusal code from the UI's
    // shared error table (10-core-utils.js): -15 null address or beyond the 24 RTS bits, -16 list
    // full, -17 address declared as a repeater, -14 own address of a device or group of this unit (it
    // does not hear itself transmit, the entry would be dead) -- same code and meaning as the
    // uniqueness check in SomfyShade::fromJSON.
    int8_t linkListener(uint32_t address, const char *name);
    bool unlinkListener(uint32_t address);
    // False if the address is not listened to.
    bool renameListener(uint32_t address, const char *name);
    somfy_listener_t *findListener(uint32_t address);
    void processListenerFrame(somfy_frame_t &frame);
    void publishListenerEvent(somfy_listener_t *l, int rssi);
    void publishListenerDisco(somfy_listener_t *l);
    void unpublishListenerDisco(uint32_t address);
    void publishListeners();
    void publishHomeDisco();
    uint8_t listenerCount();
    // First device with a linked remote at this address, nullptr otherwise. Used to WARN at scan
    // time (the press would also move that device), never to refuse.
    SomfyShade *findShadeByLinkedRemote(uint32_t address);
    void toJSONShades(JsonFormatter &json);
    void toJSONRooms(JsonFormatter &json);
    void toJSONRepeaters(JsonFormatter &json);
    void toJSONRepeaterNames(JsonFormatter &json);
    void toJSONListener(JsonFormatter &json, somfy_listener_t *l, bool secrets);
    void toJSONListeners(JsonFormatter &json, bool secrets);
    uint8_t repeaterCount();
    uint8_t roomCount();
    uint8_t shadeCount();
    uint8_t groupCount();
    void updateGroupFlags();
    SomfyShade * getShadeById(uint8_t shadeId);
    SomfyRoom * getRoomById(uint8_t roomId);
    SomfyGroup * getGroupById(uint8_t groupId);
    void sendFrame(somfy_frame_t &frame, uint8_t repeats = 0);
    void processFrame(somfy_frame_t &frame, bool internal = false);
    void emitState(uint8_t num = 255);
    void publish();
    void processWaitingFrame();
    void commit();
    // false if the write failed: /backup must then refuse rather than serve a stale file.
    bool writeBackup();
    bool loadShadesFile(const char *filename);
};

// Whether a pin is already taken by the transceiver or a device relay; fills `owner` with a label
// usable in an error message. Lives here, the only place that knows both the radio config and the
// device GPIOs. Called by API validation (WebNetwork.cpp for the LED, WebRadioCommands.cpp for the
// radio) and by StatusLed.cpp's runtime guard.
// `includeRadio` false ignores the six transceiver pins: required to validate a NEW radio
// assignment, which would otherwise find itself as its own occupant.
bool somfyPinInUse(int8_t pin, const char **owner, bool includeRadio = true);

// Emits a light socket event ("radioActivity", empty body) for the web header's activity indicator
// (general.showRadioActivity in the UI): the web counterpart of statusLed.blink(), independent of the
// GPIO LED. Called UNCONDITIONALLY from the RF/movement points (SomfyRadioDriver.cpp,
// SomfyPositioning.cpp): the settings.showRadioActivity guard and the rate limit are internal.
void emitRadioActivity();

#endif
