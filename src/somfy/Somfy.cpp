// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Preferences.h>
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include <SPI.h>
#include <esp_task_wdt.h>
#include "Utils.h"
#include "ConfigSettings.h"
#include "Somfy.h"
#include "Sockets.h"
#include "MQTT.h"
#include "ConfigFile.h"
#include "FwInfo.h"
#include "StatusLed.h"
#include "RadioJobs.h"

extern SomfyShadeController somfy;
extern SocketEmitter sockEmit;
extern ConfigSettings settings;
extern MQTTClass mqtt;


int sort_asc(const void *cmp1, const void *cmp2) {
  int a = *((uint8_t *)cmp1);
  int b = *((uint8_t *)cmp2);
  if(a == b) return 0;
  else if(a < b) return -1;
  return 1;
}

// Default frame length (56/80 bits) used by SomfyRemote::sendCommand() when this->bitLength is 0.
// Not static: transceiver_config_t::apply() (SomfyRadioDriver.cpp) updates it on each protocol change.
uint8_t bit_length = 56;
// Full names first, then prefixes in this order: "mud" before "mu" before "m".
struct cmd_name_t { const char *name; somfy_commands cmd; };
static const cmd_name_t CMD_NAMES[] = {
  {"My", somfy_commands::My}, {"Up", somfy_commands::Up}, {"MyUp", somfy_commands::MyUp}, {"Down", somfy_commands::Down},
  {"MyDown", somfy_commands::MyDown}, {"UpDown", somfy_commands::UpDown}, {"MyUpDown", somfy_commands::MyUpDown},
  {"Prog", somfy_commands::Prog}, {"SunFlag", somfy_commands::SunFlag}, {"StepUp", somfy_commands::StepUp},
  {"StepDown", somfy_commands::StepDown}, {"Flag", somfy_commands::Flag}, {"Sensor", somfy_commands::Sensor},
  {"Toggle", somfy_commands::Toggle}, {"Favorite", somfy_commands::Favorite}, {"Stop", somfy_commands::Stop}};
static const cmd_name_t CMD_PREFIXES[] = {
  {"fav", somfy_commands::Favorite}, {"mud", somfy_commands::MyUpDown}, {"md", somfy_commands::MyDown},
  {"ud", somfy_commands::UpDown}, {"mu", somfy_commands::MyUp}, {"su", somfy_commands::StepUp},
  {"sd", somfy_commands::StepDown}, {"sen", somfy_commands::Sensor}, {"p", somfy_commands::Prog},
  {"u", somfy_commands::Up}, {"d", somfy_commands::Down}, {"m", somfy_commands::My}, {"f", somfy_commands::Flag},
  {"s", somfy_commands::SunFlag}, {"t", somfy_commands::Toggle}};
somfy_commands translateSomfyCommand(const String& string) {
    const char *s = string.c_str();
    for(const cmd_name_t &c : CMD_NAMES) if(strcasecmp(s, c.name) == 0) return c.cmd;
    // A prefix matches all lowercase or all uppercase, not mixed case.
    for(const cmd_name_t &c : CMD_PREFIXES) {
        size_t n = strlen(c.name);
        if(strncmp(s, c.name, n) == 0) return c.cmd;
        bool upper = true;
        for(size_t k = 0; k < n; k++) if(s[k] != toupper((unsigned char)c.name[k])) { upper = false; break; }
        if(upper) return c.cmd;
    }
    if(string.length() == 1) return static_cast<somfy_commands>(strtol(s, nullptr, 16));
    return somfy_commands::My;
}
const char *translateSomfyCommand(const somfy_commands cmd) {
    switch (cmd) {
    case somfy_commands::Up: return "Up";
    case somfy_commands::Down: return "Down";
    case somfy_commands::My: return "My";
    case somfy_commands::MyUp: return "My+Up";
    case somfy_commands::UpDown: return "Up+Down";
    case somfy_commands::MyDown: return "My+Down";
    case somfy_commands::MyUpDown: return "My+Up+Down";
    case somfy_commands::Prog: return "Prog";
    case somfy_commands::SunFlag: return "Sun Flag";
    case somfy_commands::Flag: return "Flag";
    case somfy_commands::StepUp: return "Step Up";
    case somfy_commands::StepDown: return "Step Down";
    case somfy_commands::Sensor: return "Sensor";
    case somfy_commands::Toggle: return "Toggle";
    case somfy_commands::Favorite: return "Favorite";
    case somfy_commands::Stop: return "Stop";
    default: return "Unknown";   // literals only: called from both loopTask and async_tcp
    }
}
void SomfyShadeController::end() { this->transceiver.disableReceive(); }
void SomfyShade::clear() {
  // The whole slot goes back to defaults: otherwise room, flags, pins, pulse mode and MQTT caches
  // would carry over to the next device created in it.
  *this = SomfyShade();
  this->bitLength = somfy.transceiver.config.type;
  this->proto = somfy.transceiver.config.proto;
  this->gpioUp = this->gpioDown = this->gpioMy = 255;
  this->sortOrder = 255;
}
void SomfyShade::setFavorites(uint8_t *dst, JsonArray arr) {
  uint8_t n = 0;
  memset(dst, 255, SOMFY_MAX_FAVS);
  for(JsonVariant v : arr) {
    if(n >= SOMFY_MAX_FAVS) break;
    if(!v.is<int>()) continue;
    int p = v.as<int>();
    if(p < 0 || p > 100) continue;
    bool dup = false;
    for(uint8_t i = 0; i < n; i++) if(dst[i] == p) dup = true;
    if(!dup) dst[n++] = static_cast<uint8_t>(p);
  }
}
void SomfyShade::applyGpioModes() {
  if(this->proto != radio_proto::GP_Relay && this->proto != radio_proto::GP_Remote) return;
  uint8_t *pins[3] = { &this->gpioUp, &this->gpioDown, &this->gpioMy };
  for(uint8_t i = 0; i < 3; i++) {
    if(*pins[i] == 255) continue;
    if(i == 2 && this->proto != radio_proto::GP_Remote) continue;
    if(!isUsableOutputPin(*pins[i])) {
      Serial.printf("[CFG] device %u: pin %u unusable, discarded\n", this->getShadeId(), *pins[i]);
      *pins[i] = 255;
      continue;
    }
    pinMode(*pins[i], OUTPUT);
  }
}
void SomfyRoom::clear() {
  this->roomId = 0;
  strcpy(this->name, "");
}
void SomfyGroup::clear() {
  // Same full reset as SomfyShade::clear().
  *this = SomfyGroup();
  this->bitLength = somfy.transceiver.config.type;
  this->proto = somfy.transceiver.config.proto;
}
// Id [a-z0-9-], 32 chars max, empty accepted. Anything else is refused without change: the value
// goes as-is into shades.cfg and the JSON.
bool SomfyRemote::setRemoteModel(const char *id) {
  if(!id) return false;
  size_t n = strlen(id);
  if(n >= sizeof(this->remoteModel)) return false;
  for(size_t i = 0; i < n; i++) {
    char c = id[i];
    if(!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-')) return false;
  }
  memcpy(this->remoteModel, id, n + 1);
  return true;
}
int8_t SomfyShade::linkRemote(uint32_t address, uint16_t rollingCode) {
  // Check to see if the remote is already linked. If it is
  // just return true after setting the rolling code
  for(uint8_t i = 0; i < SOMFY_MAX_LINKED_REMOTES; i++) {
    if(this->linkedRemotes[i].getRemoteAddress() == address) {
      this->linkedRemotes[i].setRollingCode(rollingCode);
      return 0;
    }
  }
  for(uint8_t i = 0; i < SOMFY_MAX_LINKED_REMOTES; i++) {
    if(this->linkedRemotes[i].getRemoteAddress() == 0) {
      this->linkedRemotes[i].setRemoteAddress(address);
      this->linkedRemotes[i].setRollingCode(rollingCode);
      // The motor obeys this remote, and so the group sharing its address: it is one of its members.
      for(uint8_t g = 0; g < SOMFY_MAX_GROUPS; g++) {
        SomfyGroup &group = somfy.groups[g];
        if(group.getGroupId() != 255 && !group.isFree() && group.getRemoteAddress() == address) group.linkShade(this->shadeId);
      }
      this->commit();
      this->publishRemotes();
      return 0;
    }
  }
  return -19;
}
// A free group becomes a paired one when its last motor has learnt the group address, never before:
// a single frame would leave the others behind.
void SomfyGroup::settleType() {
  uint32_t members = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) members |= shadeBit(this->linkedShades[i]);
  this->pairedShades &= members;
  if(!this->isFree() || members == 0 || this->pairedShades != members) return;
  this->groupType = group_types::channel;
  this->pairedShades = 0;
}
bool SomfyGroup::pairShade(uint8_t shadeId) {
  if(!this->linkShade(shadeId)) return false;
  if(!this->isFree()) return true;
  this->pairedShades |= shadeBit(shadeId);
  this->settleType();
  somfy.commit();
  this->emitState();
  return true;
}
bool SomfyGroup::linkShade(uint8_t shadeId) {
  // Check to see if the shade is already linked. If it is just return true
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    if(this->linkedShades[i] == shadeId) {
      return true;
    }
  }
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    if(this->linkedShades[i] == 0) {
      this->linkedShades[i] = shadeId;
      somfy.commit();
      this->emitState();
      return true;
    }
  }
  return false;
}
void SomfyShade::commit() { somfy.commit(); }
void SomfyShade::commitShadePosition() {
  somfy.isDirty = true;
}
void SomfyShade::commitMyPosition() {
  somfy.isDirty = true;
}
void SomfyShade::commitTiltPosition() {
  somfy.isDirty = true;
}
bool SomfyShade::unlinkRemote(uint32_t address) {
  for(uint8_t i = 0; i < SOMFY_MAX_LINKED_REMOTES; i++) {
    if(this->linkedRemotes[i].getRemoteAddress() == address) {
      // Fresh slot: the next remote linked here inherits neither the RSSI nor the rolling code.
      this->linkedRemotes[i] = SomfyLinkedRemote();
      // A group sharing the address of this remote controls the devices of the remote, no other.
      for(uint8_t g = 0; g < SOMFY_MAX_GROUPS; g++) {
        SomfyGroup &group = somfy.groups[g];
        if(group.getGroupId() != 255 && !group.isFree() && group.getRemoteAddress() == address) group.unlinkShade(this->shadeId);
      }
      this->commit();
      this->publishRemotes();
      return true;
    }
  }
  return false;
}
bool SomfyGroup::unlinkShade(uint8_t shadeId) {
  bool removed = false;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    if(this->linkedShades[i] == shadeId) {
      this->linkedShades[i] = 0;
      removed = true;
    }
  }
  // Compress the linked shade ids so we can stop looking on the first 0
  if(removed) {
    this->compressLinkedShadeIds();
    this->settleType();
    somfy.commit();
    this->emitState();
  }
  return removed;
}
void SomfyGroup::compressLinkedShadeIds() {
  // [1,0,4,3,0,0,0] i:0,j:0
  // [1,0,4,3,0,0,0] i:1,j:1
  // [1,4,0,3,0,0,0] i:2,j:1
  // [1,4,3,0,0,0,0] i:3,j:2
  // [1,4,3,0,0,0,0] i:4,j:2

  // [1,2,0,0,3,0,0] i:0,j:0
  // [1,2,0,0,3,0,0] i:1,j:1
  // [1,2,0,0,3,0,0] i:2,j:2
  // [1,2,0,0,3,0,0] i:3,j:2
  // [1,2,3,0,0,0,0] i:4,j:2
  // [1,2,3,0,0,0,0] i:5,j:3
  for(uint8_t i = 0, j = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    if(this->linkedShades[i] != 0) {
      if(i != j) {
        this->linkedShades[j] = this->linkedShades[i];
        this->linkedShades[i] = 0;
      }
      j++;
    }
  }
}
bool SomfyGroup::hasShadeId(uint8_t shadeId) {
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    if(this->linkedShades[i] == 0) break;
    if(this->linkedShades[i] == shadeId) return true;
  }
  return false;
}
bool SomfyShade::isAtTarget() { 
  float epsilon = .00001;
  if(this->tiltType == tilt_types::tiltonly) return fabs(this->currentTiltPos - this->tiltTarget) < epsilon;
  else if(this->tiltType == tilt_types::none) return fabs(this->currentPos - this->target) < epsilon;
  return fabs(this->currentPos - this->target) < epsilon && fabs(this->currentTiltPos - this->tiltTarget) < epsilon; 
}
bool SomfyRemote::simMy() { return (this->flags & static_cast<uint8_t>(somfy_flags_t::SimMy)) > 0; }
void SomfyRemote::setSimMy(bool bSimMy) { bSimMy ? this->flags |= static_cast<uint8_t>(somfy_flags_t::SimMy) : this->flags &= ~(static_cast<uint8_t>(somfy_flags_t::SimMy)); }
bool SomfyRemote::hasSunSensor() { return (this->flags & static_cast<uint8_t>(somfy_flags_t::SunSensor)) > 0;}
void SomfyRemote::setSunSensor(bool bHasSensor ) { bHasSensor ? this->flags |= static_cast<uint8_t>(somfy_flags_t::SunSensor) : this->flags &= ~(static_cast<uint8_t>(somfy_flags_t::SunSensor)); }

void SomfyGroup::updateFlags() { 
  uint8_t oldFlags = this->flags;
  this->flags = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    if(this->linkedShades[i] != 0) {
      SomfyShade *shade = somfy.getShadeById(this->linkedShades[i]);
      if(shade) this->flags |= shade->flags;
    }
    else break;
  }
  if(oldFlags != this->flags) this->emitState();
}
bool SomfyShade::isInGroup() {
  if(this->getShadeId() == 255) return false;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    if(somfy.groups[i].getGroupId() != 255 && somfy.groups[i].isPairedWith(this->getShadeId())) return true;
  }
  return false;
}
// State Setters
float SomfyShade::p_currentPos(float pos) {
  float old = this->currentPos;
  this->currentPos = pos;
  if(floor(old) != floor(pos)) this->publish("position", this->transformPosition(static_cast<uint8_t>(floor(this->currentPos))));
  return old;
}
float SomfyShade::p_currentTiltPos(float pos) {
  float old = this->currentTiltPos;
  this->currentTiltPos = pos;
  if(floor(old) != floor(pos)) this->publish("tiltPosition", this->transformPosition(static_cast<uint8_t>(floor(this->currentTiltPos))));
  return old;
}
uint16_t SomfyShade::p_lastRollingCode(uint16_t code) {
  uint16_t old = SomfyRemote::p_lastRollingCode(code);
  if(old != code) this->publish("lastRollingCode", code);
  return old;
}
bool SomfyShade::p_flag(somfy_flags_t flag, bool val) {
  bool old = !!(this->flags & static_cast<uint8_t>(flag));
  if(val) 
      this->flags |= static_cast<uint8_t>(flag);
  else
      this->flags &= ~(static_cast<uint8_t>(flag));
  return old;
}
bool SomfyShade::p_sunFlag(bool val) {
  bool old = this->p_flag(somfy_flags_t::SunFlag, val);
  if(old != val) this->publish("sunFlag", static_cast<uint8_t>(val));
  return old;
}
bool SomfyShade::p_windy(bool val) {
  bool old = this->p_flag(somfy_flags_t::Windy, val);
  if(old != val) this->publish("windy", static_cast<uint8_t>(val));
  return old;
}
bool SomfyShade::p_sunny(bool val) {
  bool old = this->p_flag(somfy_flags_t::Sunny, val);
  if(old != val) this->publish("sunny", static_cast<uint8_t>(val));
  return old;
}
int8_t SomfyShade::p_direction(int8_t dir) {
  int8_t old = this->direction;
  // After a lift move down, the first tiltExtraSteps steps up don't turn the slats yet. After a
  // lift move up there are none. The steps up use them up in stepTargets(). Not reset by
  // p_tiltDirection(): checkMovement() passes it the tilt target's direction on every tick of a lift
  // move before it sets it to 0, so a move down with a tilt target would lose them.
  if(dir > 0) this->tiltExtraLeft = this->hasTiltSteps() ? this->tiltExtraSteps : 0;
  else if(dir < 0) this->tiltExtraLeft = 0;
  if(old != dir) {
    this->direction = dir;
    this->publish("direction", this->direction, true);
  }
  return old;
}
int8_t SomfyGroup::p_direction(int8_t dir) {
  int8_t old = this->direction;
  if(old != dir) {
    this->direction = dir;
    this->publish("direction", this->direction, true);
  }
  return old;
}
int8_t SomfyShade::p_tiltDirection(int8_t dir) {
  int8_t old = this->tiltDirection;
  if(old != dir) {
    this->tiltDirection = dir;
    this->publish("tiltDirection", this->tiltDirection, true);
  }
  return old;
}
float SomfyShade::p_target(float target) {
  float old = this->target;
  if(old != target) {
    this->target = target;
    if(this->transformPosition(old) != this->transformPosition(target))
      this->publish("target", this->transformPosition(this->target), true);
  }
  return old;
}
float SomfyShade::p_tiltTarget(float target) {
  float old = this->tiltTarget;
  if(old != target) {
    this->tiltTarget = target;
    if(this->transformPosition(old) != this->transformPosition(target))
      this->publish("tiltTarget", this->transformPosition(this->tiltTarget), true);
  }
  return old;
}
float SomfyShade::p_myPos(float pos) {
  float old = this->myPos;
  if(old != pos) {
    this->myPos = pos;
    if(this->transformPosition(old) != this->transformPosition(pos))
      this->publish("mypos", this->transformPosition(this->myPos), true);
  }
  return old;
}
float SomfyShade::p_myTiltPos(float pos) {
  float old = this->myTiltPos;
  if(old != pos) {
    this->myTiltPos = pos;
    if(this->transformPosition(old) != this->transformPosition(pos))
      this->publish("myTiltPos", this->transformPosition(this->myTiltPos), true);
  }
  return old;
}

// Rate limit: a burst of RF repeats or grouped commands must not flood the socket with one event per
// frame, the header indicator only needs a sign of life. STRICT floor, unlike StatusLed::blink()
// whose guard drops as soon as the LED is off.
#define RADIO_ACTIVITY_MIN_INTERVAL 150
void emitRadioActivity() {
  if(!settings.showRadioActivity) return;
  static uint32_t lastEmit = 0;
  uint32_t now = millis();
  if(lastEmit != 0 && (uint32_t)(now - lastEmit) < RADIO_ACTIVITY_MIN_INTERVAL) return;
  lastEmit = now;
  JsonSockEvent *json = sockEmit.beginEmit("radioActivity");
  json->beginObject();
  json->endObject();
  sockEmit.endEmit();
}
void SomfyShade::emitState(const char *evt) {
  // Plain updates are merged per client (see SocketEmitter::queueShadeState). An added or removed
  // device is its own event and goes out at once.
  if(strcmp(evt, "shadeState") == 0 && this >= somfy.shades && this < somfy.shades + SOMFY_MAX_SHADES)
    sockEmit.queueShadeState(this - somfy.shades);
  else this->emitState(255, evt);
}
void SomfyShade::emitState(uint8_t num, const char *evt) {
  JsonSockEvent *json = sockEmit.beginEmit(evt);
  json->beginObject();
  json->addElem("shadeId", this->shadeId);
  json->addElem("type", static_cast<uint8_t>(this->shadeType));
  json->addElem("remoteAddress", (uint32_t)this->getRemoteAddress());
  json->addElem("name", this->name);
  json->addElem("direction", this->direction);
  json->addElem("position", this->transformPosition(this->currentPos));
  json->addElem("target", this->transformPosition(this->target));
  json->addElem("myPos", this->transformPosition(this->myPos));
  json->addElem("tiltType", static_cast<uint8_t>(this->tiltType));
  json->addElem("flipCommands", this->flipCommands);
  json->addElem("flipPosition", this->flipPosition);
  json->addElem("flags", this->flags);
  json->addElem("sunSensor", this->hasSunSensor());
  json->addElem("sortOrder", this->sortOrder);
  if(this->tiltType != tilt_types::none) {
    json->addElem("tiltDirection", this->tiltDirection);
    json->addElem("tiltTarget", this->transformPosition(this->tiltTarget));
    json->addElem("tiltPosition", this->transformPosition(this->currentTiltPos));
    json->addElem("myTiltPos", this->transformPosition(this->myTiltPos));
  }
  // Direct path only: 15 slots do not fit in a deferred slot. When the key is absent, the UI and HA
  // keep their cached list; received frames go through the direct path.
  if(sockEmit.isDirectEmit()) {
    json->beginArray("linkedRemotes");
    for(uint8_t i = 0; i < SOMFY_MAX_LINKED_REMOTES; i++) {
      SomfyLinkedRemote &lremote = this->linkedRemotes[i];
      if(lremote.getRemoteAddress() != 0) {
        json->beginObject();
        json->addElem("remoteAddress", (uint32_t)lremote.getRemoteAddress());
        json->addElem("lastRssi", lremote.lastRssi);
        json->addElem("lastRxAgo", lremote.lastRxAgo());
        json->endObject();
      }
    }
    json->endArray();
  }
  json->endObject();
  sockEmit.endEmit(num);
}
void SomfyShade::emitCommand(somfy_commands cmd, const char *source, uint32_t sourceAddress, const char *evt) { this->emitCommand(255, cmd, source, sourceAddress, evt); }
void SomfyShade::emitCommand(uint8_t num, somfy_commands cmd, const char *source, uint32_t sourceAddress, const char *evt) {
  JsonSockEvent *json = sockEmit.beginEmit(evt);
  json->beginObject();
  json->addElem("shadeId", this->shadeId);
  json->addElem("remoteAddress", (uint32_t)this->getRemoteAddress());
  json->addElem("cmd", translateSomfyCommand(cmd));
  json->addElem("source", source);
  json->addElem("rcode", (uint32_t)this->lastRollingCode);
  json->addElem("sourceAddress", (uint32_t)sourceAddress);
  // processFrame updates this->lastFrame before any emitCommand() for the same frame, so its rssi is
  // that of THE frame behind this event, "remote" or "internal" (for internal, the last real frame
  // received; RSSI_UNKNOWN until one is). Many command branches NEVER emit shadeState: without this
  // field a linked remote's RSSI would only refresh by chance.
  json->addElem("lastRssi", (int32_t)this->lastFrame.rssi);
  json->endObject();
  sockEmit.endEmit(num);
  if(mqtt.connected()) {
    this->publish("cmdSource", source);
    this->publish("cmdAddress", sourceAddress);
    this->publish("cmd", translateSomfyCommand(cmd));
  }
}
void SomfyRoom::emitState(const char *evt) { this->emitState(255, evt); }
void SomfyRoom::emitState(uint8_t num, const char *evt) {
  JsonSockEvent *json = sockEmit.beginEmit(evt);
  json->beginObject();
  json->addElem("roomId", this->roomId);
  json->addElem("name", this->name);
  json->addElem("sortOrder", this->sortOrder);
  json->endObject();
  sockEmit.endEmit(num);
  this->publish();
}
void SomfyGroup::emitState(const char *evt) { this->emitState(255, evt); }
void SomfyGroup::emitState(uint8_t num, const char *evt) {
  uint8_t flags = 0;
  JsonSockEvent *json = sockEmit.beginEmit(evt);
  json->beginObject();
  json->addElem("groupId", this->groupId);
  json->addElem("groupType", static_cast<uint8_t>(this->groupType));
  json->addElem("remoteAddress", (uint32_t)this->getRemoteAddress());
  json->addElem("name", this->name);
  json->addElem("sunSensor", this->hasSunSensor());
  json->beginArray("shades");
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    // Stop at the first free slot: the array is COMPACT by construction (clear() zeroes it,
    // linkShade() fills the first zero, unlinkShade() and file loading call
    // compressLinkedShadeIds(), fromJSON() copies a zeroed local array). hasShadeId() relies on it too.
    if(this->linkedShades[i] == 0) break;
    if(this->linkedShades[i] != 255) {
      SomfyShade *shade = somfy.getShadeById(this->linkedShades[i]);
      if(shade) {
        json->addElem(this->linkedShades[i]);
        flags |= shade->flags;
      }
    }
  }
  json->endArray();
  json->addElem("flags", flags);
  json->endObject();
  sockEmit.endEmit(num);
  this->publish();
}
int8_t SomfyShade::transformPosition(float fpos) { 
  if(fpos < 0) return -1;
  return static_cast<int8_t>(this->flipPosition && fpos >= 0.00f ? floor(100.0f - fpos) : floor(fpos)); 
}
// Tilt by motor steps: needs a step count in the frame (80 bits), the RTS radio and slats driven by
// the lift motor. Any other device tilts by time, as before.
bool SomfyShade::hasTiltSteps() const {
  const uint8_t bl = this->bitLength != 0 ? this->bitLength : somfy.transceiver.config.type;
  return this->tiltSteps > 0 && this->tiltType == tilt_types::integrated && bl == 80 && this->proto == radio_proto::RTS;
}
bool SomfyShade::isIdle() { 
  return this->isAtTarget() && this->direction == 0 && this->tiltDirection == 0; 
}
bool SomfyShade::save() {
  this->commit();
  this->publish();
  // The config routes (/saveShade, /shade, /setPaired, /unpairShade) answer only the caller: this
  // tells the OTHER clients (second tab, phone, integration). Sent BEFORE the group recompute so the
  // frame order follows causality. Harmless during a move: the movement loop sends this same frame.
  // On addShade() it precedes "shadeAdded": two distinct events, not a duplicate.
  this->emitState();
  // A GROUP's flags are the OR of its devices' (SomfyGroup::updateFlags): changing `sunSensor` on a
  // device changes hasSunSensor() of its groups, hence their sun button. Here rather than in
  // handleSaveShade because every save() caller is a config change. updateFlags() only emits on change.
  somfy.updateGroupFlags();
  return true;
}
bool SomfyRoom::save() { somfy.commit(); return true; }
bool SomfyGroup::save() { somfy.commit(); return true; }
bool SomfyShade::isToggle() {
  switch(this->shadeType) {
    case shade_types::garage1:
    case shade_types::lgate1:
    case shade_types::cgate1:
    case shade_types::rgate1:
      return true;
    default:
      break;
  }
  return false;
}
bool SomfyShade::isDryContact() { return this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2; }
bool SomfyShade::supportsMyPosition() {
  return !this->isToggle() &&
    this->shadeType != shade_types::drycontact &&
    this->shadeType != shade_types::drycontact2;
}
bool SomfyShade::usesPin(uint8_t pin) {
  if(this->proto != radio_proto::GP_Remote && this->proto != radio_proto::GP_Relay) return false;
  if(this->gpioDown == pin) return true;
  else if(this->shadeType == shade_types::drycontact)
    return this->gpioDown == pin;
  else if(this->isToggle()) {
    if(this->proto == radio_proto::GP_Relay && this->gpioUp == pin) return true;    
  }
  else if(this->shadeType == shade_types::drycontact2) {
    if(this->proto == radio_proto::GP_Relay && (this->gpioUp == pin || this->gpioDown == pin)) return true;
  }
  else {
    if(this->gpioUp == pin) return true;
    else if(this->proto == radio_proto::GP_Remote && this->gpioMy == pin) return true;    
  }
  return false;
}
void SomfyRemote::setRemoteAddress(uint32_t address) { this->m_remoteAddress = address; snprintf(this->m_remotePrefId, sizeof(this->m_remotePrefId), "_%lu", (unsigned long)this->m_remoteAddress); }
uint32_t SomfyRemote::getRemoteAddress() { return this->m_remoteAddress; }
somfy_commands SomfyRemote::transformCommand(somfy_commands cmd) {
  if(this->flipCommands) {
    switch(cmd) {
      case somfy_commands::Up:
        return somfy_commands::Down;
      case somfy_commands::MyUp:
        return somfy_commands::MyDown;
      case somfy_commands::Down:
        return somfy_commands::Up;
      case somfy_commands::MyDown:
        return somfy_commands::MyUp;
      case somfy_commands::StepUp:
        return somfy_commands::StepDown;
      case somfy_commands::StepDown:
        return somfy_commands::StepUp;
      default:
        break;
    }
  }
  return cmd;
}
void SomfyRemote::sendSensorCommand(int8_t isWindy, int8_t isSunny, uint8_t repeat) {
  uint8_t flags = (this->flags >> 4) & 0x0F;
  if(isWindy > 0) flags |= 0x01;
  if(isSunny > 0) flags |= 0x02;
  if(isWindy == 0) flags &= ~0x01;
  if(isSunny == 0) flags &= ~0x02;

  // Now ship this off as an 80 bit command.
  this->lastFrame.remoteAddress = this->getRemoteAddress();
  this->lastFrame.repeats = repeat;
  this->lastFrame.bitLength = this->bitLength;
  this->lastFrame.rollingCode = (uint16_t)flags;
  this->lastFrame.encKey = 160; // Sensor commands are always encryption code 160.
  this->lastFrame.cmd = somfy_commands::Sensor;
  this->lastFrame.processed = false;
  DBG_PRINT("CMD:");
  DBG_PRINT(translateSomfyCommand(this->lastFrame.cmd));
  DBG_PRINT(" ADDR:");
  DBG_PRINT(this->lastFrame.remoteAddress);
  DBG_PRINT(" RCODE:");
  DBG_PRINT(this->lastFrame.rollingCode);
  DBG_PRINT(" REPEAT:");
  DBG_PRINTLN(repeat);
  somfy.sendFrame(this->lastFrame, repeat);
  somfy.processFrame(this->lastFrame, true);
}
void SomfyRemote::sendCommand(somfy_commands cmd) { this->sendCommand(cmd, this->repeats); }
int32_t SomfyLinkedRemote::lastRxAgo() { return this->lastRxMs ? (int32_t)((millis() - this->lastRxMs) / 1000) : -1; }
void SomfyRemote::sendCommand(somfy_commands cmd, uint8_t repeat, uint8_t stepSize) {
  this->markSent(cmd);
  this->lastFrame.rollingCode = this->getNextRollingCode();
  this->lastFrame.remoteAddress = this->getRemoteAddress();
  this->lastFrame.cmd = this->transformCommand(cmd);
  this->lastFrame.repeats = repeat;
  this->lastFrame.bitLength = this->bitLength;
  this->lastFrame.stepSize = stepSize;
  this->lastFrame.await = 0;
  this->lastFrame.valid = true;
  // Match the encKey to the rolling code.  These keys range from 160 to 175.
  this->lastFrame.encKey = 0xA0 | static_cast<uint8_t>(this->lastFrame.rollingCode & 0x000F);
  this->lastFrame.proto = this->proto;
  if(this->lastFrame.bitLength == 0) this->lastFrame.bitLength = bit_length;
  if(this->lastFrame.rollingCode == 0) DBG_PRINTLN("ERROR: Setting rcode to 0");
  this->p_lastRollingCode(this->lastFrame.rollingCode);
  // We have to set the processed to clear this if we are sending
  // another command.
  this->lastFrame.processed = false;
  if(this->proto == radio_proto::GP_Relay) {
    DBG_PRINT("CMD:");
    DBG_PRINT(translateSomfyCommand(this->lastFrame.cmd));
    DBG_PRINT(" ADDR:");
    DBG_PRINT(this->lastFrame.remoteAddress);
    DBG_PRINT(" RCODE:");
    DBG_PRINT(this->lastFrame.rollingCode);
    DBG_PRINTLN(" SETTING GPIO");
  }
  else if(this->proto == radio_proto::GP_Remote) {
    DBG_PRINT("CMD:");
    DBG_PRINT(translateSomfyCommand(this->lastFrame.cmd));
    DBG_PRINT(" ADDR:");
    DBG_PRINT(this->lastFrame.remoteAddress);
    DBG_PRINT(" RCODE:");
    DBG_PRINT(this->lastFrame.rollingCode);
    DBG_PRINTLN(" TRIGGER GPIO");
    this->triggerGPIOs(this->lastFrame);
  }
  else {
    DBG_PRINT("CMD:");
    DBG_PRINT(translateSomfyCommand(this->lastFrame.cmd));
    DBG_PRINT(" ADDR:");
    DBG_PRINT(this->lastFrame.remoteAddress);
    DBG_PRINT(" RCODE:");
    DBG_PRINT(this->lastFrame.rollingCode);
    DBG_PRINT(" REPEAT:");
    DBG_PRINTLN(repeat);
    somfy.sendFrame(this->lastFrame, repeat);
    // Frames sent outside the radio queue (the My that ends a timed move, sent by checkMovement())
    // still count for its gap: the next job for another device waits after them.
    radioJobs.frameSent(this->lastFrame.remoteAddress);
  }
  somfy.processFrame(this->lastFrame, true);
}
// Arbiter of /repeatCommand: true -> repeatFrame() replays the SAME frame (no processFrame, so no
// state effect); false -> sendCommand() sends a NEW one, with a new rolling code and processFrame.
// lastFrame.cmd holds the TRANSFORMED command (transformCommand swaps Up and Down when flipCommands
// is set): comparing the raw command would fail on every repeat tick of a flipped device, sending a
// new command and burning a rolling code each time.
bool SomfyRemote::isLastCommand(somfy_commands cmd) {
  somfy_commands sent = this->transformCommand(cmd);
  if(this->lastFrame.cmd != sent || this->lastFrame.rollingCode != this->lastRollingCode) {
    DBG_PRINTF("Not the last command %d: %d - %d\n", static_cast<uint8_t>(this->lastFrame.cmd), this->lastFrame.rollingCode, this->lastRollingCode);
    return false;
  }
  return true;
}
// Second substitution, SomfyShade only: Toggle exists only in 80 bits and sendCommand sends My
// instead in 56, so My is what lands in lastFrame. Without this, HOLDING the wheel center on a pulse
// device (1-button garage/gate, 1-button dry contact) would send a new command, so a toggle, per tick.
bool SomfyShade::isLastCommand(somfy_commands cmd) {
  if(cmd == somfy_commands::Toggle && this->bitLength != 80) cmd = somfy_commands::My;
  return SomfyRemote::isLastCommand(cmd);
}
void SomfyRemote::repeatFrame(uint8_t repeat) {
  this->touchSent();
  if(this->proto == radio_proto::GP_Relay)
    return;
  else if(this->proto == radio_proto::GP_Remote) {
    this->triggerGPIOs(this->lastFrame);
    return;
  }
  repeat = constrain(repeat, 1, MAX_TX_REPEATS);
  somfy.transceiver.beginTransmit();
  // One length source, resolved here with the same fallback as sendCommand(): it picks the encoding
  // (encode80BitFrame below) AND the sendFrame() argument, never `this->bitLength` alone, which
  // defaults to 0 while sendCommand() only fixes `lastFrame.bitLength`. Mixing both would, with
  // bitLength = 0, pick the 80-bit profile (12 then 6 pulses) and pass 0 to sendFrame(), whose bit
  // loop would send NO payload bit: only the preamble, a silent repeat on air.
  uint8_t bl = this->lastFrame.bitLength;
  if(bl == 0) bl = bit_length;
  byte frm[10];
  this->lastFrame.encodeFrame(frm);
  this->lastFrame.repeats++;
  somfy.transceiver.sendFrame(frm, bl == 56 ? 2 : 12, bl);
  for(uint8_t i = 0; i < repeat; i++) {
    this->lastFrame.repeats++;
    if(bl == 80) this->lastFrame.encode80BitFrame(&frm[0], this->lastFrame.repeats);
    somfy.transceiver.sendFrame(frm, bl == 56 ? 7 : 6, bl);
    wdtReset();
  }
  somfy.transceiver.endTransmit();
}
uint16_t SomfyRemote::getNextRollingCode() {
  Preferences pref;  // LOCAL instance, see the invariant at the top of ConfigSettings.h
  pref.begin("ShadeCodes");
  uint16_t code = pref.getUShort(this->m_remotePrefId, 0);
  code++;
  pref.putUShort(this->m_remotePrefId, code);
  pref.end();
  this->p_lastRollingCode(code);
  return code;
}
uint16_t SomfyRemote::p_lastRollingCode(uint16_t code) { 
  uint16_t old = this->lastRollingCode;
  this->lastRollingCode = code; 
  return old;
}
uint16_t SomfyRemote::setRollingCode(uint16_t code) {
  Preferences pref;  // LOCAL instance, see the invariant at the top of ConfigSettings.h
  if(this->lastRollingCode != code) {
    pref.begin("ShadeCodes");
    pref.putUShort(this->m_remotePrefId, code);
    pref.end();  
    this->lastRollingCode = code;
    DBG_PRINTF("Setting Last Rolling code %d\n", this->lastRollingCode);
  }
  return code;
}


