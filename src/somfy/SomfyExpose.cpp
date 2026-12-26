// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <ArduinoJson.h>
#include "ConfigSettings.h"
#include "Somfy.h"
#include "Sockets.h"
#include "MQTT.h"

// MQTT state of devices, groups and rooms, and their Home Assistant discovery entries. Reads the
// model only: never writes a movement target.

#include <Preferences.h>

extern MQTTClass mqtt;
extern SomfyShadeController somfy;
extern SocketEmitter sockEmit;
extern ConfigSettings settings;

// --- Ids actually published to MQTT ---
//
// A device deleted while MQTT was disconnected never goes through unpublish(), so its retained
// topics would stay on the broker. Sweeping every possible id on each connection would send ~600
// empty messages and create ghost entries. Instead one bit per published id is persisted (devices,
// groups, rooms), and on connect only ids in the previous mask that no longer exist are cleared.
// NVS is written only when a mask changes: these run on every add/delete and would wear the flash.
#define MQTT_PUB_NAMESPACE "mqttpub"
static void loadPublishedMasks(uint32_t &shadeMask, uint16_t &groupMask, uint32_t &roomMask) {
  Preferences pref;  // local instance: see the invariant at the top of ConfigSettings.h
  // Read-write on purpose: on first boot the namespace does not exist and a read-only begin()
  // prints a false "nvs_open failed: NOT_FOUND" error (CORE_DEBUG_LEVEL=1). Read-write just
  // creates it.
  pref.begin(MQTT_PUB_NAMESPACE, false);
  shadeMask = pref.getULong("shades", 0);
  groupMask = (uint16_t)pref.getUShort("groups", 0);
  // Separate key because NVS is typed: getULong on the U16 "rooms" key would return 0. The U16
  // key is read only until storeRoomMask() replaces it.
  roomMask = pref.isKey("rooms32") ? pref.getULong("rooms32", 0) : pref.getUShort("rooms", 0);
  pref.end();
}
static void storeShadeMask(uint32_t mask) {
  Preferences pref;  // local instance: see the invariant at the top of ConfigSettings.h
  pref.begin(MQTT_PUB_NAMESPACE, false);
  if(pref.getULong("shades", 0) != mask) pref.putULong("shades", mask);
  pref.end();
}
static void storeGroupMask(uint16_t mask) {
  Preferences pref;  // local instance: see the invariant at the top of ConfigSettings.h
  pref.begin(MQTT_PUB_NAMESPACE, false);
  if(pref.getUShort("groups", 0) != mask) pref.putUShort("groups", mask);
  pref.end();
}
static void storeRoomMask(uint32_t mask) {
  Preferences pref;  // local instance: see the invariant at the top of ConfigSettings.h
  pref.begin(MQTT_PUB_NAMESPACE, false);
  if(!pref.isKey("rooms32") || pref.getULong("rooms32", 0) != mask) {
    pref.putULong("rooms32", mask);
    if(pref.isKey("rooms")) pref.remove("rooms");
  }
  pref.end();
}

void SomfyRoom::publish() {
  if(mqtt.connected()) {
    char topic[64];
    sprintf(topic, "rooms/%d/roomId", this->roomId);
    mqtt.publish(topic, this->roomId, true);
    sprintf(topic, "rooms/%d/name", this->roomId);
    mqtt.publish(topic, this->name, true);
    sprintf(topic, "rooms/%d/sortOrder", this->roomId);
    mqtt.publish(topic, this->sortOrder, true);
  }
}
void SomfyRoom::unpublish() { SomfyRoom::unpublish(this->roomId); }
// By id: the sweep of rooms deleted offline has no SomfyRoom left, the slot was cleared.
void SomfyRoom::unpublish(uint8_t id) {
  if(mqtt.connected()) {
    char topic[64];
    sprintf(topic, "rooms/%d/roomId", id);
    mqtt.unpublish(topic);
    sprintf(topic, "rooms/%d/name", id);
    mqtt.unpublish(topic);
    sprintf(topic, "rooms/%d/sortOrder", id);
    mqtt.unpublish(topic);
  }
}
// Everything here is a state, so it is retained: a late subscriber reads it without waiting for
// a change. cmdSource/cmdAddress/cmd (Somfy.cpp) are events and deliberately not retained.
// A topic published under a condition must be cleared when the condition goes false, or its
// retained value stays forever. Only reached from publish() (device save, broker connect), never
// during a movement.
void SomfyShade::publishState() {
  if(mqtt.connected()) {
    this->publish("position", this->transformPosition(this->currentPos), true);
    this->publish("direction", this->direction, true);
    this->publish("target", this->transformPosition(this->target), true);
    this->publish("lastRollingCode", this->lastRollingCode, true);
    this->publish("mypos", this->transformPosition(this->myPos), true);
    this->publish("myTiltPos", this->transformPosition(this->myTiltPos), true);
    if(this->tiltType != tilt_types::none) {
      this->publish("tiltDirection", this->tiltDirection, true);
      this->publish("tiltPosition", this->transformPosition(this->currentTiltPos), true);
      this->publish("tiltTarget", this->transformPosition(this->tiltTarget), true);
    }
    else {
      SomfyShade::unpublish(this->shadeId, "tiltDirection");
      SomfyShade::unpublish(this->shadeId, "tiltPosition");
      SomfyShade::unpublish(this->shadeId, "tiltTarget");
    }
    // Sync the publishMovementState() cache, or the next loop pass would republish the same
    // values. Cleared tilt topics go back to "never published" (-2) so re-enabling tilt
    // republishes them even if the value did not change.
    this->pubPosition = this->transformPosition(this->currentPos);
    this->pubDirection = this->direction;
    this->pubTarget = this->transformPosition(this->target);
    if(this->tiltType != tilt_types::none) {
      this->pubTiltDirection = this->tiltDirection;
      this->pubTiltPosition = this->transformPosition(this->currentTiltPos);
      this->pubTiltTarget = this->transformPosition(this->tiltTarget);
    }
    else this->pubTiltDirection = this->pubTiltPosition = this->pubTiltTarget = -2;
    this->publishFlags();
    this->pubFlags = this->flags;
    this->publishSlots(true);
  }
}
// `slots` follows the target while moving, so a switch does not flip back on the way. `closure` is
// only updated at rest: a closing shutter passes through the slots.
void SomfyShade::publishSlots(bool force) {
  if(force) this->pubSlots = this->pubClosure = -2;
  if(!this->hasSlots()) {
    if(force) {
      SomfyShade::unpublish(this->shadeId, "slots");
      SomfyShade::unpublish(this->shadeId, "closure");
    }
    return;
  }
  const int8_t at = this->transformPosition(99.0f);
  const int8_t pos = this->transformPosition(this->currentPos);
  const int8_t on = (this->direction != 0 ? this->transformPosition(this->target) : pos) == at;
  if(on != this->pubSlots) { this->publish("slots", static_cast<uint8_t>(on), true); this->pubSlots = on; }
  if(this->direction != 0) return;
  static const char *const states[] = { "open", "slots", "closed" };
  const int8_t closure = pos == at ? 1 : pos == this->transformPosition(100.0f) ? 2 : 0;
  if(closure != this->pubClosure) { this->publish("closure", states[closure], true); this->pubClosure = closure; }
}
// Single emitter of the topics derived from `flags`. Does NOT set pubFlags: the two callers differ
// (publishState() forces everything, publishMovementState() comes here only on a change).
void SomfyShade::publishFlags() {
  if(!mqtt.connected()) return;
  const uint8_t sunFlag = !!(this->flags & static_cast<uint8_t>(somfy_flags_t::SunFlag));
  const uint8_t isSunny = !!(this->flags & static_cast<uint8_t>(somfy_flags_t::Sunny));
  const uint8_t isWindy = !!(this->flags & static_cast<uint8_t>(somfy_flags_t::Windy));
  this->publish("flags", this->flags, true);
  if(this->hasSunSensor()) {
    this->publish("sunFlag", sunFlag, true);
    this->publish("sunny", isSunny, true);
  }
  else {
    SomfyShade::unpublish(this->shadeId, "sunFlag");
    SomfyShade::unpublish(this->shadeId, "sunny");
  }
  this->publish("windy", isWindy, true);
}
// Position throttle during a movement: checkMovement() changes the integer position up to 5 times
// a second, and each mqtt.publish() runs on loopTask, which also sequences the radio (a slow broker
// costs up to setSocketTimeout(2)). The final position is published without delay.
#define MQTT_MOVE_PUBLISH_MS 1000
// emitState() only feeds the WebSocket. Rather than hooking every emitState() call of the movement
// path, the current state is compared with what was published, on every loop pass, so any path
// that changes the position is seen.
void SomfyShade::publishMovementState() {
  if(!mqtt.connected()) return;
  // Direction is never throttled: it drives the opening/closing/stopped state and only changes
  // at transitions.
  if(this->direction != this->pubDirection) {
    this->publish("direction", this->direction, true);
    this->pubDirection = this->direction;
  }
  if(this->tiltType != tilt_types::none && this->tiltDirection != this->pubTiltDirection) {
    this->publish("tiltDirection", this->tiltDirection, true);
    this->pubTiltDirection = this->tiltDirection;
  }
  // Flags are not throttled either, and must stay before the throttle return below: a wind
  // sensor typically fires during a movement.
  if((int16_t)this->flags != this->pubFlags) {
    this->publishFlags();
    this->pubFlags = this->flags;
  }
  this->publishSlots(false);
  // Throttled only while moving: once idle, the final position goes out on the next loop pass.
  if(!this->isIdle() && (uint32_t)(millis() - this->lastMqttMove) < MQTT_MOVE_PUBLISH_MS) return;
  bool sent = false;
  const int8_t pos = this->transformPosition(this->currentPos);
  const int8_t tgt = this->transformPosition(this->target);
  if(pos != this->pubPosition) { this->publish("position", pos, true); this->pubPosition = pos; sent = true; }
  if(tgt != this->pubTarget) { this->publish("target", tgt, true); this->pubTarget = tgt; sent = true; }
  if(this->tiltType != tilt_types::none) {
    const int8_t tpos = this->transformPosition(this->currentTiltPos);
    const int8_t ttgt = this->transformPosition(this->tiltTarget);
    if(tpos != this->pubTiltPosition) { this->publish("tiltPosition", tpos, true); this->pubTiltPosition = tpos; sent = true; }
    if(ttgt != this->pubTiltTarget) { this->publish("tiltTarget", ttgt, true); this->pubTiltTarget = ttgt; sent = true; }
  }
  // Timestamp only when something was sent, or an idle device would delay the first movement
  // update by a full window.
  if(sent) this->lastMqttMove = millis();
}
void SomfyShade::publishRemotes() {
  if(!mqtt.connected()) return;
  char rtopic[24];
  for(uint8_t i = 0; i < SOMFY_MAX_LINKED_REMOTES; i++) {
    uint32_t addr = this->linkedRemotes[i].getRemoteAddress();
    const uint16_t bit = (uint16_t)(1U << i);
    if(addr == 0 && !(this->pubRemoteSlots & bit)) continue;
    this->linkedRemotes[i].pubRssi = 127;
    snprintf(rtopic, sizeof(rtopic), "remotes/%u/address", (unsigned)(i + 1));
    if(addr != 0) {
      this->publish(rtopic, addr, true);
      this->pubRemoteSlots |= bit;
    }
    else {
      SomfyShade::unpublish(this->shadeId, rtopic);
      snprintf(rtopic, sizeof(rtopic), "remotes/%u/rssi", (unsigned)(i + 1));
      SomfyShade::unpublish(this->shadeId, rtopic);
      this->pubRemoteSlots &= ~bit;
    }
    this->publishRemoteDisco(i + 1, addr != 0);
  }
}
void SomfyShade::publishRemoteDisco(uint8_t slot, bool present) {
  if(!mqtt.connected()) return;
  char object[8];
  snprintf(object, sizeof(object), "%ur%u", this->shadeId, slot);
  if(!present) { mqtt.unpublishEntityDisco("sensor", object); return; }
  if(!settings.MQTT.pubDisco) return;
  char buf[96];   // rootTopic (64) + "/shades/" + id
  DynamicJsonDocument doc(1024);
  JsonObject obj = doc.to<JsonObject>();
  snprintf(buf, sizeof(buf), "%s/shades/%u", settings.MQTT.rootTopic, this->shadeId);
  obj["~"] = buf;
  mqtt.discoDevice(obj);
  // A remote name shows up at the next discovery publish; unique_id does not change.
  const char *rname = somfy.remoteName(this->linkedRemotes[slot - 1].getRemoteAddress());
  if(rname[0] && this->name[0] != '\0') snprintf(buf, sizeof(buf), "%s %s", this->name, rname);
  else if(this->name[0] != '\0') snprintf(buf, sizeof(buf), "%s telecommande %u", this->name, slot);
  else snprintf(buf, sizeof(buf), "Equipement %u telecommande %u", this->shadeId, slot);
  obj["name"] = buf;
  snprintf(buf, sizeof(buf), "mqtt_%s_shade%u_remote%u", settings.serverId, this->shadeId, slot);
  obj["unique_id"] = buf;
  snprintf(buf, sizeof(buf), "~/remotes/%u/rssi", slot);
  obj["state_topic"] = buf;
  obj["device_class"] = "signal_strength";
  obj["unit_of_measurement"] = "dBm";
  obj["state_class"] = "measurement";
  obj["entity_category"] = "diagnostic";
  obj["enabled_by_default"] = true;
  mqtt.publishEntityDisco("sensor", object, obj);
}
void SomfyShade::unpublishRemoteDisco(uint8_t id) {
  if(!mqtt.connected()) return;
  char object[8];
  for(uint8_t slot = 1; slot <= SOMFY_MAX_LINKED_REMOTES; slot++) {
    snprintf(object, sizeof(object), "%ur%u", id, slot);
    mqtt.unpublishEntityDisco("sensor", object);
  }
}
void SomfyShade::publishRemoteState() {
  if((uint32_t)(millis() - this->lastMqttRssi) < 5000) return;
  if(!mqtt.connected()) return;
  char rtopic[24];
  for(uint8_t i = 0; i < SOMFY_MAX_LINKED_REMOTES; i++) {
    if(this->linkedRemotes[i].getRemoteAddress() == 0) continue;
    int8_t rssi = this->linkedRemotes[i].lastRssi;
    if(rssi == SomfyLinkedRemote::RSSI_UNKNOWN) continue;
    if(rssi == this->linkedRemotes[i].pubRssi) continue;
    snprintf(rtopic, sizeof(rtopic), "remotes/%u/rssi", (unsigned)(i + 1));
    this->publish(rtopic, rssi, true);
    this->linkedRemotes[i].pubRssi = rssi;
  }
  // Rearmed even when nothing was sent, or the scan would run on every loop pass after 5 s.
  this->lastMqttRssi = millis();
}
void SomfyShade::publishDisco() {
  if(!mqtt.connected() || !settings.MQTT.pubDisco) return;
  char topic[128] = "";
  DynamicJsonDocument doc(2048);
  JsonObject obj = doc.to<JsonObject>();
  snprintf(topic, sizeof(topic), "%s/shades/%d", settings.MQTT.rootTopic, this->shadeId);
  obj["~"] = topic;
  mqtt.discoDevice(obj);
  obj["name"] = this->name;
  snprintf(topic, sizeof(topic), "mqtt_%s_shade%d", settings.serverId, this->shadeId);
  obj["unique_id"] = topic;
  const char *devClass = nullptr;
  switch(this->shadeType) {
    case shade_types::blind: devClass = "blind"; break;
    case shade_types::lgate:
    case shade_types::cgate:
    case shade_types::rgate:
    case shade_types::lgate1:
    case shade_types::cgate1:
    case shade_types::rgate1:
    case shade_types::ldrapery:
    case shade_types::rdrapery:
    case shade_types::cdrapery: devClass = "curtain"; break;
    case shade_types::garage1:
    case shade_types::garage3: devClass = "garage"; break;
    case shade_types::awning: devClass = "awning"; break;
    case shade_types::shutter: devClass = "shutter"; break;
    case shade_types::drycontact2:
    case shade_types::drycontact: break;
    default: devClass = "shade"; break;
  }
  if(devClass) {
    obj["device_class"] = devClass;
    // An awning extends towards 100: its "open" is the reverse of the other types.
    // flipPosition only changes the reported position, never the direction.
    const bool awning = this->shadeType == shade_types::awning;
    const bool inv = this->flipPosition != awning;
    obj["payload_close"] = awning ? "-1" : "1";
    obj["payload_open"] = awning ? "1" : "-1";
    obj["position_open"] = inv ? 100 : 0;
    obj["position_closed"] = inv ? 0 : 100;
    obj["state_closing"] = awning ? "-1" : "1";
    obj["state_opening"] = awning ? "1" : "-1";
  }
  if(this->shadeType != shade_types::drycontact && this->shadeType != shade_types::drycontact2) {
    if(this->tiltType != tilt_types::tiltonly) {
      obj["command_topic"] = "~/direction/set";
      obj["position_topic"] = "~/position";
      obj["set_position_topic"] = "~/target/set";
      obj["state_topic"] = "~/direction";
      obj["payload_stop"] = "0";
      obj["state_stopped"] = "0";
    }
    else {
      obj["payload_close"] = nullptr;
      obj["payload_open"] = nullptr;
      obj["payload_stop"] = nullptr;
    }

    if(this->tiltType != tilt_types::none) {
      obj["tilt_command_topic"] = "~/tiltTarget/set";
      obj["tilt_status_topic"] = "~/tiltPosition";
    }
  }
  else {
    obj["payload_on"] = 100;
    obj["payload_off"] = 0;
    obj["state_off"] = 0;
    obj["state_on"] = 100;
    obj["state_topic"] = "~/position";
    obj["command_topic"] = "~/target/set";
  }

  obj["enabled_by_default"] = true;
  const bool isSwitch = this->shadeType == shade_types::drycontact || this->shadeType == shade_types::drycontact2;
  char object[4];
  snprintf(object, sizeof(object), "%u", this->shadeId);
  mqtt.publishEntityDisco(isSwitch ? "switch" : "cover", object, obj);
  // Clear the entry of the OTHER family: a device can switch between cover and drycontact
  // (switch), and the old retained entry would stay as a ghost entity in Home Assistant.
  mqtt.unpublishEntityDisco(isSwitch ? "cover" : "switch", object);
  if(this->hasSlots()) this->publishSlotsDisco();
  else SomfyShade::unpublishSlotsDisco(this->shadeId);
}
void SomfyShade::publishSlotsDisco() {
  // MQTT discovery has no translations: the firmware sends the texts itself.
  const bool fr = strcmp(settings.language, "fr") == 0;
  char base[80], buf[64], object[12];
  snprintf(base, sizeof(base), "%s/shades/%u", settings.MQTT.rootTopic, this->shadeId);
  DynamicJsonDocument doc(1024);
  JsonObject obj = doc.to<JsonObject>();
  obj["~"] = base;
  mqtt.discoDevice(obj);
  snprintf(buf, sizeof(buf), "%s %s", this->name, fr ? "ajours" : "slots");
  obj["name"] = buf;
  snprintf(buf, sizeof(buf), "mqtt_%s_shade%u_slots", settings.serverId, this->shadeId);
  obj["unique_id"] = buf;
  obj["state_topic"] = "~/slots";
  obj["command_topic"] = "~/slots/set";
  obj["payload_on"] = "1";
  obj["payload_off"] = "0";
  obj["icon"] = "mdi:window-shutter";
  snprintf(object, sizeof(object), "%uslots", this->shadeId);
  mqtt.publishEntityDisco("switch", object, obj);

  doc.clear();
  obj = doc.to<JsonObject>();
  obj["~"] = base;
  mqtt.discoDevice(obj);
  snprintf(buf, sizeof(buf), "%s %s", this->name, fr ? "fermeture" : "closure");
  obj["name"] = buf;
  snprintf(buf, sizeof(buf), "mqtt_%s_shade%u_closure", settings.serverId, this->shadeId);
  obj["unique_id"] = buf;
  obj["state_topic"] = "~/closure";
  obj["value_template"] = fr
    ? "{{ {'open':'Ouvert','slots':'Ajours ouverts','closed':'Fermé'}.get(value) }}"
    : "{{ {'open':'Open','slots':'Slots open','closed':'Closed'}.get(value) }}";
  obj["device_class"] = "enum";
  JsonArray options = obj.createNestedArray("options");
  options.add(fr ? "Ouvert" : "Open");
  options.add(fr ? "Ajours ouverts" : "Slots open");
  options.add(fr ? "Fermé" : "Closed");
  obj["icon"] = "mdi:window-shutter-settings";
  snprintf(object, sizeof(object), "%uclosure", this->shadeId);
  mqtt.publishEntityDisco("sensor", object, obj);
}
void SomfyShade::unpublishSlotsDisco(uint8_t id) {
  char object[12];
  snprintf(object, sizeof(object), "%uslots", id);
  mqtt.unpublishEntityDisco("switch", object);
  snprintf(object, sizeof(object), "%uclosure", id);
  mqtt.unpublishEntityDisco("sensor", object);
}
// Removes this device's discovery entries; called by /connectmqtt when discovery is disabled or
// its prefix changes. Must run BEFORE the new settings are applied: pubDisco and discoTopic must
// still describe what was published. Both families are cleared, since a type change made offline
// can leave an entry of the other family.
void SomfyShade::unpublishDisco() {
  if(!mqtt.connected() || !settings.MQTT.pubDisco) return;
  char object[4];
  snprintf(object, sizeof(object), "%u", this->shadeId);
  mqtt.unpublishEntityDisco("cover", object);
  mqtt.unpublishEntityDisco("switch", object);
  SomfyShade::unpublishRemoteDisco(this->shadeId);
  SomfyShade::unpublishSlotsDisco(this->shadeId);
}
// Sweep of every entry, for /connectmqtt.
void SomfyShadeController::unpublishDisco() {
  if(mqtt.connected() && settings.MQTT.pubDisco) mqtt.unpublishEntityDisco("cover", "home");
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() == 255) continue;
    this->shades[i].unpublishDisco();
  }
}
void SomfyShade::publish() {
  if(mqtt.connected()) {
    this->publish("shadeId", this->shadeId, true);
    this->publish("name", this->name, true);
    this->publish("remoteAddress", this->getRemoteAddress(), true);
    this->publish("shadeType", static_cast<uint8_t>(this->shadeType), true);
    this->publish("tiltType", static_cast<uint8_t>(this->tiltType), true);
    // `flags` is published by publishFlags() via publishState() below, its single owner.
    this->publish("flipCommands", this->flipCommands, true);
    this->publish("flipPosition", this->flipPosition, true);
    this->publishState();
    this->publishRemotes();
    this->publishDisco();
    sockEmit.loop(); // Keep our socket alive.
  }
}
void SomfyGroup::publishState() {
  if(mqtt.connected()) {
    this->publish("direction", this->direction, true);
    this->publish("lastRollingCode", this->lastRollingCode, true);
    this->publish("flipCommands", this->flipCommands, true);
    const uint8_t sunFlag = !!(this->flags & static_cast<uint8_t>(somfy_flags_t::SunFlag));
    const uint8_t isSunny = !!(this->flags & static_cast<uint8_t>(somfy_flags_t::Sunny));
    const uint8_t isWindy = !!(this->flags & static_cast<uint8_t>(somfy_flags_t::Windy));
    // Retained like every other group state; unconditional, unlike the device, so nothing to clear.
    this->publish("sunFlag", sunFlag, true);
    this->publish("sunny", isSunny, true);
    this->publish("windy", isWindy, true);
  }
}
void SomfyGroup::publish() {
  if(mqtt.connected()) {
    this->publish("groupId", this->groupId, true);
    this->publish("name", this->name, true);
    this->publish("remoteAddress", this->getRemoteAddress(), true);
    this->publish("groupType", static_cast<uint8_t>(this->groupType), true);
    this->publish("flags", this->flags, true);
    this->publish("sunSensor", this->hasSunSensor(), true);
    this->publishState();
  }
}
// Topic buffers are LOCAL on purpose: async_tcp (/saveShade -> publish()) and loopTask
// (publishMovementState()) both compose topics, and mqtt.publish() only takes its mutex after the
// buffer is filled. A shared file-scope buffer would send one device's value on another's topic.
#define MQTT_TOPIC_BUF 55
void SomfyGroup::unpublish() { SomfyGroup::unpublish(this->groupId); }
void SomfyShade::unpublish() { SomfyShade::unpublish(this->shadeId); }
void SomfyShade::unpublish(uint8_t id) {
  if(mqtt.connected()) {
    SomfyShade::unpublish(id, "shadeId");
    SomfyShade::unpublish(id, "name");
    SomfyShade::unpublish(id, "remoteAddress");
    SomfyShade::unpublish(id, "shadeType");
    SomfyShade::unpublish(id, "tiltType");
    SomfyShade::unpublish(id, "flags");
    SomfyShade::unpublish(id, "flipCommands");
    SomfyShade::unpublish(id, "flipPosition");
    SomfyShade::unpublish(id, "position");
    SomfyShade::unpublish(id, "direction");
    SomfyShade::unpublish(id, "target");
    SomfyShade::unpublish(id, "lastRollingCode");
    SomfyShade::unpublish(id, "mypos");
    SomfyShade::unpublish(id, "myTiltPos");
    SomfyShade::unpublish(id, "tiltDirection");
    SomfyShade::unpublish(id, "tiltPosition");
    SomfyShade::unpublish(id, "tiltTarget");
    SomfyShade::unpublish(id, "slots");
    SomfyShade::unpublish(id, "closure");
    SomfyShade::unpublish(id, "windy");
    SomfyShade::unpublish(id, "sunny");
    char rtopic[24];
    for(uint8_t i = 1; i <= SOMFY_MAX_LINKED_REMOTES; i++) {
      snprintf(rtopic, sizeof(rtopic), "remotes/%u/address", (unsigned)i);
      SomfyShade::unpublish(id, rtopic);
      snprintf(rtopic, sizeof(rtopic), "remotes/%u/rssi", (unsigned)i);
      SomfyShade::unpublish(id, rtopic);
    }
    // publishState() also emits `sunFlag` (under hasSunSensor(), which cannot be read here since
    // the slot is empty), so it is cleared unconditionally.
    SomfyShade::unpublish(id, "sunFlag");
    if(settings.MQTT.pubDisco) {
      char object[4];
      snprintf(object, sizeof(object), "%u", id);
      mqtt.unpublishEntityDisco("cover", object);
      mqtt.unpublishEntityDisco("switch", object);
      SomfyShade::unpublishRemoteDisco(id);
      SomfyShade::unpublishSlotsDisco(id);
    }
  }
}
void SomfyGroup::unpublish(uint8_t id) {
  if(mqtt.connected()) {
    SomfyGroup::unpublish(id, "groupId");
    SomfyGroup::unpublish(id, "name");
    SomfyGroup::unpublish(id, "remoteAddress");
    SomfyGroup::unpublish(id, "groupType");
    SomfyGroup::unpublish(id, "direction");
    SomfyGroup::unpublish(id, "lastRollingCode");
    SomfyGroup::unpublish(id, "flags");
    SomfyGroup::unpublish(id, "flipCommands");
    // MQTT topics are case-sensitive: publish() emits `sunSensor`.
    SomfyGroup::unpublish(id, "sunSensor");
    // Clears a retained `SunSensor` topic left on brokers by older firmware.
    SomfyGroup::unpublish(id, "SunSensor");
    // Emitted by SomfyGroup::publishState().
    SomfyGroup::unpublish(id, "sunFlag");
    SomfyGroup::unpublish(id, "sunny");
    SomfyGroup::unpublish(id, "windy");
  }
}
void SomfyGroup::unpublish(uint8_t id, const char *topic) {
  if(mqtt.connected()) {
    char mqttTopicBuffer[MQTT_TOPIC_BUF];
    snprintf(mqttTopicBuffer, sizeof(mqttTopicBuffer), "groups/%u/%s", id, topic);
    mqtt.unpublish(mqttTopicBuffer);
  }
}
void SomfyShade::unpublish(uint8_t id, const char *topic) {
  if(mqtt.connected()) {
    char mqttTopicBuffer[MQTT_TOPIC_BUF];
    snprintf(mqttTopicBuffer, sizeof(mqttTopicBuffer), "shades/%u/%s", id, topic);
    mqtt.unpublish(mqttTopicBuffer);
  }
}
// Builds "<kind>/<id>/<topic>" when MQTT is connected, else returns false.
static bool mqttTopic(char *buf, size_t n, const char *kind, uint8_t id, const char *topic) {
  if(!mqtt.connected()) return false;
  snprintf(buf, n, "%s/%u/%s", kind, id, topic);
  return true;
}
bool SomfyShade::publish(const char *topic, int8_t val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "shades", this->shadeId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}

bool SomfyShade::publish(const char *topic, const char * val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "shades", this->shadeId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
bool SomfyShade::publish(const char *topic, uint8_t val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "shades", this->shadeId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
bool SomfyShade::publish(const char *topic, uint32_t val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "shades", this->shadeId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
bool SomfyShade::publish(const char *topic, uint16_t val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "shades", this->shadeId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
bool SomfyShade::publish(const char *topic, bool val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "shades", this->shadeId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}

bool SomfyGroup::publish(const char *topic, int8_t val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "groups", this->groupId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
bool SomfyGroup::publish(const char *topic, const char * val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "groups", this->groupId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
bool SomfyGroup::publish(const char *topic, uint8_t val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "groups", this->groupId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
bool SomfyGroup::publish(const char *topic, uint32_t val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "groups", this->groupId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
bool SomfyGroup::publish(const char *topic, uint16_t val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "groups", this->groupId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
bool SomfyGroup::publish(const char *topic, bool val, bool retain) {
  char buf[MQTT_TOPIC_BUF];
  if(!mqttTopic(buf, sizeof(buf), "groups", this->groupId, topic)) return false;
  mqtt.publish(buf, val, retain);
  return true;
}
// Separate from publish() so adds and deletes while connected can refresh the index alone.
// 128 bytes: 32 ids of at most 2 digits with commas and brackets need 98 at worst.
void SomfyShadeController::publishShadeIndex() {
  if(!mqtt.connected()) return;
  char arrIds[128];
  char *w = arrIds;
  *w++ = '[';
  uint32_t mask = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    uint8_t id = this->shades[i].getShadeId();
    if(id == 255) continue;
    if(w > arrIds + 1) *w++ = ',';
    w += sprintf(w, "%u", (unsigned)id);
    if(id >= 1 && id <= SOMFY_MAX_SHADES) mask |= (1UL << (id - 1));
  }
  *w++ = ']';
  *w = 0x00;
  mqtt.publish("shades", arrIds, true);
  // Only reached while connected, so "published" and "existing" match here.
  storeShadeMask(mask);
}
void SomfyShadeController::publishGroupIndex() {
  if(!mqtt.connected()) return;
  char arrIds[128];
  char *w = arrIds;
  *w++ = '[';
  uint16_t mask = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    uint8_t id = this->groups[i].getGroupId();
    if(id == 255) continue;
    if(w > arrIds + 1) *w++ = ',';
    w += sprintf(w, "%u", (unsigned)id);
    if(id >= 1 && id <= SOMFY_MAX_GROUPS) mask |= (1U << (id - 1));
  }
  *w++ = ']';
  *w = 0x00;
  mqtt.publish("groups", arrIds, true);
  storeGroupMask(mask);
}
// Room ids run from 1 to SOMFY_MAX_ROOMS and 0 marks a free slot (255 for devices and groups).
void SomfyShadeController::publishRoomIndex() {
  if(!mqtt.connected()) return;
  char arrIds[128] = "[";
  uint32_t mask = 0;
  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    uint8_t id = this->rooms[i].roomId;
    if(id == 0) continue;
    if(strlen(arrIds) > 1) strcat(arrIds, ",");
    itoa(id, &arrIds[strlen(arrIds)], 10);
    if(id <= SOMFY_MAX_ROOMS) mask |= (1UL << (id - 1));
  }
  strcat(arrIds, "]");
  mqtt.publish("rooms", arrIds, true);
  storeRoomMask(mask);
}
void SomfyShadeController::publish() {
  this->updateGroupFlags();
  // Read the masks before republishing: the publish*Index() calls below overwrite them. Only ids
  // that were published and no longer exist are cleared (e.g. deleted while disconnected).
  uint32_t prevShades = 0;
  uint16_t prevGroups = 0;
  uint32_t prevRooms = 0;
  loadPublishedMasks(prevShades, prevGroups, prevRooms);
  for(uint8_t id = 1; id <= SOMFY_MAX_SHADES; id++) {
    if((prevShades & (1UL << (id - 1))) && !this->getShadeById(id)) SomfyShade::unpublish(id);
  }
  for(uint8_t id = 1; id <= SOMFY_MAX_GROUPS; id++) {
    if((prevGroups & (1U << (id - 1))) && !this->getGroupById(id)) SomfyGroup::unpublish(id);
  }
  for(uint8_t id = 1; id <= SOMFY_MAX_ROOMS; id++) {
    if((prevRooms & (1UL << (id - 1))) && !this->getRoomById(id)) SomfyRoom::unpublish(id);
  }
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    if(this->shades[i].getShadeId() == 255) continue;
    this->shades[i].publish();
  }
  this->publishShadeIndex();
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    if(this->groups[i].getGroupId() == 255) continue;
    this->groups[i].publish();
  }
  this->publishGroupIndex();
  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    if(this->rooms[i].roomId == 0) continue;
    this->rooms[i].publish();
  }
  this->publishRoomIndex();
  this->publishListeners();
  this->publishHomeDisco();
}
void SomfyShadeController::publishHomeDisco() {
  if(!mqtt.connected() || !settings.MQTT.pubDisco) return;
  char topic[128] = "";
  DynamicJsonDocument doc(1536);
  JsonObject obj = doc.to<JsonObject>();
  snprintf(topic, sizeof(topic), "%s/home/0", settings.MQTT.rootTopic);
  obj["~"] = topic;
  mqtt.discoDevice(obj);
  obj["name"] = settings.homeName[0] ? settings.homeName : "Home";
  snprintf(topic, sizeof(topic), "mqtt_%s_home", settings.serverId);
  obj["unique_id"] = topic;
  obj["command_topic"] = "~/direction/set";
  obj["payload_open"] = "-1";
  obj["payload_close"] = "1";
  obj["payload_stop"] = "0";
  obj["enabled_by_default"] = true;
  mqtt.publishEntityDisco("cover", "home", obj);
}

// --- Listened remotes ---
//
// Each press goes to `<root>/listeners/<address>/event`, NOT retained: it is an event, and a late
// subscriber must not see a press. Discovery makes it a Home Assistant `event` entity.
//
// Home Assistant rejects any value missing from the entry's `event_types`. nullptr = command not
// relayed (Sensor, unknown codes).
static const char *listenerEventType(somfy_commands cmd) {
  switch(cmd) {
    case somfy_commands::Up: return "up";
    case somfy_commands::Down: return "down";
    case somfy_commands::My: return "my";
    case somfy_commands::MyUp: return "my_up";
    case somfy_commands::MyDown: return "my_down";
    case somfy_commands::UpDown: return "up_down";
    case somfy_commands::MyUpDown: return "my_up_down";
    case somfy_commands::Prog: return "prog";
    case somfy_commands::SunFlag: return "sun_flag";
    case somfy_commands::Flag: return "flag";
    case somfy_commands::StepUp: return "step_up";
    case somfy_commands::StepDown: return "step_down";
    case somfy_commands::Toggle: return "toggle";
    case somfy_commands::Favorite: return "favorite";
    case somfy_commands::Stop: return "stop";
    default: return nullptr;
  }
}
static const char * const LISTENER_EVENT_TYPES[] = {
  "up", "down", "my", "my_up", "my_down", "up_down", "my_up_down", "prog",
  "sun_flag", "flag", "step_up", "step_down", "toggle", "favorite", "stop"
};
// Addresses whose entry was published, persisted like the masks above (24-bit addresses, so the
// list itself). Only these are cleared, never a sweep: another device on the same broker owns its
// own entries.
static void loadPublishedListeners(uint32_t (&addrs)[SOMFY_MAX_LISTENERS]) {
  memset(addrs, 0x00, sizeof(addrs));
  Preferences pref;  // local instance: see the invariant at the top of ConfigSettings.h
  pref.begin(MQTT_PUB_NAMESPACE, false);
  if(pref.getBytesLength("listeners") == sizeof(addrs)) pref.getBytes("listeners", addrs, sizeof(addrs));
  pref.end();
}
static void storePublishedListeners(const uint32_t (&addrs)[SOMFY_MAX_LISTENERS]) {
  uint32_t prev[SOMFY_MAX_LISTENERS];
  loadPublishedListeners(prev);
  if(memcmp(prev, addrs, sizeof(prev)) == 0) return;
  Preferences pref;  // local instance: see the invariant at the top of ConfigSettings.h
  pref.begin(MQTT_PUB_NAMESPACE, false);
  pref.putBytes("listeners", addrs, sizeof(prev));
  pref.end();
}
// The serverId is in the topic so two devices hearing the same remote do not overwrite each other.
static void listenerDiscoTopic(char *topic, size_t len, uint32_t address) {
  snprintf(topic, len, "%s/event/%s_l%u/config", settings.MQTT.discoTopic, settings.serverId, (unsigned)address);
}
void SomfyShadeController::publishListenerEvent(somfy_listener_t *l, int rssi) {
  if(!mqtt.connected()) return;
  const char *evt = listenerEventType(l->lastCmd);
  if(!evt) return;
  char topic[48];
  char payload[64];
  snprintf(topic, sizeof(topic), "listeners/%u/event", (unsigned)l->address);
  snprintf(payload, sizeof(payload), "{\"event_type\":\"%s\",\"rssi\":%d}", evt, rssi);
  mqtt.publish(topic, payload, false);
}
void SomfyShadeController::publishListenerDisco(somfy_listener_t *l) {
  if(!mqtt.connected() || !settings.MQTT.pubDisco) return;
  char topic[128];
  char buf[96];   // rootTopic (64) + "/listeners/" + address
  DynamicJsonDocument doc(1536);
  JsonObject obj = doc.to<JsonObject>();
  snprintf(buf, sizeof(buf), "%s/listeners/%u", settings.MQTT.rootTopic, (unsigned)l->address);
  obj["~"] = buf;
  mqtt.discoDevice(obj);
  if(l->name[0] != '\0') obj["name"] = l->name;
  else {
    snprintf(buf, sizeof(buf), "Telecommande %u", (unsigned)l->address);
    obj["name"] = buf;
  }
  snprintf(buf, sizeof(buf), "mqtt_%s_listener%u", settings.serverId, (unsigned)l->address);
  obj["unique_id"] = buf;
  obj["state_topic"] = "~/event";
  obj["device_class"] = "button";
  JsonArray types = obj.createNestedArray("event_types");
  for(const char *t : LISTENER_EVENT_TYPES) types.add(t);
  listenerDiscoTopic(topic, sizeof(topic), l->address);
  mqtt.publishDisco(topic, obj, true);
}
void SomfyShadeController::unpublishListenerDisco(uint32_t address) {
  if(!mqtt.connected()) return;
  char topic[128];
  listenerDiscoTopic(topic, sizeof(topic), address);
  mqtt.unpublishDisco(topic);
}
// Called on connect and after each add, rename or removal: clears entries no longer listened,
// (re)publishes the others, then stores the announced list.
void SomfyShadeController::publishListeners() {
  if(!mqtt.connected()) return;
  uint32_t prev[SOMFY_MAX_LISTENERS];
  loadPublishedListeners(prev);
  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) {
    if(prev[i] != 0 && !this->findListener(prev[i])) this->unpublishListenerDisco(prev[i]);
  }
  uint32_t cur[SOMFY_MAX_LISTENERS] = {0};
  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) {
    cur[i] = this->listeners[i].address;
    if(cur[i] != 0) this->publishListenerDisco(&this->listeners[i]);
  }
  storePublishedListeners(cur);
}
