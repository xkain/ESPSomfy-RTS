// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <Preferences.h>
#include <esp_task_wdt.h>
#include "Utils.h"
#include "ConfigSettings.h"
#include "Somfy.h"
#include "ConfigFile.h"
#include "FwInfo.h"
#include "Schedule.h"
#include "Scene.h"
#include "RadioJobs.h"

// Controller lifecycle and CRUD: config file load/save (begin/commit/writeBackup), creation and
// deletion of devices/groups/rooms/repeaters, id and radio address allocation, and the main loop()
// driving the transceiver and each device's checkMovement()/setGPIOs(). Movement lives in
// SomfyPositioning.cpp, serialization in SomfySerialize.cpp.

extern SomfyShadeController somfy;
extern ConfigSettings settings;
extern ScheduleController schedule;
extern SceneController scenes;
extern rebootDelay_t rebootDelay;

SomfyShadeController::SomfyShadeController() {
  memset(this->m_shadeIds, 255, sizeof(this->m_shadeIds));
}
void SomfyShadeController::updateGroupFlags() {
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    SomfyGroup *group = &this->groups[i];
    // No before/after comparison here: updateFlags() already emits when the result changes.
    if(group && group->getGroupId() != 255) group->updateFlags();
  }
}
bool SomfyShadeController::begin() {
  // Read here, not in the constructor: `somfy` is a global built before setup(), and calling `ESP`
  // (a global of another translation unit) from there is the static initialization order fiasco.
  this->startingAddress = (ESP.getEfuseMac() >> 24) & 0x0FFFFF;
  this->ownerTask = xTaskGetCurrentTaskHandle();
  // Load up all the configuration data.
  Serial.printf("App Version:%u.%u.%u\n", settings.appVersion.major, settings.appVersion.minor, settings.appVersion.build);
  if(ShadeConfigFile::exists()) {
    Serial.println("shades.cfg exists so we are using that");
    ShadeConfigFile::load(this);
  }
  else {
    Serial.println("Starting clean");
  }
  this->transceiver.begin();

  // Set the radio type for shades that have yet to be specified.
  bool saveFlag = false;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade *shade = &this->shades[i];
    if(shade->getShadeId() != 255 && shade->bitLength == 0) {
      shade->bitLength = this->transceiver.config.type;
      saveFlag = true;
    }
  }
  if(saveFlag) somfy.commit();
  return true;
}
void SomfyShadeController::commit() {
  // loopTask is the only writer of shades.cfg. From any other task (HTTP routes on async_tcp) only
  // the flag is set; loop() writes on its next pass and the reboot waits for that flush (main.cpp).
  // Same when an upload holds the filesystem.
  if(xTaskGetCurrentTaskHandle() != this->ownerTask || fsLocked) { this->isDirty = true; return; }
  wdtReset(); // Make sure we don't reset inadvertently.
  // Cleared BEFORE writing: an HTTP route that changes the model during the write sets it again,
  // and the next pass writes that change instead of losing it.
  this->isDirty = false;
  ShadeConfigFile file;
  bool ok = file.begin() && file.save(this);
  ok = file.end() && ok;
  // On failure the flag is set again: retry on the next pass rather than a silent loss.
  if(!ok) this->isDirty = true;
  this->lastCommit = millis();
  if(!ok) Serial.println("[CFG] shades.cfg not written, retrying next loop");
}
bool SomfyShadeController::writeBackup() {
  // The filesystem lock is held by the caller (handleBackup), the async writer.
  wdtReset(); // Make sure we don't reset inadvertently.
  ShadeConfigFile file;
  bool ok = file.begin("/controller.backup", false) && file.backup(this);
  return file.end() && ok;
}
void SomfyShadeController::requestRestore(const restore_options_t &opts) {
  this->restoreOpts = opts;
  this->restorePending = true;
}
// These lookups must reject the "free slot" id (255 for a device or group, 0 for a room): a free
// slot carries exactly that id, so asking for it would return a NON-NULL pointer to an unallocated
// slot instead of nullptr, and the caller could write into it (e.g. `/shade?shadeId=255`).
SomfyRoom * SomfyShadeController::getRoomById(uint8_t roomId) {
  if(roomId == 0) return nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    if(this->rooms[i].roomId == roomId) return &this->rooms[i];
  }
  return nullptr;
}
SomfyShade * SomfyShadeController::getShadeById(uint8_t shadeId) {
  if(shadeId == 255) return nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() == shadeId) return &this->shades[i];
  }
  return nullptr;
}
SomfyGroup * SomfyShadeController::getGroupById(uint8_t groupId) {
  if(groupId == 255) return nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    if(this->groups[i].getGroupId() == groupId) return &this->groups[i];
  }
  return nullptr;
}
void SomfyShadeController::compressRepeaters() {
  for(uint8_t i = 0, j = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(this->repeaters[i] != 0) {
      if(i != j) {
        this->repeaters[j] = this->repeaters[i];
        this->repeaters[i] = 0;
        memcpy(this->repeaterNames[j], this->repeaterNames[i], sizeof(this->repeaterNames[j]));
        this->repeaterNames[i][0] = '\0';
      }
      j++;
    }
  }
}
void SomfyShadeController::emitState(uint8_t num) {
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade *shade = &this->shades[i];
    if(shade->getShadeId() == 255) continue;
    shade->emitState(num);
  }
}
uint8_t SomfyShadeController::getNextShadeId() {
  // First free id. Ids run 1..SOMFY_MAX_SHADES-2 (0 and the last id are never given out), so the
  // real capacity is SOMFY_MAX_SHADES-2.
  for(uint8_t i = 1; i < SOMFY_MAX_SHADES - 1; i++) {
    bool id_exists = false;
    for(uint8_t j = 0; j < SOMFY_MAX_SHADES; j++) {
      SomfyShade *shade = &this->shades[j];
      if(shade->getShadeId() == i) {
        id_exists = true;
        break;
      }
    }
    if(!id_exists) {
      DBG_PRINT("Got next Shade Id:");
      DBG_PRINT(i);
      return i;
    }
  }
  return 255;
}
int8_t SomfyShadeController::getMaxShadeOrder() {
  int8_t order = -1;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade *shade = &this->shades[i];
    if(shade->getShadeId() == 255) continue;
    if(order < shade->sortOrder) order = shade->sortOrder;
  }
  return order;
}
int8_t SomfyShadeController::getMaxGroupOrder() {
  int8_t order = -1;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    SomfyGroup *group = &this->groups[i];
    if(group->getGroupId() == 255) continue;
    if(order < group->sortOrder) order = group->sortOrder;
  }
  return order;
}
uint8_t SomfyShadeController::getNextGroupId() {
  // First free id. Ids run 1..SOMFY_MAX_GROUPS-2 (0 and the last id are never given out), so the
  // real capacity is SOMFY_MAX_GROUPS-2.
  for(uint8_t i = 1; i < SOMFY_MAX_GROUPS - 1; i++) {
    bool id_exists = false;
    for(uint8_t j = 0; j < SOMFY_MAX_GROUPS; j++) {
      SomfyGroup *group = &this->groups[j];
      if(group->getGroupId() == i) {
        id_exists = true;
        break;
      }
    }
    if(!id_exists) {
      DBG_PRINT("Got next Group Id:");
      DBG_PRINT(i);
      return i;
    }
  }
  return 255;
}
uint8_t SomfyShadeController::getNextRoomId() {
  // First free id. Ids run 1..SOMFY_MAX_ROOMS-2 (0 and the last id are never given out), so the
  // real capacity is SOMFY_MAX_ROOMS-2.
  for(uint8_t i = 1; i < SOMFY_MAX_ROOMS - 1; i++) {
    bool id_exists = false;
    for(uint8_t j = 0; j < SOMFY_MAX_ROOMS; j++) {
      SomfyRoom *room = &this->rooms[j];
      if(room->roomId == i) {
        id_exists = true;
        break;
      }
    }
    if(!id_exists) {
      DBG_PRINT("Got next room Id:");
      DBG_PRINT(i);
      return i;
    }
  }
  return 0;
}
int8_t SomfyShadeController::getMaxRoomOrder() {
  int8_t order = -1;
  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    SomfyRoom *room = &this->rooms[i];
    if(room->roomId == 0) continue;
    if(order < room->sortOrder) order = room->sortOrder;
  }
  return order;
}
uint8_t SomfyShadeController::repeaterCount() {
  uint8_t count = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(this->repeaters[i] != 0) count++;
  }
  return count;
}
uint8_t SomfyShadeController::roomCount() {
  uint8_t count = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    if(this->rooms[i].roomId != 0) count++;
  }
  return count;
}
uint8_t SomfyShadeController::shadeCount() {
  uint8_t count = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() != 255) count++;
  }
  return count;
}
uint8_t SomfyShadeController::groupCount() {
  uint8_t count = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    if(this->groups[i].getGroupId() != 255) count++;
  }
  return count;
}
uint32_t SomfyShadeController::getNextRemoteAddress(uint8_t id) {
  uint32_t address = this->startingAddress + id;
  while(this->isRemoteAddressInUse(address, 255, 255)) address++;
  return address;
}
bool SomfyShadeController::isRemoteAddressInUse(uint32_t address, uint8_t exceptShadeId, uint8_t exceptGroupId) {
  if(address == 0) return false; // "no address" sentinel, see SomfyShade::clear().
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() == 255) continue;
    if(this->shades[i].getShadeId() == exceptShadeId) continue;
    if(this->shades[i].getRemoteAddress() == address) return true;
  }
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    if(this->groups[i].getGroupId() == 255) continue;
    if(this->groups[i].getGroupId() == exceptGroupId) continue;
    if(this->groups[i].getRemoteAddress() == address) return true;
  }
  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) {
    if(this->listeners[i].address == address) return true;
  }
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(this->repeaters[i] == address) return true;
  }
  return false;
}
// Load and restore skip validateJSON: an old or hand-edited backup can bring back a duplicate. The
// last holder gets a free address and becomes unpaired; the first keeps its own, known to the motor.
bool SomfyShadeController::fixRemoteAddresses() {
  bool fixed = false;
  for(int16_t i = SOMFY_MAX_SHADES + SOMFY_MAX_GROUPS - 1; i >= 0; i--) {
    SomfyShade *shade = i < SOMFY_MAX_SHADES ? &this->shades[i] : nullptr;
    SomfyRemote *r = shade ? (SomfyRemote *)shade : (SomfyRemote *)&this->groups[i - SOMFY_MAX_SHADES];
    uint8_t sid = shade ? shade->getShadeId() : 255, gid = shade ? 255 : this->groups[i - SOMFY_MAX_SHADES].getGroupId();
    if(sid == 255 && gid == 255) continue;
    uint32_t addr = r->getRemoteAddress();
    if(addr != 0 && addr <= 0xFFFFFF && !this->isRemoteAddressInUse(addr, sid, gid)) continue;
    r->setRemoteAddress(this->getNextRemoteAddress(shade ? sid : gid));
    if(shade) shade->paired = false;
    Serial.printf("[CFG] %s %u: radio ID %lu duplicated or invalid, now %lu\n", shade ? "shade" : "group", shade ? sid : gid,
      (unsigned long)addr, (unsigned long)r->getRemoteAddress());
    fixed = true;
  }
  return fixed;
}
SomfyShade *SomfyShadeController::addShade(JsonObject &obj, int8_t &err) {
  err = 0;
  uint8_t shadeId = this->getNextShadeId();
  if(shadeId == 255) return nullptr;
  SomfyShade *shade = nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() == 255) { shade = &this->shades[i]; break; }
  }
  if(shade) {
    // Filled while the slot id is still 255: loopTask (checkMovement, setGPIOs) skips it and never
    // sees a half-filled device. The id comes last.
    err = shade->fromJSON(obj);
    if(err != 0) {
      shade->clear();
      return nullptr;
    }
    shade->sortOrder = this->getMaxShadeOrder() + 1;
    shade->setShadeId(shadeId);
    this->isDirty = true;
    shade->save();
    shade->emitState("shadeAdded");
  // MQTT index refreshed here, or an add/delete while the broker is connected would leave
  // `shades`/`groups` stale until the next reconnect. No-op if MQTT is down or disabled.
    this->publishShadeIndex();
  }
  return shade;
}
SomfyShade *SomfyShadeController::addShade() {
  uint8_t shadeId = this->getNextShadeId();
  if(shadeId == 255) return nullptr;
  SomfyShade *shade = nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() == 255) { shade = &this->shades[i]; break; }
  }
  if(shade) {
    shade->setShadeId(shadeId);
    shade->sortOrder = this->getMaxShadeOrder() + 1;
    DBG_PRINTF("Sort order set to %d\n", shade->sortOrder);
    this->isDirty = true;
  }
  return shade;
}
bool SomfyShadeController::unlinkRepeater(uint32_t address) {
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(this->repeaters[i] == address) {
      this->repeaters[i] = 0;
      this->repeaterNames[i][0] = '\0';
    }
  }
  this->compressRepeaters();
  this->isDirty = true;
  return true;
}
bool SomfyShadeController::linkRepeater(uint32_t address) {
  bool bSet = false;
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(!bSet && this->repeaters[i] == address) bSet = true;
    else if(bSet && this->repeaters[i] == address) {
      this->repeaters[i] = 0;
      this->repeaterNames[i][0] = '\0';
    }
  }
  if(!bSet) {
    for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
      if(this->repeaters[i] == 0) {
        this->repeaters[i] = address;
        this->repeaterNames[i][0] = '\0';
        return true;
      }
    }
  }
  // False only when the list is full and the address was not in it.
  return bSet;
}
// The name is written as-is into a fixed-width shades.cfg field (writeString): a comma or a newline
// would read as the end of the field or record. Replaced by a space rather than refused, so
// "Terrace, zone 3" stays readable.
static void setCfgName(char *dst, size_t len, const char *name) {
  strlcpyUtf8(dst, name ? name : "", len);
  for(char *p = dst; *p; p++) {
    if(*p == ',' || *p == '\n' || *p == '\r') *p = ' ';
  }
}
static void setListenerName(somfy_listener_t *l, const char *name) { setCfgName(l->name, sizeof(l->name), name); }
bool SomfyShadeController::renameRepeater(uint32_t address, const char *name) {
  if(address == 0) return false;
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(this->repeaters[i] == address) {
      setCfgName(this->repeaterNames[i], sizeof(this->repeaterNames[i]), name);
      this->isDirty = true;
      return true;
    }
  }
  return false;
}
bool SomfyShadeController::isLinkedRemote(uint32_t address) {
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() == 255) continue;
    for(uint8_t j = 0; j < SOMFY_MAX_LINKED_REMOTES; j++)
      if(this->shades[i].linkedRemotes[j].getRemoteAddress() == address) return true;
  }
  return false;
}
const char *SomfyShadeController::remoteName(uint32_t address) {
  for(uint8_t i = 0; address != 0 && i < SOMFY_MAX_REMOTE_NAMES; i++)
    if(this->remoteNames[i].address == address) return this->remoteNames[i].name;
  return "";
}
bool SomfyShadeController::renameRemote(uint32_t address, const char *name) {
  if(address == 0) return false;
  somfy_remote_name_t *slot = nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_REMOTE_NAMES && !slot; i++)
    if(this->remoteNames[i].address == address) slot = &this->remoteNames[i];
  if(!name || !name[0]) {
    if(slot) { *slot = somfy_remote_name_t(); this->isDirty = true; }
    return true;
  }
  // A slot is free once its address is no longer linked to any device.
  for(uint8_t i = 0; i < SOMFY_MAX_REMOTE_NAMES && !slot; i++) {
    uint32_t a = this->remoteNames[i].address;
    if(a == 0 || !this->isLinkedRemote(a)) slot = &this->remoteNames[i];
  }
  if(!slot) return false;
  slot->address = address;
  setCfgName(slot->name, sizeof(slot->name), name);
  this->isDirty = true;
  return true;
}
void SomfyShadeController::compressListeners() {
  for(uint8_t i = 0, j = 0; i < SOMFY_MAX_LISTENERS; i++) {
    if(this->listeners[i].address != 0) {
      if(i != j) {
        this->listeners[j] = this->listeners[i];
        this->listeners[i] = somfy_listener_t();
      }
      j++;
    }
  }
}
somfy_listener_t *SomfyShadeController::findListener(uint32_t address) {
  if(address == 0) return nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) {
    if(this->listeners[i].address == address) return &this->listeners[i];
  }
  return nullptr;
}
uint8_t SomfyShadeController::listenerCount() {
  uint8_t count = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) {
    if(this->listeners[i].address != 0) count++;
  }
  return count;
}
int8_t SomfyShadeController::linkListener(uint32_t address, const char *name) {
  if(address == 0 || address > 0xFFFFFF) return -15;
  somfy_listener_t *l = this->findListener(address);
  if(l) {
    // Already listened to: a new scan of the same remote only renames it.
    setListenerName(l, name);
    this->isDirty = true;
    return 0;
  }
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(this->repeaters[i] == address) return -17;
  }
  if(this->isRemoteAddressInUse(address, 255, 255)) return -14;
  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) {
    if(this->listeners[i].address == 0) {
      this->listeners[i] = somfy_listener_t();
      this->listeners[i].address = address;
      setListenerName(&this->listeners[i], name);
      this->isDirty = true;
      return 0;
    }
  }
  return -16;
}
bool SomfyShadeController::unlinkListener(uint32_t address) {
  somfy_listener_t *l = this->findListener(address);
  if(!l) return false;
  *l = somfy_listener_t();
  this->compressListeners();
  this->isDirty = true;
  return true;
}
bool SomfyShadeController::renameListener(uint32_t address, const char *name) {
  somfy_listener_t *l = this->findListener(address);
  if(!l) return false;
  setListenerName(l, name);
  this->isDirty = true;
  return true;
}
SomfyShade *SomfyShadeController::findShadeByLinkedRemote(uint32_t address) {
  if(address == 0) return nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade *shade = &this->shades[i];
    if(shade->getShadeId() == 255) continue;
    for(uint8_t j = 0; j < SOMFY_MAX_LINKED_REMOTES; j++) {
      if(shade->linkedRemotes[j].getRemoteAddress() == address) return shade;
    }
  }
  return nullptr;
}
SomfyRoom *SomfyShadeController::addRoom(JsonObject &obj) {
  SomfyRoom *room = this->addRoom();
  if(room) {
    room->fromJSON(obj);
    room->save();
    room->emitState("roomAdded");
    // emitState() publishes the room's own topics; the `rooms` index must be refreshed here too,
    // not only on broker connect. No-op if MQTT is down or disabled.
    this->publishRoomIndex();
  }
  return room;
}
SomfyRoom *SomfyShadeController::addRoom() {
  uint8_t roomId = this->getNextRoomId();
  if(roomId == 0) return nullptr;
  SomfyRoom *room = nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    if(this->rooms[i].roomId == 0) { room = &this->rooms[i]; break; }
  }
  if(room) {
    room->roomId = roomId;
    room->sortOrder = this->getMaxRoomOrder() + 1;
    this->isDirty = true;
  }
  return room;
}

SomfyGroup *SomfyShadeController::addGroup(JsonObject &obj, int8_t &err) {
  err = 0;
  SomfyGroup *group = this->addGroup();
  if(group) {
    err = group->fromJSON(obj);
    if(err == 0 && group->getRemoteAddress() == 0) group->setRemoteAddress(this->getNextRemoteAddress(group->getGroupId()));
    if(err != 0) {
      group->clear();
      this->isDirty = true;
      return nullptr;
    }
    group->takeKnownCode();
    group->save();
    group->emitState("groupAdded");
  // MQTT index refreshed here, or an add/delete while the broker is connected would leave
  // `shades`/`groups` stale until the next reconnect. No-op if MQTT is down or disabled.
    this->publishGroupIndex();
  }
  return group;
}
SomfyGroup *SomfyShadeController::addGroup() {
  uint8_t groupId = this->getNextGroupId();
  if(groupId == 255) return nullptr;
  SomfyGroup *group = nullptr;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    if(this->groups[i].getGroupId() == 255) { group = &this->groups[i]; break; }
  }
  if(group) {
    group->setGroupId(groupId);
    group->sortOrder = this->getMaxGroupOrder() + 1;
    this->isDirty = true;
  }
  return group;
}
void SomfyShadeController::sendFrame(somfy_frame_t &frame, uint8_t repeat) {
  repeat = constrain(repeat, 1, MAX_TX_REPEATS);
  somfy.transceiver.beginTransmit();
  byte frm[10];
  frame.encodeFrame(frm);
  this->transceiver.sendFrame(frm, frame.bitLength == 56 ? 2 : 12, frame.bitLength);
  for(uint8_t i = 0; i < repeat; i++) {
    // For each 80-bit frame we need to adjust the byte encoding for the
    // silence.
    if(frame.bitLength == 80) frame.encode80BitFrame(&frm[0], i + 1);
    this->transceiver.sendFrame(frm, frame.bitLength == 56 ? 7 : 6, frame.bitLength);
    wdtReset();
  }
  this->transceiver.endTransmit();
}
bool SomfyShadeController::deleteShade(uint8_t shadeId) {
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() == shadeId) {
      shades[i].emitState("shadeRemoved");
      shades[i].unpublish();
      this->shades[i].clear();
    }
  }
  // MQTT index refreshed here, or an add/delete while the broker is connected would leave
  // `shades`/`groups` stale until the next reconnect. No-op if MQTT is down or disabled.
  this->publishShadeIndex();
  // Purge orphan references to this device from groups, whose next getShadeById() would otherwise
  // return nullptr (command send, emitState, etc.).
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    if(this->groups[i].getGroupId() != 255 && this->groups[i].hasShadeId(shadeId)) {
      this->groups[i].unlinkShade(shadeId);
    }
  }
  if(schedule.deleteSchedulesForTarget(schedule_target_t::SHADE, shadeId) > 0) schedule.commit();
  if(scenes.removeShade(shadeId) > 0) scenes.commit();
  settings.clearDashHide(false, shadeId);
  this->commit();
  return true;
}
bool SomfyShadeController::deleteRoom(uint8_t roomId) {
  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    if(this->rooms[i].roomId == roomId) {
      for(uint8_t j = 0; j < SOMFY_MAX_SHADES; j++) {
        if(shades[j].roomId == roomId) {
          shades[j].roomId = 0;
          shades[j].emitState();
        }
      }
      for(uint8_t j = 0; j < SOMFY_MAX_GROUPS; j++) {
        if(groups[j].roomId == roomId) {
          groups[j].roomId = 0;
          groups[j].emitState();
        }
      }
      scenes.clearRoom(roomId);
      // ORDER MATTERS: SomfyRoom::emitState() ends with this->publish(), so unpublish() must come
      // AFTER it or "roomRemoved" would republish the topics just cleared. Same order as deleteShade()
      // and deleteGroup().
      rooms[i].emitState("roomRemoved");
      rooms[i].unpublish();
      this->rooms[i].clear();
    }
  }
  this->publishRoomIndex();
  this->commit();
  return true;
}

bool SomfyShadeController::deleteGroup(uint8_t groupId) {
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    if(this->groups[i].getGroupId() == groupId) {
      groups[i].emitState("groupRemoved");
      groups[i].unpublish();
      this->groups[i].clear();
    }
  }
  // MQTT index refreshed here, or an add/delete while the broker is connected would leave
  // `shades`/`groups` stale until the next reconnect. No-op if MQTT is down or disabled.
  this->publishGroupIndex();
  if(schedule.deleteSchedulesForTarget(schedule_target_t::GROUP, groupId) > 0) schedule.commit();
  settings.clearDashHide(true, groupId);
  this->commit();
  return true;
}

bool SomfyShadeController::loadShadesFile(const char *filename) { return ShadeConfigFile::load(this, filename); }
void SomfyShadeController::loop() {
  if(this->restorePending) {
    // Lock held while /shades.tmp is read: an upload rewriting it waits, and a lock already taken
    // just postpones the attempt to the next pass.
    bool expected = false;
    if(fsLocked.compare_exchange_strong(expected, true)) {
      this->restorePending = false;
      bool ok = ShadeConfigFile::restore(this, "/shades.tmp", this->restoreOpts);
      fsLocked = false;
      Serial.printf("[CFG] restore %s\n", ok ? "applied" : "refused");
      this->commit();
      rebootDelay.rebootTime = millis() + 1000;
      rebootDelay.reboot = true;
    }
  }
  if(this->loadPending) {
    bool expected = false;
    if(fsLocked.compare_exchange_strong(expected, true)) {
      this->loadPending = false;
      bool ok = ShadeConfigFile::load(this, "/shades.tmp");
      fsLocked = false;
      Serial.printf("[CFG] shades.tmp %s\n", ok ? "loaded" : "refused");
      if(ok) this->commit();
    }
  }
  this->transceiver.loop();
  radioJobs.loop();
  int8_t dirs[SOMFY_MAX_SHADES + 1] = {0};
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() != 255) {
      this->shades[i].checkMovement();
      this->shades[i].setGPIOs();
      // MQTT movement state, here rather than on the movement path's emitState() calls: whatever
      // path changed the position, it is seen on the next pass. No-op while nothing changed,
      // throttled during a move (see SomfyExpose.cpp).
      this->shades[i].publishMovementState();
      this->shades[i].publishRemoteState();
      if(this->shades[i].getShadeId() <= SOMFY_MAX_SHADES) dirs[this->shades[i].getShadeId()] = this->shades[i].direction;
    }
  }
  // A group has no movement of its own: its direction is the one its moving members share, else 0.
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    SomfyGroup &group = this->groups[i];
    if(group.getGroupId() == 255) continue;
    bool up = false, down = false;
    for(uint8_t k = 0; k < SOMFY_MAX_GROUPED_SHADES && group.linkedShades[k] != 0; k++) {
      const int8_t d = group.linkedShades[k] <= SOMFY_MAX_SHADES ? dirs[group.linkedShades[k]] : 0;
      up |= d < 0;
      down |= d > 0;
    }
    group.p_direction(up == down ? 0 : up ? -1 : 1);
  }
  // Only commit the file once per second.
  if(this->isDirty && millis() - this->lastCommit > 1000) {
    this->commit();
  }
}
