// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <LittleFS.h>
#include <Preferences.h>
#include "ConfigFile.h"
#include "ConfigSettings.h"
#include "Utils.h"
#include "web/WResp.h"
#include "JsonHelpers.h"

// NDJSON backup (fmt 1): one JSON object per line, HTTP API keys, missing key = current value
// kept. The field contract is shared with the online converter (online/js/convertisseur.js): any
// key added here must be added there.
//
// Only `/controller.backup` uses this file; `shades.cfg` stays positional (ConfigFile.cpp).
// ShadeConfigFile::restore() tells the formats apart by the first byte (`{` vs a digit).
//
// Stack: restore runs from loop() on loopTask, whose 8 KB stack is shared with everything else, so
// the line buffer and the JSON document live on the HEAP, allocated once and freed at the end.

#define NDJSON_LINE_BUF 2048
#define NDJSON_DOC_SIZE 3072

extern ConfigSettings settings;
extern ScheduleController schedule;
extern SceneController scenes;

/* ------------------------------------------------------------------ Writing */

// A line that overflowed the buffer would be invalid JSON: it is dropped and reported, the rest
// of the file stays sound.
bool ShadeConfigFile::writeNdjsonLine(JsonFormatter &fmt, char *buff, const char *what) {
  fmt.endObject();
  if(fmt.overflowed()) {
    Serial.printf("[CFG] line %s too long for the NDJSON buffer -- omitted\n", what);
    return false;
  }
  size_t len = strlen(buff);
  if(this->file.write((uint8_t *)buff, len) != len) return false;
  return this->writeChar('\n');
}

bool ShadeConfigFile::backupNdjson(SomfyShadeController *s) {
  char *buff = (char *)malloc(NDJSON_LINE_BUF);
  if(!buff) return false;
  JsonFormatter fmt;
  bool ok = true;
  auto open = [&fmt, buff]() { fmt.begin(buff, NDJSON_LINE_BUF); fmt.beginObject(); };

  open();
  fmt.addElem("rec", "meta");
  fmt.addElem("fmt", (uint8_t)1);
  fmt.addElem("fw", settings.fwVersion.name);
  fmt.addElem("serverId", settings.serverId);
  fmt.addElem("chip", settings.chipModel);
  fmt.addElem("profile", settings.hardwareProfile);
  Timestamp ts;
  fmt.addElem("created", ts.getISOTime());
  ok &= this->writeNdjsonLine(fmt, buff, "meta");

  open();
  fmt.addElem("rec", "settings");
  fmt.addElem("hostname", settings.hostname);
  fmt.addElem("ntpServer", settings.NTP.ntpServer);
  fmt.addElem("posixZone", settings.NTP.posixZone);
  fmt.addElem("accentColor", settings.accentColor);
  fmt.addElem("catColors", settings.catColors);
  fmt.addElem("ssdpBroadcast", settings.ssdpBroadcast);
  fmt.addElem("checkForUpdate", settings.checkForUpdate);
  fmt.addElem("language", settings.language);
  fmt.addElem("headerMobileDisplay", settings.headerMobileDisplay);
  fmt.addElem("showRadioActivity", settings.showRadioActivity);
  fmt.addElem("themeMode", settings.themeMode);
  fmt.addElem("showMovementIndicator", settings.showMovementIndicator);
  fmt.addElem("ledPin", settings.ledPin);
  fmt.addElem("ledActiveLow", settings.ledActiveLow);
  fmt.addElem("ledAddressable", settings.ledAddressable);
  fmt.addElem("ledColorOrder", settings.ledColorOrder);
  fmt.addElem("ledColorActivity", settings.ledColorActivity);
  fmt.addElem("ledRfBlink", settings.ledRfBlink);
  fmt.addElem("dashCompact", settings.dashCompact);
  fmt.addElem("dashOrder", settings.dashOrder);
  fmt.addElem("sidebarMode", settings.sidebarMode);
  fmt.addElem("dashLayout", settings.dashLayout);
  fmt.addElem("dashHideS", settings.dashHideS);
  fmt.addElem("dashHideG", (uint32_t)settings.dashHideG);
  fmt.addElem("homeName", settings.homeName);
  fmt.addElem("geoLat", settings.geoLat);
  fmt.addElem("geoLon", settings.geoLon);
  fmt.addElem("arMode", settings.arMode);
  fmt.addElem("arHour", settings.arHour);
  fmt.addElem("arMinute", settings.arMinute);
  fmt.addElem("arDays", settings.arDays);
  fmt.addElem("arHeapKb", settings.arHeapKb);
  ok &= this->writeNdjsonLine(fmt, buff, "settings");

  open();
  fmt.addElem("rec", "net");
  fmt.addElem("connType", static_cast<uint8_t>(settings.connType));
  fmt.addElem("dhcp", settings.IP.dhcp);
  fmt.addElem("ip", settings.IP.ip.toString().c_str());
  fmt.addElem("gateway", settings.IP.gateway.toString().c_str());
  fmt.addElem("subnet", settings.IP.subnet.toString().c_str());
  fmt.addElem("dns1", settings.IP.dns1.toString().c_str());
  fmt.addElem("dns2", settings.IP.dns2.toString().c_str());
  fmt.addElem("ethBoardType", settings.Ethernet.boardType);
  fmt.addElem("ethPhyType", settings.Ethernet.phyType);
  fmt.addElem("ethCLKMode", settings.Ethernet.CLKMode);
  fmt.addElem("ethPhyAddress", settings.Ethernet.phyAddress);
  fmt.addElem("ethPWRPin", settings.Ethernet.PWRPin);
  fmt.addElem("ethMDCPin", settings.Ethernet.MDCPin);
  fmt.addElem("ethMDIOPin", settings.Ethernet.MDIOPin);
  ok &= this->writeNdjsonLine(fmt, buff, "net");

  // Broker username and password are never backed up.
  open();
  fmt.addElem("rec", "mqtt");
  fmt.addElem("enabled", settings.MQTT.enabled);
  fmt.addElem("hostname", settings.MQTT.hostname);
  fmt.addElem("port", (uint32_t)settings.MQTT.port);
  fmt.addElem("pubDisco", settings.MQTT.pubDisco);
  fmt.addElem("rootTopic", settings.MQTT.rootTopic);
  fmt.addElem("discoTopic", settings.MQTT.discoTopic);
  fmt.addElem("clientId", settings.MQTT.clientId);
  ok &= this->writeNdjsonLine(fmt, buff, "mqtt");

  transceiver_config_t &cfg = s->transceiver.config;
  open();
  fmt.addElem("rec", "radio");
  fmt.addElem("enabled", cfg.enabled);
  fmt.addElem("proto", static_cast<uint8_t>(cfg.proto));
  fmt.addElem("type", cfg.type);
  fmt.addElem("radioBoardType", cfg.radioBoardType);
  fmt.addElem("SCKPin", cfg.SCKPin);
  fmt.addElem("CSNPin", cfg.CSNPin);
  fmt.addElem("MOSIPin", cfg.MOSIPin);
  fmt.addElem("MISOPin", cfg.MISOPin);
  fmt.addElem("TXPin", cfg.TXPin);
  fmt.addElem("RXPin", cfg.RXPin);
  fmt.addElem("frequency", cfg.frequency);
  fmt.addElem("rxFrequency", cfg.rxFrequency);
  fmt.addElem("rxBandwidth", cfg.rxBandwidth);
  fmt.addElem("txPower", cfg.txPower);
  fmt.addElem("txGap", static_cast<uint32_t>(cfg.txGap));
  ok &= this->writeNdjsonLine(fmt, buff, "radio");

  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    SomfyRoom *room = &s->rooms[i];
    if(room->roomId == 0) continue;
    open();
    fmt.addElem("rec", "room");
    fmt.addElem("roomId", room->roomId);
    fmt.addElem("name", room->name);
    fmt.addElem("sortOrder", room->sortOrder);
    ok &= this->writeNdjsonLine(fmt, buff, "room");
  }

  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade *shade = &s->shades[i];
    if(shade->getShadeId() == 255) continue;
    open();
    fmt.addElem("rec", "shade");
    fmt.addElem("shadeId", shade->getShadeId());
    fmt.addElem("paired", shade->paired);
    fmt.addElem("shadeType", static_cast<uint8_t>(shade->shadeType));
    fmt.addElem("remoteAddress", (uint32_t)shade->getRemoteAddress());
    fmt.addElem("name", shade->name);
    fmt.addElem("tiltType", static_cast<uint8_t>(shade->tiltType));
    fmt.addElem("proto", static_cast<uint8_t>(shade->proto));
    fmt.addElem("bitLength", shade->bitLength);
    fmt.addElem("upTime", (uint32_t)shade->upTime);
    fmt.addElem("downTime", (uint32_t)shade->downTime);
    fmt.addElem("tiltTimeUp", (uint32_t)shade->tiltTimeUp);
    fmt.addElem("tiltTimeDown", (uint32_t)shade->tiltTimeDown);
    fmt.addElem("tiltDeadTime", (uint32_t)shade->tiltDeadTime);
    fmt.addElem("tiltSteps", shade->tiltSteps);
    fmt.addElem("tiltExtraSteps", shade->tiltExtraSteps);
    fmt.addElem("stepSize", (uint32_t)shade->stepSize);
    fmt.addElem("flags", shade->flags);
    // RAW positions, no transformPosition(): flipPosition is already in the line, applying it here
    // would flip twice.
    fmt.addElem("myPos", shade->myPos);
    fmt.addElem("myTiltPos", shade->myTiltPos);
    fmt.addElem("currentPos", shade->currentPos);
    fmt.addElem("currentTiltPos", shade->currentTiltPos);
    fmt.addElem("flipCommands", shade->flipCommands);
    fmt.addElem("flipPosition", shade->flipPosition);
    fmt.addElem("repeats", shade->repeats);
    fmt.addElem("sortOrder", shade->sortOrder);
    fmt.addElem("gpioUp", shade->gpioUp);
    fmt.addElem("gpioDown", shade->gpioDown);
    fmt.addElem("gpioMy", shade->gpioMy);
    fmt.addElem("gpioFlags", shade->gpioFlags);
    fmt.addElem("roomId", shade->roomId);
    fmt.addElem("ledFeedback", shade->ledFeedback);
    fmt.addElem("tiltFirstOnOpen", shade->tiltFirstOnOpen);
    fmt.addElem("tiltFirstOnClose", shade->tiltFirstOnClose);
    fmt.addElem("slackUp", (uint32_t)shade->slackUp);
    fmt.addElem("slackDown", (uint32_t)shade->slackDown);
    fmt.addElem("upMidTime", (uint32_t)shade->upMidTime);
    fmt.addElem("downMidTime", (uint32_t)shade->downMidTime);
    fmt.addElem("outputMode", static_cast<uint8_t>(shade->outputMode));
    fmt.addElem("pulseTime", (uint32_t)shade->pulseTime);
    fmt.addElem("stateVocab", static_cast<uint8_t>(shade->stateVocab));
    fmt.addElem("setupSteps", shade->setupSteps);
    fmt.addElem("lastRollingCode", (uint32_t)shade->lastRollingCode);
    if(shade->remoteModel[0]) fmt.addElem("remoteModel", shade->remoteModel);
    fmt.beginArray("linkedRemotes");
    for(uint8_t j = 0; j < SOMFY_MAX_LINKED_REMOTES; j++) {
      uint32_t addr = shade->linkedRemotes[j].getRemoteAddress();
      if(addr != 0) fmt.addElem(addr);
    }
    fmt.endArray();
    fmt.beginArray("favPos");
    for(uint8_t j = 0; j < SOMFY_MAX_FAVS; j++) if(shade->favPos[j] <= 100) fmt.addElem(shade->favPos[j]);
    fmt.endArray();
    fmt.beginArray("favTilt");
    for(uint8_t j = 0; j < SOMFY_MAX_FAVS; j++) if(shade->favTilt[j] <= 100) fmt.addElem(shade->favTilt[j]);
    fmt.endArray();
    ok &= this->writeNdjsonLine(fmt, buff, "shade");
  }

  for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) {
    SomfyGroup *group = &s->groups[i];
    if(group->getGroupId() == 255) continue;
    open();
    fmt.addElem("rec", "group");
    fmt.addElem("groupId", group->getGroupId());
    fmt.addElem("groupType", static_cast<uint8_t>(group->groupType));
    if(group->pairedShades) fmt.addElem("pairedShades", group->pairedShades);
    fmt.addElem("remoteAddress", (uint32_t)group->getRemoteAddress());
    fmt.addElem("name", group->name);
    fmt.addElem("proto", static_cast<uint8_t>(group->proto));
    fmt.addElem("bitLength", group->bitLength);
    fmt.addElem("repeats", group->repeats);
    fmt.addElem("sortOrder", group->sortOrder);
    fmt.addElem("flipCommands", group->flipCommands);
    fmt.addElem("roomId", group->roomId);
    fmt.addElem("ledFeedback", group->ledFeedback);
    fmt.addElem("lastRollingCode", (uint32_t)group->lastRollingCode);
    if(group->remoteModel[0]) fmt.addElem("remoteModel", group->remoteModel);
    fmt.beginArray("linkedShades");
    for(uint8_t j = 0; j < SOMFY_MAX_GROUPED_SHADES; j++) {
      uint8_t id = group->linkedShades[j];
      if(id > 0 && id < 255) fmt.addElem(id);
    }
    fmt.endArray();
    ok &= this->writeNdjsonLine(fmt, buff, "group");
  }

  for(uint8_t i = 0; i < SOMFY_MAX_REMOTE_NAMES; i++) {
    somfy_remote_name_t *r = &s->remoteNames[i];
    if(r->address == 0 || !r->name[0] || !s->isLinkedRemote(r->address)) continue;
    open();
    fmt.addElem("rec", "remoteName");
    fmt.addElem("address", (uint32_t)r->address);
    fmt.addElem("name", r->name);
    ok &= this->writeNdjsonLine(fmt, buff, "remoteName");
  }

  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(s->repeaters[i] == 0) continue;
    open();
    fmt.addElem("rec", "repeater");
    fmt.addElem("address", (uint32_t)s->repeaters[i]);
    if(s->repeaterNames[i][0]) fmt.addElem("name", s->repeaterNames[i]);
    ok &= this->writeNdjsonLine(fmt, buff, "repeater");
  }

  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) {
    somfy_listener_t *l = &s->listeners[i];
    if(l->address == 0) continue;
    open();
    fmt.addElem("rec", "listener");
    fmt.addElem("address", (uint32_t)l->address);
    fmt.addElem("name", l->name);
    ok &= this->writeNdjsonLine(fmt, buff, "listener");
  }

  schedule.lock();
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) {
    ScheduleRule *rule = &schedule.schedules[i];
    if(rule->getId() == 255) continue;
    open();
    fmt.addElem("rec", "schedule");
    fmt.addElem("scheduleId", rule->getId());
    fmt.addElem("name", rule->name);
    fmt.addElem("dayMask", rule->dayMask);
    fmt.addElem("hour", rule->hour);
    fmt.addElem("minute", rule->minute);
    fmt.addElem("targetType", static_cast<uint8_t>(rule->targetType));
    fmt.addElem("targetId", rule->targetId);
    fmt.addElem("targetPos", rule->targetPos);
    fmt.addElem("targetTilt", rule->targetTilt);
    fmt.addElem("enabled", rule->enabled);
    fmt.addElem("retries", rule->retries);
    fmt.addElem("positionMode", static_cast<uint8_t>(rule->positionMode));
    fmt.addElem("timeRef", static_cast<uint8_t>(rule->timeRef));
    fmt.addElem("sunOffset", (int32_t)rule->sunOffset);
    ok &= this->writeNdjsonLine(fmt, buff, "schedule");
  }
  schedule.unlock();

  scenes.lock();
  for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) {
    SomfyScene *scene = &scenes.scenes[i];
    if(scene->getId() == 255) continue;
    open();
    fmt.addElem("rec", "scene");
    scene->toJSON(fmt);
    ok &= this->writeNdjsonLine(fmt, buff, "scene");
  }
  scenes.unlock();

  free(buff);
  return ok;
}

/* ------------------------------------------------------------------ Reading */

// shade/group/room/schedule lines set fields DIRECTLY, like the positional readers: the model's
// fromJSON(JsonObject&) speaks the API dialect (cross-checks against the live model, resets times
// on a type change, linkedAddresses/hasTilt keys), while a restore must reproduce the saved state.
// settings/net/mqtt/radio lines reuse the settings' fromJSON, whose keys and bounds match the
// contract.

static void ndjsonApplyShade(JsonObject &obj, SomfyShade *shade) {
  uint8_t shadeId = obj["shadeId"] | (uint8_t)255;
  jget(obj, "paired", shade->paired);
  if(obj.containsKey("shadeType")) shade->shadeType = toShadeType(obj["shadeType"].as<uint8_t>());
  if(obj.containsKey("remoteAddress")) shade->setRemoteAddress(obj["remoteAddress"].as<uint32_t>());
  if(obj.containsKey("name")) strlcpyUtf8(shade->name, obj["name"] | "", sizeof(shade->name));
  if(obj.containsKey("tiltType")) shade->tiltType = toTiltType(obj["tiltType"].as<uint8_t>());
  if(obj.containsKey("proto")) shade->proto = toRadioProto(obj["proto"].as<uint8_t>());
  if(obj.containsKey("bitLength")) {
    // The file is editable text: same values as the API only (0 = inherit from the transceiver),
    // any other would make sendFrame() read past its frame buffer.
    uint8_t bl = obj["bitLength"].as<uint8_t>();
    if(bl == 0 || bl == 56 || bl == 80) shade->bitLength = bl;
  }
  jget(obj, "upTime", shade->upTime);
  jget(obj, "downTime", shade->downTime);
  jget(obj, "tiltTimeUp", shade->tiltTimeUp);
  jget(obj, "tiltTimeDown", shade->tiltTimeDown);
  if(obj.containsKey("tiltDeadTime")) {
    uint32_t v = obj["tiltDeadTime"];
    shade->tiltDeadTime = (uint16_t)min(v, (uint32_t)TILT_DEAD_MAX_MS);
  }
  if(obj.containsKey("tiltSteps") || obj.containsKey("tiltExtraSteps"))
    shade->setTiltSteps(obj["tiltSteps"] | (int32_t)shade->tiltSteps, obj["tiltExtraSteps"] | (int32_t)shade->tiltExtraSteps);
  jget(obj, "stepSize", shade->stepSize);
  jget(obj, "flags", shade->flags);
  // Positions computed in LOCALS and stored at the very end: async_tcp writes the model without
  // a lock while loopTask reads and adjusts it (checkMovement). Writing currentPos here and target
  // much later (the NVS reconcile takes milliseconds) lets loopTask snap the position to the
  // slot's OLD target.
  float myPos = obj.containsKey("myPos") ? obj["myPos"].as<float>() : shade->myPos;
  float myTiltPos = obj.containsKey("myTiltPos") ? obj["myTiltPos"].as<float>() : shade->myTiltPos;
  float curPos = obj.containsKey("currentPos") ? obj["currentPos"].as<float>() : shade->currentPos;
  float curTiltPos = obj.containsKey("currentTiltPos") ? obj["currentTiltPos"].as<float>() : shade->currentTiltPos;
  jget(obj, "flipCommands", shade->flipCommands);
  jget(obj, "flipPosition", shade->flipPosition);
  if(obj.containsKey("repeats")) shade->repeats = max(obj["repeats"].as<uint8_t>(), (uint8_t)1);
  shade->sortOrder = obj["sortOrder"] | (uint8_t)(shadeId - 1);
  jget(obj, "gpioUp", shade->gpioUp);
  jget(obj, "gpioDown", shade->gpioDown);
  jget(obj, "gpioMy", shade->gpioMy);
  jget(obj, "gpioFlags", shade->gpioFlags);
  jget(obj, "roomId", shade->roomId);
  jget(obj, "ledFeedback", shade->ledFeedback);
  jget(obj, "tiltFirstOnOpen", shade->tiltFirstOnOpen);
  jget(obj, "tiltFirstOnClose", shade->tiltFirstOnClose);
  jget(obj, "slackUp", shade->slackUp);
  jget(obj, "slackDown", shade->slackDown);
  jget(obj, "upMidTime", shade->upMidTime);
  jget(obj, "downMidTime", shade->downMidTime);
  if(obj.containsKey("outputMode")) {
    uint8_t v = obj["outputMode"];
    shade->outputMode = (v == static_cast<uint8_t>(switch_output_t::pulse)) ? switch_output_t::pulse : switch_output_t::latching;
  }
  if(obj.containsKey("pulseTime")) {
    uint32_t v = obj["pulseTime"];
    shade->pulseTime = (uint16_t)constrain(v, SWITCH_PULSE_MIN_MS, SWITCH_PULSE_MAX_MS);
  }
  if(obj.containsKey("stateVocab")) {
    uint8_t v = obj["stateVocab"];
    shade->stateVocab = (v <= static_cast<uint8_t>(switch_vocab_t::activeIdle)) ? static_cast<switch_vocab_t>(v) : switch_vocab_t::onOff;
  }
  jget(obj, "setupSteps", shade->setupSteps);
  if(obj.containsKey("remoteModel")) shade->setRemoteModel(obj["remoteModel"] | "");
  if(obj.containsKey("favPos")) SomfyShade::setFavorites(shade->favPos, obj["favPos"].as<JsonArray>());
  if(obj.containsKey("favTilt")) SomfyShade::setFavorites(shade->favTilt, obj["favTilt"].as<JsonArray>());
  if(obj.containsKey("linkedRemotes")) {
    for(uint8_t j = 0; j < SOMFY_MAX_LINKED_REMOTES; j++) shade->linkedRemotes[j] = SomfyLinkedRemote();
    JsonArray arr = obj["linkedRemotes"];
    uint8_t j = 0;
    for(JsonVariant v : arr) {
      if(j >= SOMFY_MAX_LINKED_REMOTES) break;
      // Bare number (backup contract) or {remoteAddress} object (API dialect): hand-edited files
      // contain both.
      uint32_t addr = v.is<JsonObject>() ? v["remoteAddress"].as<uint32_t>() : v.as<uint32_t>();
      if(addr != 0) shade->linkedRemotes[j++].setRemoteAddress(addr);
    }
  }
  jget(obj, "lastRollingCode", shade->lastRollingCode);
  if(shade->getRemoteAddress() != 0) {
    Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
    pref.begin("ShadeCodes");
    shade->lastRollingCode = ShadeConfigFile::reconcileRollingCode(pref, shade->getRemotePrefId(), shade->lastRollingCode);
    pref.end();
  }
  // Same normalisation as the positional reader (tilt/type consistency, bounds), then the model
  // write, target BEFORE position: if loopTask adjusts in between, it uses the restored target.
  if(myPos > 100 || myPos < 0) myPos = -1;
  if(myTiltPos > 100 || myTiltPos < 0) myTiltPos = -1;
  curPos = cfgClampPos(curPos);
  curTiltPos = cfgClampPos(curTiltPos);
  if(shade->tiltType == tilt_types::none || shade->shadeType != shade_types::blind) {
    myTiltPos = -1;
    curTiltPos = 0;
    shade->tiltType = tilt_types::none;
  }
  if(shade->tiltType == tilt_types::tiltonly) myPos = curPos = 100.0f;
  shade->myPos = myPos;
  shade->myTiltPos = myTiltPos;
  shade->tiltTarget = floor(curTiltPos);
  shade->currentTiltPos = curTiltPos;
  shade->target = floor(curPos);
  shade->currentPos = curPos;
  shade->applyGpioModes();
  // Id LAST: loopTask skips a slot at 255, so it never sees a half-filled device.
  shade->setShadeId(shadeId);
}

static void ndjsonApplyGroup(JsonObject &obj, SomfyGroup *group) {
  group->setGroupId(obj["groupId"] | (uint8_t)255);
  if(obj.containsKey("groupType")) group->groupType = toGroupType(obj["groupType"].as<uint8_t>());
  if(obj.containsKey("remoteAddress")) group->setRemoteAddress(obj["remoteAddress"].as<uint32_t>());
  if(obj.containsKey("name")) strlcpyUtf8(group->name, obj["name"] | "", sizeof(group->name));
  if(obj.containsKey("proto")) group->proto = toRadioProto(obj["proto"].as<uint8_t>());
  if(obj.containsKey("bitLength")) {
    uint8_t bl = obj["bitLength"].as<uint8_t>();
    if(bl == 0 || bl == 56 || bl == 80) group->bitLength = bl;
  }
  if(obj.containsKey("repeats")) group->repeats = max(obj["repeats"].as<uint8_t>(), (uint8_t)1);
  group->sortOrder = obj["sortOrder"] | (uint8_t)(group->getGroupId() - 1);
  jget(obj, "flipCommands", group->flipCommands);
  jget(obj, "roomId", group->roomId);
  jget(obj, "ledFeedback", group->ledFeedback);
  if(obj.containsKey("remoteModel")) group->setRemoteModel(obj["remoteModel"] | "");
  if(obj.containsKey("linkedShades")) {
    memset(group->linkedShades, 0x00, sizeof(group->linkedShades));
    JsonArray arr = obj["linkedShades"];
    uint8_t j = 0;
    for(JsonVariant v : arr) {
      if(j >= SOMFY_MAX_GROUPED_SHADES) break;
      uint8_t id = v.is<JsonObject>() ? v["shadeId"].as<uint8_t>() : v.as<uint8_t>();
      if(id > 0 && id < 255) group->linkedShades[j++] = id;
    }
  }
  jget(obj, "pairedShades", group->pairedShades);
  jget(obj, "lastRollingCode", group->lastRollingCode);
  if(group->getRemoteAddress() != 0) {
    Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
    pref.begin("ShadeCodes");
    group->lastRollingCode = ShadeConfigFile::reconcileRollingCode(pref, group->getRemotePrefId(), group->lastRollingCode);
    pref.end();
  }
  group->compressLinkedShadeIds();
}

static void ndjsonApplySchedule(JsonObject &obj, ScheduleRule *rule) {
  rule->setId(obj["scheduleId"] | (uint8_t)255);
  if(obj.containsKey("name")) strlcpyUtf8(rule->name, obj["name"] | "", sizeof(rule->name));
  jget(obj, "dayMask", rule->dayMask);
  jget(obj, "hour", rule->hour);
  jget(obj, "minute", rule->minute);
  // NUMERIC values, like the positional block: ScheduleRule::fromJSON speaks the API dialect
  // ("shade"/"group", "my"/"tiltonly"), not the backup's.
  if(obj.containsKey("targetType")) rule->targetType = static_cast<schedule_target_t>(obj["targetType"].as<uint8_t>());
  jget(obj, "targetId", rule->targetId);
  jget(obj, "targetPos", rule->targetPos);
  jget(obj, "targetTilt", rule->targetTilt);
  jget(obj, "enabled", rule->enabled);
  jget(obj, "retries", rule->retries);
  if(obj.containsKey("positionMode")) rule->positionMode = static_cast<schedule_position_mode_t>(obj["positionMode"].as<uint8_t>());
  if(obj.containsKey("timeRef")) rule->timeRef = static_cast<schedule_time_ref_t>(obj["timeRef"].as<uint8_t>());
  jget(obj, "sunOffset", rule->sunOffset);
  rule->sanitize();
}

static void ndjsonApplySettings(JsonObject &obj) {
  // Same bounds as the positional reader: ConfigSettings::fromJSON does not validate these (that
  // happens upstream in /setgeneral), and the file is editable.
  if(obj.containsKey("ledPin")) {
    int8_t pin = obj["ledPin"].as<int8_t>();
    if(pin < -1 || pin > 48) obj["ledPin"] = -1;
  }
  if(obj.containsKey("ledColorOrder") && obj["ledColorOrder"].as<uint8_t>() > 1) obj["ledColorOrder"] = 0;
  if(obj.containsKey("ledColorActivity")) {
    const char *c = obj["ledColorActivity"] | "";
    bool hex = c[0] == '#' && strlen(c) == 7;
    for(uint8_t i = 1; hex && i <= 6; i++) hex = isxdigit((unsigned char)c[i]);
    if(!hex) obj.remove("ledColorActivity");
  }
  settings.fromJSON(obj);
  settings.NTP.fromJSON(obj);
}

static bool sameChipFamily(const char *a, const char *b) {
  auto fam = [](const char *c) { return strcmp(c, "wrover") == 0 ? "" : c; };
  return strcmp(fam(a), fam(b)) == 0;
}

bool ShadeConfigFile::restoreNdjson(SomfyShadeController *s, restore_options_t &opts) {
  char *line = (char *)malloc(NDJSON_LINE_BUF);
  if(!line) return false;
  DynamicJsonDocument *doc = new DynamicJsonDocument(NDJSON_DOC_SIZE);
  if(!doc || doc->capacity() == 0) { free(line); delete doc; return false; }

  bool metaSeen = false, failed = false, otherChip = false;
  char metaServerId[10] = "";
  uint8_t roomIdx = 0, shadeIdx = 0, groupIdx = 0, schedIdx = 0, sceneIdx = 0;

  // The file is authoritative for optional collections: an NDJSON backup describes the full
  // state, so no lines means "none", not "unknown".
  if(opts.repeaters) {
    memset(s->repeaters, 0x00, sizeof(uint32_t) * SOMFY_MAX_REPEATERS);
    memset(s->repeaterNames, 0x00, sizeof(s->repeaterNames));
  }
  if(opts.listeners) {
    for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) s->listeners[i] = somfy_listener_t();
  }
  if(opts.shades) {
    for(uint8_t i = 0; i < SOMFY_MAX_REMOTE_NAMES; i++) s->remoteNames[i] = somfy_remote_name_t();
  }
  if(opts.shades) {
    schedule.lock();
    for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++) schedule.schedules[i].clear();
    schedule.unlock();
    scenes.lock();
    for(uint8_t i = 0; i < SOMFY_MAX_SCENES; i++) scenes.scenes[i].clear();
    scenes.unlock();
  }

  while(this->file.available()) {
    size_t n = this->file.readBytesUntil('\n', line, NDJSON_LINE_BUF - 1);
    line[n] = '\0';
    if(n == 0) continue;
    if(n == NDJSON_LINE_BUF - 1) {
      // A full buffer stops before the end of line: a line of exactly this length ends here.
      int next = this->file.peek();
      if(next == '\n') this->file.read();
      else if(next >= 0) {
        // Longer than the buffer: truncated it would be invalid JSON, so drop it and resync on the
        // end of line.
        Serial.println("[CFG] NDJSON line longer than the buffer -- skipped");
        this->seekChar(CFG_REC_END);
        continue;
      }
    }
    DeserializationError err = deserializeJson(*doc, line, n);
    if(err) {
      if(!metaSeen) { failed = true; break; }   // unreadable first line = file refused
      Serial.printf("[CFG] unreadable NDJSON line (%s) -- skipped\n", err.c_str());
      continue;
    }
    JsonObject obj = doc->as<JsonObject>();
    const char *rec = obj["rec"] | "";
    if(!metaSeen) {
      // The only hard format check: the first line is a readable meta record.
      if(strcmp(rec, "meta") != 0) { failed = true; break; }
      strlcpy(metaServerId, obj["serverId"] | "", sizeof(metaServerId));
      otherChip = obj.containsKey("chip") && !sameChipFamily(obj["chip"] | "", settings.chipModel);
      metaSeen = true;
      // Listeners, read after the devices, are checked against the restored content only.
      if(opts.shades) {
        for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) s->shades[i].clear();
        for(uint8_t i = 0; i < SOMFY_MAX_GROUPS; i++) s->groups[i].clear();
      }
      continue;
    }
    if(strcmp(rec, "settings") == 0) {
      if(opts.settings) ndjsonApplySettings(obj);
    }
    else if(strcmp(rec, "net") == 0) {
      if(opts.network) {
        if(obj.containsKey("connType") && obj["connType"].as<uint8_t>() <= static_cast<uint8_t>(conn_types_t::ap)) settings.connType = static_cast<conn_types_t>(obj["connType"].as<uint8_t>());
        settings.IP.fromJSON(obj);
        // As in the positional reader: Ethernet settings are only restored on the original
        // device -- another board's PHY pins would kill the network.
        if(strncmp(settings.serverId, metaServerId, sizeof(settings.serverId)) == 0) {
          jget(obj, "ethBoardType", settings.Ethernet.boardType);
          jget(obj, "ethPhyType", settings.Ethernet.phyType);
          jget(obj, "ethCLKMode", settings.Ethernet.CLKMode);
          jget(obj, "ethPhyAddress", settings.Ethernet.phyAddress);
          jget(obj, "ethPWRPin", settings.Ethernet.PWRPin);
          jget(obj, "ethMDCPin", settings.Ethernet.MDCPin);
          jget(obj, "ethMDIOPin", settings.Ethernet.MDIOPin);
        }
      }
    }
    else if(strcmp(rec, "mqtt") == 0) {
      if(opts.mqtt) settings.MQTT.fromJSON(obj);
    }
    else if(strcmp(rec, "radio") == 0) {
      if(opts.transceiver) {
        if(otherChip) {
          for(const char *k : {"CSNPin", "MISOPin", "MOSIPin", "RXPin", "SCKPin", "TXPin", "radioBoardType"}) obj.remove(k);
          Serial.println("[CFG] backup from another chip: radio pins and board kept");
        }
        s->transceiver.config.fromJSON(obj);
      }
    }
    else if(strcmp(rec, "room") == 0) {
      if(opts.shades && roomIdx < SOMFY_MAX_ROOMS) {
        SomfyRoom *room = &s->rooms[roomIdx];
        room->roomId = obj["roomId"] | (uint8_t)0;
        if(room->roomId == 0) continue;
        strlcpyUtf8(room->name, obj["name"] | "", sizeof(room->name));
        room->sortOrder = obj["sortOrder"] | (uint8_t)(room->roomId - 1);
        roomIdx++;
      }
    }
    else if(strcmp(rec, "shade") == 0) {
      if(opts.shades && shadeIdx < SOMFY_MAX_SHADES) {
        SomfyShade *shade = &s->shades[shadeIdx];
        ndjsonApplyShade(obj, shade);
        if(shade->getShadeId() == 255) shade->clear();
        else shadeIdx++;
      }
    }
    else if(strcmp(rec, "group") == 0) {
      if(opts.shades && groupIdx < SOMFY_MAX_GROUPS) {
        SomfyGroup *group = &s->groups[groupIdx];
        ndjsonApplyGroup(obj, group);
        if(group->getGroupId() == 255) group->clear();
        else groupIdx++;
      }
    }
    else if(strcmp(rec, "remoteName") == 0) {
      if(opts.shades) s->renameRemote(obj["address"] | (uint32_t)0, obj["name"] | "");
    }
    else if(strcmp(rec, "repeater") == 0) {
      if(opts.repeaters) {
        uint32_t addr = obj["address"] | (uint32_t)0;
        if(addr != 0 && !s->findListener(addr)) {
          s->linkRepeater(addr);
          if(obj.containsKey("name")) s->renameRepeater(addr, obj["name"] | "");
        }
      }
    }
    else if(strcmp(rec, "listener") == 0) {
      if(opts.listeners) {
        uint32_t addr = obj["address"] | (uint32_t)0;
        if(addr != 0) s->linkListener(addr, obj["name"] | "");
      }
    }
    else if(strcmp(rec, "schedule") == 0) {
      if(opts.shades && schedIdx < SOMFY_MAX_SCHEDULES) {
        schedule.lock();
        ScheduleRule *rule = &schedule.schedules[schedIdx];
        ndjsonApplySchedule(obj, rule);
        if(rule->getId() == 255) rule->clear();
        else schedIdx++;
        schedule.unlock();
      }
    }
    else if(strcmp(rec, "scene") == 0) {
      uint8_t id = obj["id"] | (uint8_t)255;
      if(opts.shades && sceneIdx < SOMFY_MAX_SCENES && id != 0 && id != 255) {
        scenes.lock();
        SomfyScene *scene = &scenes.scenes[sceneIdx];
        scene->setId(id);
        int8_t rc = scene->fromJSON(obj);
        if(rc != 0) {
          Serial.printf("[CFG] scene %u rejected (code %d) -- skipped\n", id, rc);
          scene->clear();
        }
        else sceneIdx++;
        scenes.unlock();
      }
    }
    // Unknown `rec`: silently ignored, this rule replaces version checks.
  }

  if(failed) {
    Serial.println("[CFG] NDJSON backup has no readable meta line -- restore refused");
    free(line);
    delete doc;
    return false;
  }

  // Slots beyond the file content are cleared, as in restoreFile().
  if(opts.shades) {
    while(roomIdx < SOMFY_MAX_ROOMS) s->rooms[roomIdx++].clear();
    while(shadeIdx < SOMFY_MAX_SHADES) s->shades[shadeIdx++].clear();
    while(groupIdx < SOMFY_MAX_GROUPS) s->groups[groupIdx++].clear();
    s->commit();
    schedule.isDirty = true;
    schedule.commit();
    scenes.isDirty = true;
    scenes.commit();
  }
  if(opts.listeners || opts.repeaters) s->isDirty = true;
  if(opts.transceiver) s->transceiver.save();
  if(opts.settings || opts.network) settings.save();
  if(opts.settings) settings.NTP.save();
  if(opts.network) {
    settings.IP.save();
    settings.WIFI.save();
    settings.Ethernet.save();
  }
  if(opts.mqtt) settings.MQTT.save();
  free(line);
  delete doc;
  return true;
}
