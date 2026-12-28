// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <ArduinoJson.h>
#include "ConfigSettings.h"
#include "Utils.h"   // isUsableOutputPin()
#include "Somfy.h"
#include "../JsonHelpers.h"

// JSON serialization of the domain model for the REST API and sockets: validateJSON/fromJSON for
// requests, toJSON*/toJSONRef for responses. The transceiver's own serialization lives in
// SomfyRadioDriver.cpp, next to its hardware config.

extern SomfyShadeController somfy;
extern ConfigSettings settings;

int8_t SomfyShade::validateJSON(JsonObject &obj) {
  int8_t ret = 0;
  shade_types type = this->shadeType;
  // Radio address uniqueness: processFrame() broadcasts each frame to ALL devices and each acts as
  // soon as the address matches. A duplicate makes both answer the same command, and
  // Toggle/Stop/drycontact2 set p_target() without the `!internal` guard -- a ghost relay.
  if(obj.containsKey("remoteAddress")) {
    uint32_t addr = obj["remoteAddress"].as<uint32_t>();
    // 24 bits on air (encodeFrame masks): 0x1123456 would pass the uniqueness check and send 0x123456.
    if(addr == 0 || addr > 0xFFFFFF) return -15;
    if(somfy.isRemoteAddressInUse(addr, this->getShadeId(), 255)) ret = -14;
  }
  if(ret != 0) return ret;
  if(obj.containsKey("shadeType")) {
    if(obj["shadeType"].is<const char *>()) {
      if(strncmp(obj["shadeType"].as<const char *>(), "roller", 7) == 0)
        type = shade_types::roller;
      else if(strncmp(obj["shadeType"].as<const char *>(), "ldrapery", 9) == 0)
        type = shade_types::ldrapery;
      else if(strncmp(obj["shadeType"].as<const char *>(), "rdrapery", 9) == 0)
        type = shade_types::rdrapery;
      else if(strncmp(obj["shadeType"].as<const char *>(), "cdrapery", 9) == 0)
        type = shade_types::cdrapery;
      else if(strncmp(obj["shadeType"].as<const char *>(), "garage1", 7) == 0)
        type = shade_types::garage1;
      else if(strncmp(obj["shadeType"].as<const char *>(), "garage3", 7) == 0)
        type = shade_types::garage3;
      else if(strncmp(obj["shadeType"].as<const char *>(), "blind", 5) == 0)
        type = shade_types::blind;
      else if(strncmp(obj["shadeType"].as<const char *>(), "awning", 7) == 0)
        type = shade_types::awning;
      else if(strncmp(obj["shadeType"].as<const char *>(), "shutter", 8) == 0)
        type = shade_types::shutter;
      else if(strncmp(obj["shadeType"].as<const char *>(), "drycontact2", 12) == 0)
        type = shade_types::drycontact2;
      else if(strncmp(obj["shadeType"].as<const char *>(), "drycontact", 11) == 0)
        type = shade_types::drycontact;
    }
    else {
      type = toShadeType(obj["shadeType"].as<uint8_t>());
    }
  }
  {
    // The EFFECTIVE proto after the request, key present or not: a /saveShade changing only gpioUp
    // on a device already in relay mode must still be checked.
    radio_proto proto = obj.containsKey("proto") ? toRadioProto(obj["proto"].as<uint8_t>()) : this->proto;
    if(proto == radio_proto::GP_Relay || proto == radio_proto::GP_Remote) {
      // Check to see if we are using the up and or down
      // GPIOs anywhere else.
      uint8_t upPin = obj.containsKey("gpioUp") ? obj["gpioUp"].as<uint8_t>() : this->gpioUp;
      uint8_t downPin = obj.containsKey("gpioDown") ? obj["gpioDown"].as<uint8_t>() : this->gpioDown;
      uint8_t myPin = obj.containsKey("gpioMy") ? obj["gpioMy"].as<uint8_t>() : this->gpioMy;
      if(type == shade_types::drycontact ||
        ((type == shade_types::garage1 || type == shade_types::lgate1 || type == shade_types::cgate1 || type == shade_types::rgate1)
        && proto == radio_proto::GP_Remote)) upPin = myPin = 255;
      else if(type == shade_types::drycontact2) myPin = 255;
      if(proto == radio_proto::GP_Relay) myPin = 255;
      // INTRINSIC pin validity, before any collision check: fromJSON() leads to pinMode(OUTPUT) and
      // a digitalWrite() on every loop() pass with a number from the network. Pins 6-11 drive the
      // internal SPI flash: writing them crashes the device at once. See isUsableOutputPin().
      if((upPin != 255 && !isUsableOutputPin(upPin)) ||
        (downPin != 255 && !isUsableOutputPin(downPin)) ||
        (myPin != 255 && !isUsableOutputPin(myPin)))
        ret = -13;
      if(ret == 0 && somfy.transceiver.config.enabled) {
        if((upPin != 255 && somfy.transceiver.usesPin(upPin)) ||
          (downPin != 255 && somfy.transceiver.usesPin(downPin)) ||
          (myPin != 255 && somfy.transceiver.usesPin(myPin)))
          ret = -10;
      }
      if(ret == 0 && (settings.connType == conn_types_t::ethernet || settings.connType == conn_types_t::ethernetpref)) {
        // Otherwise a device relay could take MDC/MDIO/PWR on an Ethernet board and cut the network.
        if((upPin != 255 && settings.Ethernet.usesPin(upPin)) ||
          (downPin != 255 && settings.Ethernet.usesPin(downPin)) ||
          (myPin != 255 && settings.Ethernet.usesPin(myPin)))
          ret = -11;
      }
      if(ret == 0) {
        for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
          SomfyShade *shade = &somfy.shades[i];
          if(shade->getShadeId() == this->getShadeId() || shade->getShadeId() == 255) continue;
          if((upPin != 255 && shade->usesPin(upPin)) ||
            (downPin != 255 && shade->usesPin(downPin)) ||
            (myPin != 255 && shade->usesPin(myPin))){
            ret = -12;
            break;
          }
        }
      }
    }
  }
  return ret;
}
int8_t SomfyShade::fromJSON(JsonObject &obj) {
  shade_types oldType = this->shadeType;
  int8_t err = this->validateJSON(obj);
  if(err == 0) {
    jgetStr(obj, "name", this->name, sizeof(this->name));
    jget(obj, "roomId", this->roomId);
    jget(obj, "upTime", this->upTime);
    jget(obj, "downTime", this->downTime);
    if(obj.containsKey("remoteAddress")) this->setRemoteAddress(obj["remoteAddress"]);
    jget(obj, "tiltTimeUp", this->tiltTimeUp);
    jget(obj, "tiltTimeDown", this->tiltTimeDown);
    if(obj.containsKey("tiltDeadTime")) {
      uint32_t v = obj["tiltDeadTime"];
      this->tiltDeadTime = (uint16_t)min(v, (uint32_t)TILT_DEAD_MAX_MS);
    }
    // Tilt by steps (0 = off). Absent = unchanged; clamped so that both fit one step frame.
    if(obj.containsKey("tiltSteps") || obj.containsKey("tiltExtraSteps"))
      this->setTiltSteps(obj["tiltSteps"] | (int32_t)this->tiltSteps, obj["tiltExtraSteps"] | (int32_t)this->tiltExtraSteps);
    // Travel dead zone. Absent from a request = unchanged, like everything here: a client unaware
    // of them does not reset them to 0 by omission.
    jget(obj, "slackUp", this->slackUp);
    jget(obj, "slackDown", this->slackDown);
    jget(obj, "upMidTime", this->upMidTime);
    jget(obj, "downMidTime", this->downMidTime);
    // Switches. Clamped on write rather than trusting the caller: these fields are exposed over REST
    // and MQTT, so reachable by more than our UI.
    if(obj.containsKey("outputMode")) {
      uint8_t v = obj["outputMode"];
      this->outputMode = (v == static_cast<uint8_t>(switch_output_t::pulse)) ? switch_output_t::pulse : switch_output_t::latching;
    }
    if(obj.containsKey("pulseTime")) {
      uint32_t v = obj["pulseTime"];
      this->pulseTime = (uint16_t)constrain(v, SWITCH_PULSE_MIN_MS, SWITCH_PULSE_MAX_MS);
    }
    if(obj.containsKey("stateVocab")) {
      uint8_t v = obj["stateVocab"];
      this->stateVocab = (v <= static_cast<uint8_t>(switch_vocab_t::activeIdle)) ? static_cast<switch_vocab_t>(v) : switch_vocab_t::onOff;
    }
    jget(obj, "setupSteps", this->setupSteps);
    jget(obj, "tiltFirstOnOpen", this->tiltFirstOnOpen);
    jget(obj, "tiltFirstOnClose", this->tiltFirstOnClose);
    jget(obj, "stepSize", this->stepSize);
    // true = the device HAS tilt.
    if(obj.containsKey("hasTilt")) this->tiltType = static_cast<bool>(obj["hasTilt"]) ? tilt_types::tiltmotor : tilt_types::none;
    // The only values the codec can produce (0 = "inherit from the transceiver", see
    // SomfyRemote::sendCommand). Any other value would make Transceiver::sendFrame() read
    // `frame[i / 8]` beyond the caller's `byte frm[10]`.
    if(obj.containsKey("bitLength")) {
      uint8_t bl = obj["bitLength"].as<uint8_t>();
      if(bl == 0 || bl == 56 || bl == 80) this->bitLength = bl;
    }
    if(obj.containsKey("sunSensor")) this->setSunSensor(obj["sunSensor"]);
    if(obj.containsKey("simMy")) this->setSimMy(obj["simMy"]);
    jget(obj, "gpioFlags", this->gpioFlags);
    if(obj.containsKey("gpioLLTrigger")) {
      if(obj["gpioLLTrigger"].as<bool>())
        this->gpioFlags |= (uint8_t)gpio_flags_t::LowLevelTrigger;
      else
        this->gpioFlags &= ~(uint8_t)gpio_flags_t::LowLevelTrigger;
    }

    if(obj.containsKey("shadeType")) {
      if(obj["shadeType"].is<const char *>()) {
        if(strncmp(obj["shadeType"].as<const char *>(), "roller", 7) == 0)
          this->shadeType = shade_types::roller;
        else if(strncmp(obj["shadeType"].as<const char *>(), "ldrapery", 9) == 0)
          this->shadeType = shade_types::ldrapery;
        else if(strncmp(obj["shadeType"].as<const char *>(), "rdrapery", 9) == 0)
          this->shadeType = shade_types::rdrapery;
        else if(strncmp(obj["shadeType"].as<const char *>(), "cdrapery", 9) == 0)
          this->shadeType = shade_types::cdrapery;
        else if(strncmp(obj["shadeType"].as<const char *>(), "garage1", 7) == 0)
          this->shadeType = shade_types::garage1;
        else if(strncmp(obj["shadeType"].as<const char *>(), "garage3", 7) == 0)
          this->shadeType = shade_types::garage3;
        else if(strncmp(obj["shadeType"].as<const char *>(), "blind", 5) == 0)
          this->shadeType = shade_types::blind;
        else if(strncmp(obj["shadeType"].as<const char *>(), "awning", 7) == 0)
          this->shadeType = shade_types::awning;
        else if(strncmp(obj["shadeType"].as<const char *>(), "shutter", 8) == 0)
          this->shadeType = shade_types::shutter;
        else if(strncmp(obj["shadeType"].as<const char *>(), "drycontact2", 12) == 0)
          this->shadeType = shade_types::drycontact2;
        else if(strncmp(obj["shadeType"].as<const char *>(), "drycontact", 11) == 0)
          this->shadeType = shade_types::drycontact;
      }
      else {
        this->shadeType = toShadeType(obj["shadeType"].as<uint8_t>());
      }
    }
    // A type change changes the device's capabilities (lift/tilt): times measured for the old type
    // no longer make sense. Reset whenever the type actually changes, even if the same request also
    // carries old times (the UI's saveShade() always sends upTime/downTime/tiltTimeUp/tiltTimeDown):
    // a deliberate type change calls for a recalibration anyway.
    // Defaults, not 0: same literals as the member initializers in Somfy.h. 0 would break position
    // computing (guarded by `if(...Time == 0) return`) and fail the UI's edit form bounds (>= 1).
    // Not on creation (no id yet, see addShade): there is no old type, and a copy sends its times.
    if(obj.containsKey("shadeType") && this->shadeType != oldType && this->getShadeId() != 255) {
      this->upTime = 10000;
      this->downTime = 10000;
      this->tiltTimeUp = 7000;
      this->tiltTimeDown = 7000;
      this->tiltDeadTime = 0;
      this->setTiltSteps(0, 0);
      // Dead zone: same reasoning. 0 here is the neutral value and breaks no computation.
      this->slackUp = 0;
      this->slackDown = 0;
      this->upMidTime = 0;
      this->downMidTime = 0;
    }
    jget(obj, "flipCommands", this->flipCommands);
    jget(obj, "ledFeedback", this->ledFeedback);
    if(obj.containsKey("remoteModel")) this->setRemoteModel(obj["remoteModel"] | "");
    jget(obj, "flipPosition", this->flipPosition);
    if(obj.containsKey("repeats")) this->repeats = max(obj["repeats"].as<uint8_t>(), (uint8_t)1);
    if(obj.containsKey("tiltType")) {
      if(obj["tiltType"].is<const char *>()) {
        if(strncmp(obj["tiltType"].as<const char *>(), "none", 4) == 0)
          this->tiltType = tilt_types::none;
        else if(strncmp(obj["tiltType"].as<const char *>(), "tiltmotor", 9) == 0)
          this->tiltType = tilt_types::tiltmotor;
        else if(strncmp(obj["tiltType"].as<const char *>(), "integ", 5) == 0)
          this->tiltType = tilt_types::integrated;
        else if(strncmp(obj["tiltType"].as<const char *>(), "tiltonly", 8) == 0)
          this->tiltType = tilt_types::tiltonly;
      }
      else {
        this->tiltType = toTiltType(obj["tiltType"].as<uint8_t>());
      }
    }
    if(obj.containsKey("linkedAddresses")) {
      uint32_t linkedAddresses[SOMFY_MAX_LINKED_REMOTES];
      memset(linkedAddresses, 0x00, sizeof(linkedAddresses));
      JsonArray arr = obj["linkedAddresses"];
      uint8_t i = 0;
      for(uint32_t addr : arr) {
        // Required bound: a JSON array longer than SOMFY_MAX_LINKED_REMOTES would write past this
        // STACK array, return address included. Directly reachable from /saveShade.
        if(i >= SOMFY_MAX_LINKED_REMOTES) break;
        linkedAddresses[i++] = addr;
      }
      for(uint8_t j = 0; j < SOMFY_MAX_LINKED_REMOTES; j++) {
        this->linkedRemotes[j].setRemoteAddress(linkedAddresses[j]);
      }
    }
    jget(obj, "flags", this->flags);
    // Pins BEFORE the protocol: setGPIOs() (loopTask) must never see GP with the pins of the slot's
    // previous occupant. Validated by validateJSON() above.
    radio_proto proto = obj.containsKey("proto") ? toRadioProto(obj["proto"].as<uint8_t>()) : this->proto;
    if(proto == radio_proto::GP_Remote || proto == radio_proto::GP_Relay) {
      jget(obj, "gpioUp", this->gpioUp);
      jget(obj, "gpioDown", this->gpioDown);
      if(proto == radio_proto::GP_Remote) jget(obj, "gpioMy", this->gpioMy);
    }
    this->proto = proto;
    this->applyGpioModes();
  }
  return err;
}
void SomfyShade::toJSONRef(JsonFormatter &json) { this->toJSONRef(json, true); }
void SomfyShade::toJSONRef(JsonFormatter &json, bool secrets) {
  json.addElem("shadeId", this->getShadeId());
  json.addElem("roomId", this->roomId);
  json.addElem("name", this->name);
  // Same masking as toJSON: this light format serves a group's `linkedShades`, so it also goes
  // through the discovery document.
  json.addElem("remoteAddress", secrets ? (uint32_t)this->m_remoteAddress : (uint32_t)0);
  json.addElem("paired", this->paired);
  json.addElem("shadeType", static_cast<uint8_t>(this->shadeType));
  json.addElem("flipCommands", this->flipCommands);
  json.addElem("flipPosition", this->flipPosition);
  json.addElem("bitLength", this->bitLength);
  json.addElem("proto", static_cast<uint8_t>(this->proto));
  json.addElem("flags", this->flags);
  json.addElem("sunSensor", this->hasSunSensor());
  json.addElem("repeats", this->repeats);
}

void SomfyShade::toJSON(JsonFormatter &json) { this->toJSON(json, true); }
void SomfyShade::toJSON(JsonFormatter &json, bool secrets) {
  json.addElem("shadeId", this->getShadeId());
  json.addElem("roomId", this->roomId);
  json.addElem("name", this->name);
  json.addElem("remoteAddress", secrets ? (uint32_t)this->m_remoteAddress : (uint32_t)0);
  json.addElem("upTime", (uint32_t)this->upTime);
  json.addElem("downTime", (uint32_t)this->downTime);
  json.addElem("slackUp", (uint32_t)this->slackUp);
  json.addElem("slackDown", (uint32_t)this->slackDown);
  json.addElem("upMidTime", (uint32_t)this->upMidTime);
  json.addElem("downMidTime", (uint32_t)this->downMidTime);
  json.addElem("outputMode", static_cast<uint8_t>(this->outputMode));
  json.addElem("pulseTime", (uint32_t)this->pulseTime);
  json.addElem("stateVocab", static_cast<uint8_t>(this->stateVocab));
  json.addElem("setupSteps", this->setupSteps);
  json.addElem("paired", this->paired);
  json.addElem("lastRollingCode", secrets ? (uint32_t)this->lastRollingCode : (uint32_t)0);
  json.addElem("position", this->transformPosition(this->currentPos));
  json.addElem("tiltType", static_cast<uint8_t>(this->tiltType));
  json.addElem("tiltPosition", this->transformPosition(this->currentTiltPos));
  json.addElem("tiltDirection", this->tiltDirection);
  json.addElem("tiltTimeUp", (uint32_t)this->tiltTimeUp);
  json.addElem("tiltTimeDown", (uint32_t)this->tiltTimeDown);
  json.addElem("tiltDeadTime", (uint32_t)this->tiltDeadTime);
  json.addElem("tiltSteps", this->tiltSteps);
  json.addElem("tiltExtraSteps", this->tiltExtraSteps);
  json.addElem("tiltFirstOnOpen", this->tiltFirstOnOpen);
  json.addElem("tiltFirstOnClose", this->tiltFirstOnClose);
  json.addElem("stepSize", (uint32_t)this->stepSize);
  json.addElem("tiltTarget", this->transformPosition(this->tiltTarget));
  json.addElem("target", this->transformPosition(this->target));
  json.addElem("myPos", this->transformPosition(this->myPos));
  json.addElem("myTiltPos", this->transformPosition(this->myTiltPos));
  json.beginArray("favPos");
  for(uint8_t i = 0; i < SOMFY_MAX_FAVS; i++) if(this->favPos[i] <= 100) json.addElem(this->favPos[i]);
  json.endArray();
  json.beginArray("favTilt");
  for(uint8_t i = 0; i < SOMFY_MAX_FAVS; i++) if(this->favTilt[i] <= 100) json.addElem(this->favTilt[i]);
  json.endArray();
  json.addElem("direction", this->direction);
  json.addElem("shadeType", static_cast<uint8_t>(this->shadeType));
  json.addElem("bitLength", this->bitLength);
  json.addElem("proto", static_cast<uint8_t>(this->proto));
  json.addElem("flags", this->flags);
  json.addElem("flipCommands", this->flipCommands);
  json.addElem("ledFeedback", this->ledFeedback);
  json.addElem("remoteModel", this->remoteModel);
  json.addElem("flipPosition", this->flipPosition);
  json.addElem("inGroup", this->isInGroup());
  json.addElem("sunSensor", this->hasSunSensor());
  json.addElem("repeats", this->repeats);
  json.addElem("sortOrder", this->sortOrder);
  json.addElem("gpioUp", this->gpioUp);
  json.addElem("gpioDown", this->gpioDown);
  json.addElem("gpioMy", this->gpioMy);
  json.addElem("gpioLLTrigger", ((this->gpioFlags & (uint8_t)gpio_flags_t::LowLevelTrigger) == 0) ? false : true);
  json.addElem("simMy", this->simMy());
  json.addElem("lastSentAgo", this->lastSent.ago());
  json.addElem("lastSentCmd", translateSomfyCommand(this->lastSent.cmd));
  // Each linked remote also carries an address AND a rolling code: masked, the array stays PRESENT
  // but empty. Never remove a key or change the JSON shape: third-party clients reading
  // `remoteAddress` or iterating `linkedRemotes` still find what they expect, neutralized.
  json.beginArray("linkedRemotes");
  {
    for(uint8_t i = 0; secrets && i < SOMFY_MAX_LINKED_REMOTES; i++) {
      SomfyLinkedRemote &lremote = this->linkedRemotes[i];
      if(lremote.getRemoteAddress() != 0) {
        json.beginObject();
        lremote.toJSON(json);
        json.endObject();
      }
    }
  }
  json.endArray();
}

bool SomfyRoom::fromJSON(JsonObject &obj) {
  jgetStr(obj, "name", this->name, sizeof(this->name));
  jget(obj, "sortOrder", this->sortOrder);
  return true;
}
void SomfyRoom::toJSON(JsonFormatter &json) {
  json.addElem("roomId", this->roomId);
  json.addElem("name", this->name);
  json.addElem("sortOrder", this->sortOrder);
}

int8_t SomfyGroup::validateJSON(JsonObject &obj) {
  // Same range and code as SomfyShade::validateJSON: a device sharing a group's address takes each
  // of its commands, twice if it is a member.
  if(obj.containsKey("remoteAddress")) {
    uint32_t addr = obj["remoteAddress"].as<uint32_t>();
    if(addr == 0 || addr > 0xFFFFFF) return -15;
    if(somfy.isRemoteAddressInUse(addr, 255, this->getGroupId())) return -14;
  }
  // The members of a paired group know its address, those of a free group do not.
  if(obj.containsKey("groupType") && this->linkedShades[0] != 0
      && toGroupType(obj["groupType"].as<uint8_t>()) != this->groupType) return -20;
  // A motor that knows the group address leaves through /unlinkFromGroup, once it has forgotten it.
  if(this->isFree() && this->pairedShades && obj.containsKey("linkedShades")) {
    uint32_t kept = 0;
    for(JsonVariant v : obj["linkedShades"].as<JsonArray>()) kept |= shadeBit(v.is<JsonObject>() ? v["shadeId"].as<uint8_t>() : v.as<uint8_t>());
    if(this->pairedShades & ~kept) return -21;
  }
  return 0;
}
int8_t SomfyGroup::fromJSON(JsonObject &obj) {
  int8_t err = this->validateJSON(obj);
  if(err != 0) return err;
  jgetStr(obj, "name", this->name, sizeof(this->name));
  if(obj.containsKey("groupType")) this->groupType = toGroupType(obj["groupType"].as<uint8_t>());
  jget(obj, "roomId", this->roomId);
  if(obj.containsKey("remoteAddress")) this->setRemoteAddress(obj["remoteAddress"]);
  // Same check as SomfyShade::fromJSON: `bitLength` ends up in Transceiver::sendFrame(), whose loop
  // reads `frame[i/8]` up to `bitLength` bits from the caller's 10-byte buffer; 200 would read up to
  // frm[24] and transmit stack bytes. 0 = "use the transceiver default" (sendCommand, repeatFrame).
  if(obj.containsKey("bitLength")) {
    uint8_t bl = obj["bitLength"].as<uint8_t>();
    if(bl == 0 || bl == 56 || bl == 80) this->bitLength = bl;
  }
  if(obj.containsKey("proto")) this->proto = toRadioProto(obj["proto"].as<uint8_t>());
  jget(obj, "flipCommands", this->flipCommands);
  jget(obj, "ledFeedback", this->ledFeedback);
  if(obj.containsKey("remoteModel")) this->setRemoteModel(obj["remoteModel"] | "");

  // sunSensor is not read: a group's flags are computed from its devices.
  if(obj.containsKey("repeats")) this->repeats = max(obj["repeats"].as<uint8_t>(), (uint8_t)1);
  if(obj.containsKey("linkedShades")) {
    // Two accepted forms: toJSON() emits an array of OBJECTS (shade->toJSONRef), while a hand-written
    // client sends an array of IDS. Otherwise a GET then PUT of the same document would empty the
    // group, each object converting to 0. The UI itself uses /linkToGroup and /unlinkFromGroup.
    uint8_t linkedShades[SOMFY_MAX_GROUPED_SHADES];
    memset(linkedShades, 0x00, sizeof(linkedShades));
    JsonArray arr = obj["linkedShades"];
    uint8_t i = 0;
    for(JsonVariant v : arr) {
      // Same bound as linkedAddresses above: stack array, direct overflow.
      if(i >= SOMFY_MAX_GROUPED_SHADES) break;
      uint8_t shadeId = v.is<JsonObject>() ? v["shadeId"].as<uint8_t>() : v.as<uint8_t>();
      // 0 = "free slot" and 255 = "no device" sentinels do not belong in the list. Ids matching no
      // device are dropped too, or sendCommand()/emitState() would iterate over orphan references.
      if(shadeId == 0 || shadeId == 255 || !somfy.getShadeById(shadeId)) continue;
      linkedShades[i++] = shadeId;
    }
    memcpy(this->linkedShades, linkedShades, sizeof(this->linkedShades));
    this->settleType();
  }
  return 0;
}
void SomfyGroup::toJSON(JsonFormatter &json) { this->toJSON(json, true); }
// Group scalars WITHOUT the `linkedShades` array, for bounded-buffer emitters: a full group weighs
// ~6.9 KB in one piece, over three times CHUNKED_ITEM_BUF, so it is sent header first, then one
// linked device per item (see WebChunkedJson.h). toJSON() uses it too, so both paths stay in sync.
void SomfyGroup::toJSONHead(JsonFormatter &json, bool secrets) {
  this->updateFlags();
  json.addElem("groupId", this->getGroupId());
  json.addElem("groupType", static_cast<uint8_t>(this->groupType));
  if(this->pairedShades) json.addElem("pairedShades", this->pairedShades);
  json.addElem("roomId", this->roomId);
  json.addElem("name", this->name);
  json.addElem("remoteAddress", secrets ? (uint32_t)this->m_remoteAddress : (uint32_t)0);
  json.addElem("lastRollingCode", secrets ? (uint32_t)this->lastRollingCode : (uint32_t)0);
  json.addElem("bitLength", this->bitLength);
  json.addElem("proto", static_cast<uint8_t>(this->proto));
  json.addElem("sunSensor", this->hasSunSensor());
  json.addElem("flipCommands", this->flipCommands);
  json.addElem("ledFeedback", this->ledFeedback);
  json.addElem("remoteModel", this->remoteModel);
  json.addElem("flags", this->flags);
  json.addElem("repeats", this->repeats);
  json.addElem("sortOrder", this->sortOrder);
}
void SomfyGroup::toJSON(JsonFormatter &json, bool secrets) {
  this->toJSONHead(json, secrets);
  json.beginArray("linkedShades");
  for(uint8_t i = 0; i < SOMFY_MAX_GROUPED_SHADES; i++) {
    uint8_t shadeId = this->linkedShades[i];
    if(shadeId > 0 && shadeId < 255) {
      SomfyShade *shade = somfy.getShadeById(shadeId);
      if(shade) {
        json.beginObject();
        shade->toJSONRef(json, secrets);
        json.endObject();
      }
    }
  }
  json.endArray();
}
void SomfyGroup::toJSONRef(JsonFormatter &json) { this->toJSONRef(json, true); }
void SomfyGroup::toJSONRef(JsonFormatter &json, bool secrets) {
  this->updateFlags();
  json.addElem("groupId", this->getGroupId());
  json.addElem("groupType", static_cast<uint8_t>(this->groupType));
  json.addElem("roomId", this->roomId);
  json.addElem("name", this->name);
  json.addElem("remoteAddress", secrets ? (uint32_t)this->m_remoteAddress : (uint32_t)0);
  json.addElem("lastRollingCode", secrets ? (uint32_t)this->lastRollingCode : (uint32_t)0);
  json.addElem("bitLength", this->bitLength);
  json.addElem("proto", static_cast<uint8_t>(this->proto));
  json.addElem("sunSensor", this->hasSunSensor());
  json.addElem("flipCommands", this->flipCommands);
  json.addElem("flags", this->flags);
  json.addElem("repeats", this->repeats);
  json.addElem("sortOrder", this->sortOrder);
}

void SomfyRemote::toJSON(JsonFormatter &json) {
  json.addElem("remoteAddress", (uint32_t)this->getRemoteAddress());
  json.addElem("lastRollingCode", (uint32_t)this->lastRollingCode);
}
void SomfyShadeController::toJSONRooms(JsonFormatter &json) {
  for(uint8_t i = 0; i < SOMFY_MAX_ROOMS; i++) {
    SomfyRoom *room = &this->rooms[i];
    if(room->roomId != 0) {
      json.beginObject();
      room->toJSON(json);
      json.endObject();
    }
  }
}
void SomfyShadeController::toJSONShades(JsonFormatter &json) {
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade &shade = this->shades[i];
    if(shade.getShadeId() != 255) {
      json.beginObject();
      shade.toJSON(json);
      json.endObject();
    }
  }
}

void SomfyShadeController::toJSONRepeaters(JsonFormatter &json) {
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(somfy.repeaters[i] != 0) json.addElem((uint32_t)somfy.repeaters[i]);
  }
}
void SomfyShadeController::toJSONRepeaterNames(JsonFormatter &json) {
  for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
    if(somfy.repeaters[i] != 0) json.addElem(somfy.repeaterNames[i]);
  }
}
// A physical remote's address is only sent at CONFIG level, like linked remotes' (see
// SomfyShade::toJSON). `linkedShadeId` feeds the UI warning: 255 = the remote drives no device here.
void SomfyShadeController::toJSONListener(JsonFormatter &json, somfy_listener_t *l, bool secrets) {
  json.addElem("address", secrets ? (uint32_t)l->address : (uint32_t)0);
  json.addElem("name", l->name);
  json.addElem("lastCommand", l->lastRx ? translateSomfyCommand(l->lastCmd) : "");
  json.addElem("lastRxAgo", l->lastRx ? (int32_t)((millis() - l->lastRx) / 1000) : (int32_t)-1);
  json.addElem("lastRssi", l->lastRssi);
  SomfyShade *shade = this->findShadeByLinkedRemote(l->address);
  json.addElem("linkedShadeId", shade ? shade->getShadeId() : (uint8_t)255);
}
void SomfyShadeController::toJSONListeners(JsonFormatter &json, bool secrets) {
  for(uint8_t i = 0; i < SOMFY_MAX_LISTENERS; i++) {
    if(this->listeners[i].address == 0) continue;
    json.beginObject();
    this->toJSONListener(json, &this->listeners[i], secrets);
    json.endObject();
  }
}
void SomfyLinkedRemote::toJSON(JsonFormatter &json) {
  json.addElem("remoteAddress", (uint32_t)this->getRemoteAddress());
  json.addElem("lastRollingCode", (uint32_t)this->lastRollingCode);
  json.addElem("lastRssi", this->lastRssi);
  json.addElem("lastRxAgo", this->lastRxAgo());
  json.addElem("name", somfy.remoteName(this->getRemoteAddress()));
}
