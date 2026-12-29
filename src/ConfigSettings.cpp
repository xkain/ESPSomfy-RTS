// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <LittleFS.h>
#include <time.h>
#include <math.h>
#include <WiFi.h>
#include <Preferences.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>
#include <esp_heap_caps.h>
#include "ConfigSettings.h"
#include "FwBuild.h"
#include "Utils.h"
#include "NetManager.h"
#include "esp_chip_info.h"
#include <esp_arduino_version.h>
#include "JsonHelpers.h"

extern ConfigSettings settings;
extern NetManager net;

static const char *LANG_CODE_TABLE[] = { "en", "fr", "de", "es" };
#define LANG_CODE_TABLE_SIZE (sizeof(LANG_CODE_TABLE) / sizeof(LANG_CODE_TABLE[0]))

void langIndexToCode(uint8_t idx, char *dest, size_t destSize) {
  const char *code = (idx < LANG_CODE_TABLE_SIZE) ? LANG_CODE_TABLE[idx] : "en";
  strlcpy(dest, code, destSize);
}
uint8_t langCodeToIndex(const char *code) {
  for(uint8_t i = 0; i < LANG_CODE_TABLE_SIZE; i++) {
    if(strcmp(code, LANG_CODE_TABLE[i]) == 0) return i;
  }
  return 0;
}

void restore_options_t::fromJSON(JsonObject &obj) {
  jget(obj, "shades", this->shades);
  jget(obj, "settings", this->settings);
  jget(obj, "network", this->network);
  jget(obj, "transceiver", this->transceiver);
  jget(obj, "repeaters", this->repeaters);
  jget(obj, "listeners", this->listeners);
  jget(obj, "mqtt", this->mqtt);
}
int8_t appver_t::compare(appver_t &ver) {
  if(this->major == ver.major && this->minor == ver.minor && this->build == ver.build) return 0;
  if(this->major > ver.major) return 1;
  else if(this->major < ver.major) return -1;
  else {
    if(this->minor > ver.minor) return 1;
    else if(this->minor < ver.minor) return -1;
    else {
      if(this->build > ver.build) return 1;
      else if(this->build < ver.build) return -1;
    }
  }
  return 0;
}
void appver_t::copy(appver_t &ver) {
  strcpy(this->name, ver.name);
  this->major = ver.major;
  this->minor = ver.minor;
  this->build = ver.build;
  strcpy(this->suffix, ver.suffix);
}
static const char FW_VERSION_ID[] = FW_VERSION_PREFIX FW_BUILD_VERSION;

void appver_t::parse(const char *ver) {
  memset(this, 0x00, sizeof(appver_t));
  strlcpy(this->name, ver, sizeof(this->name));
  // 4 bytes = three digits of a uint8_t plus the terminator. With 3, "v3.0.100" would read as
  // build 10 and compare() would see 3.0.99 -> 3.0.100 as a downgrade.
  char num[4];
  uint8_t i = 0;
  memset(num, 0x00, sizeof(num));
  for(uint8_t j = 0; j < sizeof(num) - 1 && i < strlen(ver);) {
    char ch = ver[i++];
    if(ch == '.') break;
    if(!isdigit(ch)) continue;
    num[j++] = ch;
  }
  this->major = static_cast<uint8_t>(atoi(num) & 0xFF);
  memset(num, 0x00, sizeof(num));
  for(uint8_t j = 0; j < sizeof(num) - 1 && i < strlen(ver);) {
    char ch = ver[i++];
    if(ch != '.')
      num[j++] = ch;
    else
      break;
  }
  this->minor = static_cast<uint8_t>(atoi(num) & 0xFF);
  memset(num, 0x00, sizeof(num));
  for(uint8_t j = 0; j < sizeof(num) - 1 && i < strlen(ver);) {
    char ch = ver[i++];
    if(!isdigit(ch)) break;
    num[j++] = ch;
  }
  this->build = static_cast<uint8_t>(atoi(num) & 0xFF);
  if(i < strlen(ver)) {
    // The build loop exits either on a non-digit it has ALREADY consumed (the '-' of
    // "3.0.1-beta") or on a full `num`, leaving it unread ("3.0.100-rc1"). Skipping a leading
    // separator gives the same suffix in both cases.
    const char *sfx = &ver[i];
    if(*sfx == '-' || *sfx == '.' || *sfx == '+') sfx++;
    strlcpy(this->suffix, sfx, sizeof(this->suffix));
  }
}
void appver_t::toJSON(JsonFormatter &json) {
  json.addElem("name", this->name);
  json.addElem("major", this->major);
  json.addElem("minor", this->minor);
  json.addElem("build", this->build);
  json.addElem("suffix", this->suffix);
}
void appver_t::toJSON(JsonSockEvent *json) {
  json->addElem("name", this->name);
  json->addElem("major", this->major);
  json->addElem("minor", this->minor);
  json->addElem("build", this->build);
  json->addElem("suffix", this->suffix);
}

bool BaseSettings::load() { return true; }
bool BaseSettings::parseValueString(JsonObject &obj, const char *prop, char *pdest, size_t size) {
  // jgetStr uses strlcpyUtf8: truncating user text in the middle of a UTF-8 character would leave
  // a stray byte that makes the serialized response undecodable for strict consumers.
  jgetStr(obj, prop, pdest, size);
  return true;
}
bool BaseSettings::parseSecretString(JsonObject &obj, const char *prop, char *pdest, size_t size) {
  if(obj.containsKey(prop)) {
    const char *val = obj[prop] | "";
    if(strlen(val) > 0) strlcpy(pdest, val, size);
  }
  return true;
}
bool BaseSettings::parseIPAddress(JsonObject &obj, const char *prop, IPAddress *pdest) {
  if(obj.containsKey(prop)) {
    char buff[16];
    strlcpy(buff, obj[prop] | "", sizeof(buff));
    pdest->fromString(buff);
  }
  return true;
}
int BaseSettings::parseValueInt(JsonObject &obj, const char *prop, int defVal) {
  if(obj.containsKey(prop)) return obj[prop];
  return defVal;
}
double BaseSettings::parseValueDouble(JsonObject &obj, const char *prop, double defVal) {
  if(obj.containsKey(prop)) return obj[prop];
  return defVal;
}

bool ConfigSettings::begin() {
  uint32_t chipId = 0;
  esp_chip_info_t ci;
  esp_chip_info(&ci);

  switch(ci.model) {
    case esp_chip_model_t::CHIP_ESP32:
      if (psramFound()) {
        strcpy(this->chipModel, "wrover");
      } else {
        strcpy(this->chipModel, "");
      }
      break;
    case esp_chip_model_t::CHIP_ESP32S3:
      strcpy(this->chipModel, "s3");
      break;
    case esp_chip_model_t::CHIP_ESP32C3:
      strcpy(this->chipModel, "c3");
      break;
    case esp_chip_model_t::CHIP_ESP32H2:
      strcpy(this->chipModel, "h2");
      break;
    // Guard on the core VERSION, not `#ifdef CHIP_ESP32C6`: that is an enumerator (13), not a
    // macro, so #ifdef is always false and the device reports "UNK13". The guard is still needed:
    // core 2.0.17 (IDF 4.4) does not know the enumerator.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    case esp_chip_model_t::CHIP_ESP32C6:
      strcpy(this->chipModel, "c6");
      break;
    case esp_chip_model_t::CHIP_ESP32C5:
      strcpy(this->chipModel, "c5");
      break;
#endif
    default:
      sprintf(this->chipModel, "UNK%d", static_cast<int>(ci.model));
      break;
  }

  #if defined(HARDWARE_BOX_ETH)
    strcpy(this->hardwareProfile, "BOX-ETH");
  #elif defined(HARDWARE_BOX_WIFI)
    strcpy(this->hardwareProfile, "BOX-WIFI");
  #else
    strcpy(this->hardwareProfile, "GENERIC");
  #endif

  Serial.printf("Chip Model ESP32-%s | Hardware Profile: %s\n", this->chipModel, this->hardwareProfile);

  this->fwVersion.parse(FW_VERSION_ID + sizeof(FW_VERSION_PREFIX) - 1);
  uint64_t mac = ESP.getEfuseMac();
  for(int i=0; i<17; i=i+8) {
    chipId |= ((mac >> (40 - i)) & 0xff) << i;
  }
  snprintf_P(this->serverId, sizeof(this->serverId), "%02X%02X%02X",
    (uint16_t)((chipId >> 16) & 0xff),
    (uint16_t)((chipId >> 8) & 0xff),
    (uint16_t)chipId & 0xff);
  this->load();
  this->Security.begin();
  this->IP.begin();
  this->WIFI.begin();
  this->Ethernet.begin();
  this->NTP.begin();
  this->MQTT.begin();
  TRACE_ONLY(this->print());
  return true;
}

bool ConfigSettings::load() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  this->fwVersion.parse(FW_VERSION_ID + sizeof(FW_VERSION_PREFIX) - 1);
  this->getAppVersion();
  pref.begin("CFG");
  pref.getString("hostname", this->hostname, sizeof(this->hostname));
  this->ssdpBroadcast = pref.getBool("ssdpBroadcast", true);
  this->checkForUpdate = pref.getBool("checkForUpdate", true);
  pref.getString("accentColor", this->accentColor, sizeof(this->accentColor));
  pref.getString("catColors", this->catColors, sizeof(this->catColors));
  this->themeMode = static_cast<uint8_t>(pref.getChar("themeMode", 0));
  // "langCode" (string) wins; otherwise the legacy uint8_t "language" key is converted. With
  // neither (first boot), language keeps its per-profile default.
  if(pref.isKey("langCode")) {
    pref.getString("langCode", this->language, sizeof(this->language));
  }
  else if(pref.isKey("language")) {
    uint8_t oldIdx = pref.getUChar("language", 0);
    langIndexToCode(oldIdx, this->language, sizeof(this->language));
  }
  this->swShowGpio = pref.getBool("swShowGpio", false);
  this->enableDebugLogs = pref.getBool("enableDebugLogs", false);
  // Recovery reads these same keys directly, before settings.begin() (see main.cpp): both reads
  // must agree on key names and defaults.
  this->ledPin = pref.getChar("ledPin", -1);
  this->ledActiveLow = pref.getBool("ledActiveLow", false);
  this->ledAddressable = pref.getBool("ledAddr", false);
  this->ledRfBlink = pref.getBool("ledRfBlink", false);
  // NVS keys are limited to 15 characters (ESP_ERR_NVS_KEY_TOO_LONG): longer field names use
  // shortened keys here and below, or every write would fail silently.
  pref.getString("ledColAct", this->ledColorActivity, sizeof(this->ledColorActivity));
  this->ledColorOrder = static_cast<uint8_t>(pref.getUChar("ledColOrder", 0));
  this->headerMobileDisplay = pref.getUChar("hdrMobileDisp", 0);
  this->showRadioActivity = pref.getBool("showRadioAct", false);
  this->showMovementIndicator = pref.getBool("showMoveInd", true);
  this->dashCompact = pref.getUChar("dashCompact", 0) & 0x07;
  this->dashOrder = pref.getUChar("dashOrder", 0) & 0x1F;
  this->sidebarMode = pref.getUChar("sidebarMode", 0);
  if(this->sidebarMode > 2) this->sidebarMode = 0;
  this->dashLayout = pref.getUChar("dashLayout", 4);
  if((this->dashLayout >> 5) > 5) this->dashLayout &= 0x1F;
  this->dashHideS = pref.getULong("dashHideS", 0);
  this->dashHideG = pref.getUShort("dashHideG", 0);
  pref.getString("homeName", this->homeName, sizeof(this->homeName));
  this->geoLat = pref.getFloat("geoLat", 99.0f);
  this->geoLon = pref.getFloat("geoLon", 0.0f);
  this->arMode = pref.getUChar("arMode", 0);
  this->arHour = pref.getUChar("arHour", 3);
  this->arMinute = pref.getUChar("arMinute", 30);
  this->arDays = pref.getUChar("arDays", 7);
  this->arHeapKb = pref.getUChar("arHeapKb", 16);
  this->clampAutoReboot();
  this->connType = static_cast<conn_types_t>(pref.getChar("connType", 0x00));
  pref.getString("pendingLang", this->pendingLang, sizeof(this->pendingLang));
  this->onboardingDone = pref.getBool("onboardingDone", false);
  pref.end();

  if(this->connType == conn_types_t::unset) {
    // Migrates settings from versions that predate connType.
    this->connType = conn_types_t::wifi;
    pref.begin("WIFI");
    pref.getString("hostname", this->hostname, sizeof(this->hostname));
    this->ssdpBroadcast = pref.getBool("ssdpBroadcast", true);
    pref.remove("hostname");
    pref.remove("ssdpBroadcast");
    pref.end();
    this->save();
  }
  return true;
}

bool ConfigSettings::getAppVersion() {
  // The UI is compiled into the firmware (src/web/WebAssets.h), so its version IS the firmware
  // version. Stored without the "v" prefix: the UI shows "v" + appVersion.name.
  const char *ver = FW_BUILD_VERSION;
  this->appVersion.parse((ver[0] == 'v' || ver[0] == 'V') ? ver + 1 : ver);
  return true;
}
bool ConfigSettings::save() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("CFG");
  bool ok = true;  // invariant 2, ConfigSettings.h
  ok &= nvsPutOk(pref.putString("hostname", this->hostname), this->hostname);
  ok &= nvsPutOk(pref.putBool("ssdpBroadcast", this->ssdpBroadcast));
  ok &= nvsPutOk(pref.putChar("connType", static_cast<uint8_t>(this->connType)));
  ok &= nvsPutOk(pref.putBool("checkForUpdate", this->checkForUpdate));
  ok &= nvsPutOk(pref.putString("accentColor", this->accentColor), this->accentColor);
  ok &= nvsPutOk(pref.putString("catColors", this->catColors), this->catColors);
  ok &= nvsPutOk(pref.putChar("themeMode", static_cast<uint8_t>(this->themeMode)));
  ok &= nvsPutOk(pref.putString("langCode", this->language), this->language);
  ok &= nvsPutOk(pref.putBool("swShowGpio", this->swShowGpio));
  ok &= nvsPutOk(pref.putBool("enableDebugLogs", this->enableDebugLogs));
  ok &= nvsPutOk(pref.putChar("ledPin", this->ledPin));
  ok &= nvsPutOk(pref.putBool("ledActiveLow", this->ledActiveLow));
  ok &= nvsPutOk(pref.putBool("ledAddr", this->ledAddressable));
  ok &= nvsPutOk(pref.putBool("ledRfBlink", this->ledRfBlink));
  ok &= nvsPutOk(pref.putString("ledColAct", this->ledColorActivity), this->ledColorActivity);
  ok &= nvsPutOk(pref.putUChar("ledColOrder", this->ledColorOrder));
  // Same shortened keys as load().
  ok &= nvsPutOk(pref.putUChar("hdrMobileDisp", this->headerMobileDisplay));
  ok &= nvsPutOk(pref.putBool("showRadioAct", this->showRadioActivity));
  ok &= nvsPutOk(pref.putBool("showMoveInd", this->showMovementIndicator));
  ok &= nvsPutOk(pref.putUChar("dashCompact", this->dashCompact));
  ok &= nvsPutOk(pref.putUChar("dashOrder", this->dashOrder));
  ok &= nvsPutOk(pref.putUChar("sidebarMode", this->sidebarMode));
  ok &= nvsPutOk(pref.putUChar("dashLayout", this->dashLayout));
  ok &= nvsPutOk(pref.putULong("dashHideS", this->dashHideS));
  ok &= nvsPutOk(pref.putUShort("dashHideG", this->dashHideG));
  ok &= nvsPutOk(pref.putString("homeName", this->homeName), this->homeName);
  ok &= nvsPutOk(pref.putFloat("geoLat", this->geoLat));
  ok &= nvsPutOk(pref.putFloat("geoLon", this->geoLon));
  ok &= nvsPutOk(pref.putUChar("arMode", this->arMode));
  ok &= nvsPutOk(pref.putUChar("arHour", this->arHour));
  ok &= nvsPutOk(pref.putUChar("arMinute", this->arMinute));
  ok &= nvsPutOk(pref.putUChar("arDays", this->arDays));
  ok &= nvsPutOk(pref.putUChar("arHeapKb", this->arHeapKb));
  ok &= nvsPutOk(pref.putString("pendingLang", this->pendingLang), this->pendingLang);
  ok &= nvsPutOk(pref.putBool("onboardingDone", this->onboardingDone));
  pref.end();
  if(!ok) Serial.println("[NVS] ConfigSettings::save: at least one value was NOT persisted");
  return ok;
}
void ConfigSettings::toJSON(JsonFormatter &json) {
  json.addElem("ssdpBroadcast", this->ssdpBroadcast);
  json.addElem("hostname", this->hostname);
  json.addElem("connType", static_cast<uint8_t>(this->connType));
  json.addElem("language", this->language);
  json.addElem("chipModel", this->chipModel);
  json.addElem("hardwareProfile", this->hardwareProfile);
  json.addElem("checkForUpdate", this->checkForUpdate);
  json.addElem("accentColor", this->accentColor);
  json.addElem("catColors", this->catColors);
  json.addElem("themeMode", this->themeMode);
  json.addElem("swShowGpio", this->swShowGpio);
  json.addElem("enableDebugLogs", this->enableDebugLogs);
  json.addElem("ledPin", this->ledPin);
  json.addElem("ledActiveLow", this->ledActiveLow);
  json.addElem("ledAddressable", this->ledAddressable);
  json.addElem("ledRfBlink", this->ledRfBlink);
  json.addElem("ledColorActivity", this->ledColorActivity);
  json.addElem("ledColorOrder", this->ledColorOrder);
  json.addElem("headerMobileDisplay", this->headerMobileDisplay);
  json.addElem("showRadioActivity", this->showRadioActivity);
  json.addElem("showMovementIndicator", this->showMovementIndicator);
  json.addElem("dashCompact", this->dashCompact);
  json.addElem("dashOrder", this->dashOrder);
  json.addElem("sidebarMode", this->sidebarMode);
  json.addElem("dashLayout", this->dashLayout);
  json.addElem("dashHideS", this->dashHideS);
  json.addElem("dashHideG", (uint32_t)this->dashHideG);
  json.addElem("homeName", this->homeName);
  json.addElem("geoLat", this->geoLat);
  json.addElem("geoLon", this->geoLon);
  json.addElem("arMode", this->arMode);
  json.addElem("arHour", this->arHour);
  json.addElem("arMinute", this->arMinute);
  json.addElem("arDays", this->arDays);
  json.addElem("arHeapKb", this->arHeapKb);
}
void ConfigSettings::clampAutoReboot() {
  if(this->arMode > 2) this->arMode = 0;
  if(this->arHour > 23) this->arHour = 3;
  if(this->arMinute > 59) this->arMinute = 30;
  if(this->arDays != 1 && this->arDays != 2 && this->arDays != 3 && this->arDays != 7) this->arDays = 7;
  if(this->arHeapKb < 12) this->arHeapKb = 12;
  else if(this->arHeapKb > 40) this->arHeapKb = 40;
}

void ConfigSettings::clearDashHide(bool group, uint8_t id) {
  if(id == 0 || id > (group ? 16 : 32)) return;
  uint32_t bit = 1UL << (id - 1);
  if(!((group ? this->dashHideG : this->dashHideS) & bit)) return;
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("CFG");
  if(group) {
    this->dashHideG &= ~bit;
    nvsPutOk(pref.putUShort("dashHideG", this->dashHideG));
  }
  else {
    this->dashHideS &= ~bit;
    nvsPutOk(pref.putULong("dashHideS", this->dashHideS));
  }
  pref.end();
}
bool ConfigSettings::requiresAuth() { return this->Security.type != security_types::None; }
bool ConfigSettings::fromJSON(JsonObject &obj) {
    jget(obj, "ssdpBroadcast", this->ssdpBroadcast);
    if(obj.containsKey("hostname")) this->parseValueString(obj, "hostname", this->hostname, sizeof(this->hostname));
    if(obj.containsKey("connType") && obj["connType"].as<uint8_t>() <= static_cast<uint8_t>(conn_types_t::ap)) this->connType = static_cast<conn_types_t>(obj["connType"].as<uint8_t>());
    if(obj.containsKey("language")) this->parseValueString(obj, "language", this->language, sizeof(this->language));
    jget(obj, "checkForUpdate", this->checkForUpdate);
    if(obj.containsKey("accentColor")) this->parseValueString(obj, "accentColor",this->accentColor, sizeof(this->accentColor));
    if(obj["catColors"].is<const char *>()) {
      const char *c = obj["catColors"] | "";
      size_t n = strlen(c);
      bool ok = n == 0 || n == sizeof(this->catColors) - 1;
      for(size_t i = 0; ok && i < n; i++) ok = i % 7 == 0 ? c[i] == '#' : isxdigit((unsigned char)c[i]);
      if(ok) strlcpy(this->catColors, c, sizeof(this->catColors));
    }
    jget(obj, "themeMode", this->themeMode);
    jget(obj, "swShowGpio", this->swShowGpio);
    jget(obj, "enableDebugLogs", this->enableDebugLogs);
    // Pin validation (range, clash with radio or relays) is done upstream in
    // WebNetwork::handleSetGeneral(): it must be able to REJECT the request, which fromJSON cannot.
    jget(obj, "ledPin", this->ledPin);
    jget(obj, "ledActiveLow", this->ledActiveLow);
    jget(obj, "ledAddressable", this->ledAddressable);
    jget(obj, "ledRfBlink", this->ledRfBlink);
    // #rrggbb format validated upstream in /setgeneral, as for ledPin.
    if(obj.containsKey("ledColorActivity")) this->parseValueString(obj, "ledColorActivity", this->ledColorActivity, sizeof(this->ledColorActivity));
    jget(obj, "ledColorOrder", this->ledColorOrder);
    // Range 0..3 validated upstream in /setgeneral.
    jget(obj, "headerMobileDisplay", this->headerMobileDisplay);
    jget(obj, "showRadioActivity", this->showRadioActivity);
    jget(obj, "showMovementIndicator", this->showMovementIndicator);
    if(obj.containsKey("dashCompact")) this->dashCompact = obj["dashCompact"].as<uint8_t>() & 0x07;
    if(obj.containsKey("dashOrder")) this->dashOrder = obj["dashOrder"].as<uint8_t>() & 0x1F;
    if(obj.containsKey("sidebarMode")) { uint8_t m = obj["sidebarMode"].as<uint8_t>(); this->sidebarMode = m > 2 ? 0 : m; }
    if(obj.containsKey("dashLayout")) {
      this->dashLayout = obj["dashLayout"].as<uint8_t>();
      if((this->dashLayout >> 5) > 5) this->dashLayout &= 0x1F;
    }
    jget(obj, "dashHideS", this->dashHideS);
    jget(obj, "dashHideG", this->dashHideG);
    if(obj.containsKey("homeName")) this->parseValueString(obj, "homeName", this->homeName, sizeof(this->homeName));
    // Range validated upstream in /setgeneral. Rounded to 2 decimals here whatever the input:
    // that is the only precision ever stored.
    if(obj.containsKey("geoLat")) this->geoLat = roundf(obj["geoLat"].as<float>() * 100.0f) / 100.0f;
    if(obj.containsKey("geoLon")) this->geoLon = roundf(obj["geoLon"].as<float>() * 100.0f) / 100.0f;
    jget(obj, "arMode", this->arMode);
    jget(obj, "arHour", this->arHour);
    jget(obj, "arMinute", this->arMinute);
    jget(obj, "arDays", this->arDays);
    jget(obj, "arHeapKb", this->arHeapKb);
    this->clampAutoReboot();
    return true;
}
void ConfigSettings::print() {
  this->Security.print();
  Serial.printf("Connection Type: %u\n", (unsigned int) this->connType);
  this->NTP.print();
  if(this->connType == conn_types_t::wifi || this->connType == conn_types_t::unset) this->WIFI.print();
  if(this->connType == conn_types_t::ethernet || this->connType == conn_types_t::ethernetpref) this->Ethernet.print();
}
void ConfigSettings::emitSockets(uint8_t num) {}
const char *const MQTTSettings::protocol = "mqtt://";
bool MQTTSettings::isValidRootTopic(const char *topic) {
  if(!topic) return false;
  size_t len = strlen(topic);
  if(len == 0 || len >= sizeof(MQTTSettings::rootTopic)) return false;
  // A leading '/' makes an empty first level; '$' is the broker's system space ($SYS/...).
  if(topic[0] == '/' || topic[0] == '$') return false;
  bool hasContent = false;
  for(size_t i = 0; i < len; i++) {
    unsigned char c = (unsigned char)topic[i];
    // Wildcards mean nothing in a publish prefix and would widen a subscription.
    if(c == '+' || c == '#') return false;
    if(c < 0x20 || c == 0x7F) return false;
    if(c != ' ') hasContent = true;
  }
  // Only spaces is a valid topic but reads as empty: treated as empty.
  return hasContent;
}
bool MQTTSettings::ensureRootTopic() {
  if(this->rootTopic[0] != '\0') return false;
  // serverId comes from the eFuse MAC (set in ConfigSettings::begin(), BEFORE MQTT.begin()):
  // stable across boots and unique per device, and already the device id in the Home Assistant
  // discovery payloads (mqtt_espsomfyrts_<serverId>).
  snprintf(this->rootTopic, sizeof(this->rootTopic), "espsomfy-%s", settings.serverId);
  Serial.printf("MQTT: empty root topic, default applied: %s\n", this->rootTopic);
  return true;
}
bool MQTTSettings::begin() {
  this->load();
  return true;
}
void MQTTSettings::toJSON(JsonFormatter &json) {
  json.addElem("enabled", this->enabled);
  json.addElem("pubDisco", this->pubDisco);
  json.addElem("protocol", this->protocol);
  json.addElem("hostname", this->hostname);
  json.addElem("port", (uint32_t)this->port);
  json.addElem("username", this->username);
  json.addElem("hasPassword", strlen(this->password) > 0);
  json.addElem("rootTopic", this->rootTopic);
  json.addElem("discoTopic", this->discoTopic);
  json.addElem("clientId", this->clientId);
}

bool MQTTSettings::fromJSON(JsonObject &obj) {
  // Checked BEFORE any assignment: a bad root topic fails the whole payload instead of applying
  // half of it, so the caller (/connectmqtt, restore) knows there is nothing to save.
  if(obj.containsKey("rootTopic") && !MQTTSettings::isValidRootTopic(obj["rootTopic"] | "")) return false;
  jget(obj, "enabled", this->enabled);
  jget(obj, "pubDisco", this->pubDisco);
  // "protocol" is ignored on purpose: it is a constant (see ConfigSettings.h), and an old backup
  // may carry "mqtts://".
  this->parseValueString(obj, "hostname", this->hostname, sizeof(this->hostname));
  this->parseValueString(obj, "username", this->username, sizeof(this->username));
  this->parseSecretString(obj, "password", this->password, sizeof(this->password));
  this->parseValueString(obj, "rootTopic", this->rootTopic, sizeof(this->rootTopic));
  this->parseValueString(obj, "discoTopic", this->discoTopic, sizeof(this->discoTopic));
  this->parseValueString(obj, "clientId", this->clientId, sizeof(this->clientId));
  jget(obj, "port", this->port);
  return true;
}
bool MQTTSettings::save() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  // Never store an empty root topic: this is the one point every write path goes through.
  this->ensureRootTopic();
  pref.begin("MQTT");
  pref.clear();
  // Returns checked: invariant 2 in ConfigSettings.h.
  bool ok = true;
  // No "protocol" key: it is a constant. pref.clear() above also drops the legacy key.
  ok &= nvsPutOk(pref.putString("hostname", this->hostname), this->hostname);
  ok &= nvsPutOk(pref.putShort("port", this->port));
  ok &= nvsPutOk(pref.putString("username", this->username), this->username);
  ok &= nvsPutOk(pref.putString("password", this->password), this->password);
  ok &= nvsPutOk(pref.putString("rootTopic", this->rootTopic), this->rootTopic);
  ok &= nvsPutOk(pref.putBool("enabled", this->enabled));
  ok &= nvsPutOk(pref.putBool("pubDisco", this->pubDisco));
  ok &= nvsPutOk(pref.putString("discoTopic", this->discoTopic), this->discoTopic);
  ok &= nvsPutOk(pref.putString("clientId", this->clientId), this->clientId);
  pref.end();
  if(!ok) Serial.println("[NVS] MQTTSettings::save(): at least one value was NOT persisted");
  return ok;
}
bool MQTTSettings::load() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("MQTT");
  pref.getString("hostname", this->hostname, sizeof(this->hostname));
  this->port = pref.getShort("port", 1883);
  pref.getString("username", this->username, sizeof(this->username));
  pref.getString("password", this->password, sizeof(this->password));
  pref.getString("rootTopic", this->rootTopic, sizeof(this->rootTopic));
  this->enabled = pref.getBool("enabled", false);
  this->pubDisco = pref.getBool("pubDisco", false);
  pref.getString("discoTopic", this->discoTopic, sizeof(this->discoTopic));
  pref.getString("clientId", this->clientId, sizeof(this->clientId));
  // An empty root topic already in NVS is rewritten here, or makeTopic() would silently fall back
  // to the broker root on every boot. The Preferences session is still open for writing.
  if(this->ensureRootTopic()) pref.putString("rootTopic", this->rootTopic);
  // A legacy "mqtts://" in NVS usually comes with port 8883: a plain client against a TLS
  // listener fails forever (`errno 104`) with no visible setting to explain it. The port is reset
  // to 1883 only in that case -- plain MQTT on 8883 has "mqtt://" stored and is left alone. The
  // key is removed so this runs once.
  char legacyProtocol[10] = "";
  if(pref.getString("protocol", legacyProtocol, sizeof(legacyProtocol)) > 0 &&
     strcmp(legacyProtocol, MQTTSettings::protocol) != 0) {
    Serial.printf("MQTT: legacy setting \"%s\" dropped -- this firmware only speaks plain MQTT\n", legacyProtocol);
    if(this->port == 8883) {
      Serial.println("MQTT: port 8883 (TLS) changed to 1883 -- that combination could never connect");
      this->port = 1883;
      pref.putShort("port", this->port);
    }
    pref.remove("protocol");
  }
  pref.end();
  return true;
}
bool NTPSettings::begin() {
  this->load();
  this->apply();
  return true;
}
bool NTPSettings::save() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("NTP");
  pref.clear();
  bool ok = true;  // invariant 2, ConfigSettings.h
  ok &= nvsPutOk(pref.putString("ntpServer", this->ntpServer), this->ntpServer);
  ok &= nvsPutOk(pref.putString("posixZone", this->posixZone), this->posixZone);
  pref.end();
  if(!ok) Serial.println("[NVS] NTPSettings::save: at least one value was NOT persisted");
  return ok && (this->apply());
}
bool NTPSettings::load() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("NTP");
  pref.getString("ntpServer", this->ntpServer, sizeof(this->ntpServer));
  pref.getString("posixZone", this->posixZone, sizeof(this->posixZone));
  pref.end();
  return true;
}
void NTPSettings::print() {
  Serial.println("NTP Settings ");
  Serial.print(this->ntpServer);
  Serial.print(" TZ:");
  Serial.println(this->posixZone);
}
bool NTPSettings::fromJSON(JsonObject &obj) {
  this->parseValueString(obj, "ntpServer", this->ntpServer, sizeof(this->ntpServer));
  this->parseValueString(obj, "posixZone", this->posixZone, sizeof(this->posixZone));
  return true;
}
void NTPSettings::toJSON(JsonFormatter &json) {
  json.addElem("ntpServer", this->ntpServer);
  json.addElem("posixZone", this->posixZone);
}

bool NTPSettings::apply() {
  configTime(0, 0, this->ntpServer);
  // Set TZ unconditionally, before getLocalTime(): apply() first runs from
  // ConfigSettings::begin(), before net.setup() starts the network, so NTP cannot have synced.
  // An early return here would leave every schedule running on UTC.
  setenv("TZ", this->posixZone, 1);
  tzset();
  struct tm dt;
  bool synced = getLocalTime(&dt, 100);
  if(settings.enableDebugLogs) {
    char buf[32] = "not available";
    if(synced) strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", &dt);
    Serial.printf("NTP: timezone '%s' applied (server %s) -- current local time: %s%s\n",
      this->posixZone, this->ntpServer, buf,
      synced ? "" : " (NTP not synced yet, will self-correct automatically)");
  }
  return synced;
}
IPSettings::IPSettings() {}
bool IPSettings::begin() {
  this->load();
  return true;
}
bool IPSettings::fromJSON(JsonObject &obj) {
  jget(obj, "dhcp", this->dhcp);
  this->parseIPAddress(obj, "ip", &this->ip);
  this->parseIPAddress(obj, "gateway", &this->gateway);
  this->parseIPAddress(obj, "subnet", &this->subnet);
  this->parseIPAddress(obj, "dns1", &this->dns1);
  this->parseIPAddress(obj, "dns2", &this->dns2);
  return true;
}
bool IPSettings::toJSON(JsonObject &obj) {
  IPAddress ipEmpty(0,0,0,0);
  obj["dhcp"] = this->dhcp;
  obj["ip"] = this->ip == ipEmpty ? "" : this->ip.toString();
  obj["gateway"] = this->gateway == ipEmpty ? "" : this->gateway.toString();
  obj["subnet"] = this->subnet == ipEmpty ? "" : this->subnet.toString();
  obj["dns1"] = this->dns1 == ipEmpty ? "" : this->dns1.toString();
  obj["dns2"] = this->dns2 == ipEmpty ? "" : this->dns2.toString();
  return true;
}
void IPSettings::toJSON(JsonFormatter &json) {
  IPAddress ipEmpty(0,0,0,0);
  json.addElem("dhcp", this->dhcp);
  json.addElem("ip", this->ip.toString().c_str());
  json.addElem("gateway", this->gateway.toString().c_str());
  json.addElem("subnet", this->subnet.toString().c_str());
  json.addElem("dns1", this->dns1.toString().c_str());
  json.addElem("dns2", this->dns2.toString().c_str());
}

bool IPSettings::save() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("IP");
  pref.clear();
  bool ok = true;  // invariant 2, ConfigSettings.h
  ok &= nvsPutOk(pref.putBool("dhcp", this->dhcp));
  ok &= nvsPutOk(pref.putString("ip", this->ip.toString()), this->ip.toString());
  ok &= nvsPutOk(pref.putString("gateway", this->gateway.toString()), this->gateway.toString());
  ok &= nvsPutOk(pref.putString("subnet", this->subnet.toString()), this->subnet.toString());
  ok &= nvsPutOk(pref.putString("dns1", this->dns1.toString()), this->dns1.toString());
  ok &= nvsPutOk(pref.putString("dns2", this->dns2.toString()), this->dns2.toString());
  pref.end();
  if(!ok) Serial.println("[NVS] IPSettings::save: at least one value was NOT persisted");
  return ok;
}
bool IPSettings::load() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("IP");
  this->dhcp = pref.getBool("dhcp", true);
  char buff[16];
  if(pref.isKey("ip")) {
    pref.getString("ip", buff, sizeof(buff));
    this->ip.fromString(buff);
  }
  if(pref.isKey("gateway")) {
    pref.getString("gateway", buff, sizeof(buff));
    this->gateway.fromString(buff);
  }
  if(pref.isKey("subnet")) {
    pref.getString("subnet", buff, sizeof(buff));
    this->subnet.fromString(buff);
  }
  if(pref.isKey("dns1")) {
    pref.getString("dns1", buff, sizeof(buff));
    this->dns1.fromString(buff);
  }
  if(pref.isKey("dns2")) {
    pref.getString("dns2", buff, sizeof(buff));
    this->dns2.fromString(buff);
  }
  TRACEF("Preference IP Free Entries: %d\n", pref.freeEntries());
  pref.end();
  return true;
}
bool SecuritySettings::begin() {
  this->load();
  return true;
}
bool SecuritySettings::fromJSON(JsonObject &obj) {
  if(obj.containsKey("type")) this->type = static_cast<security_types>(obj["type"].as<uint8_t>());
  this->parseValueString(obj, "username", this->username, sizeof(this->username));
  this->parseSecretString(obj, "password", this->password, sizeof(this->password));
  this->parseSecretString(obj, "pin", this->pin, sizeof(this->pin));
  jget(obj, "permissions", this->permissions);
  return true;
}
bool SecuritySettings::toJSON(JsonObject &obj) {
  obj["type"] = static_cast<uint8_t>(this->type);
  obj["username"] = this->username;
  obj["hasPassword"] = strlen(this->password) > 0;
  obj["hasPin"] = strlen(this->pin) > 0;
  obj["permissions"] = this->permissions;
  return true;
}
void SecuritySettings::toJSON(JsonFormatter &json) {
  json.addElem("type", static_cast<uint8_t>(this->type));
  json.addElem("username", this->username);
  json.addElem("hasPassword", strlen(this->password) > 0);
  json.addElem("hasPin", strlen(this->pin) > 0);
  json.addElem("permissions", this->permissions);
}

bool SecuritySettings::save() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("SEC");
  bool ok = true;  // invariant 2, ConfigSettings.h
  ok &= nvsPutOk(pref.putString("username", this->username), this->username);
  ok &= nvsPutOk(pref.putString("password", this->password), this->password);
  ok &= nvsPutOk(pref.putString("pin", this->pin), this->pin);
  ok &= nvsPutOk(pref.putChar("permissions", this->permissions));
  if(ok) ok &= nvsPutOk(pref.putChar("type", static_cast<uint8_t>(this->type)));
  pref.end();
  if(!ok) Serial.println("[NVS] SecuritySettings::save: at least one value was NOT persisted");
  return ok;
}
bool SecuritySettings::load() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("SEC");
  this->type = static_cast<security_types>(pref.getChar("type", 0));
  if(pref.isKey("username")) pref.getString("username", this->username, sizeof(this->username));
  if(pref.isKey("password")) pref.getString("password", this->password, sizeof(this->password));
  if(pref.isKey("pin")) pref.getString("pin", this->pin, sizeof(this->pin));
  if(pref.isKey("permissions")) this->permissions = pref.getChar("permissions", this->permissions);
  pref.end();
  return true;
}
void SecuritySettings::print() {
  Serial.print("SECURITY   Type:");
  Serial.print(static_cast<uint8_t>(this->type));
  Serial.print(" Username:[");
  Serial.print(this->username);
  Serial.print("] Password:[");
  size_t passLen = strlen(this->password);
  for (size_t i = 0; i < passLen; i++) {
    Serial.print('*');
  }
  Serial.print("] Pin:[");
  if (strlen(this->pin) > 0) {
    Serial.print("****");
  }
  Serial.print("] Permissions:");
  Serial.println(this->permissions);
}
WifiSettings::WifiSettings() {}
bool WifiSettings::begin() {
  this->load();
  return true;
}
bool WifiSettings::fromJSON(JsonObject &obj) {
  this->parseValueString(obj, "ssid", this->ssid, sizeof(this->ssid));
  this->parseSecretString(obj, "passphrase", this->passphrase, sizeof(this->passphrase));
  // Opening the AP needs its own flag: an empty apPassword means "unchanged", and the client sends
  // it empty on every save of the connection page, so saving anything else would clear it.
  if(obj["apPasswordClear"] | false) this->apPassword[0] = '\0';
  else if(obj.containsKey("apPassword")) {
    const char *val = obj["apPassword"] | "";
    size_t len = strlen(val);
    // Empty = unchanged (the client never receives the existing password). Otherwise WPA2
    // requires 8-63 chars (63, not sizeof-1, matching /setNetwork); invalid values are ignored.
    if(len >= 8 && len <= 63) strlcpy(this->apPassword, val, sizeof(this->apPassword));
  }
  jget(obj, "roaming", this->roaming);
  jget(obj, "hidden", this->hidden);
  return true;
}
void WifiSettings::toJSON(JsonFormatter &json) {
  json.addElem("ssid", this->ssid);
  json.addElem("hasPassphrase", strlen(this->passphrase) > 0);
  json.addElem("hasApPassword", strlen(this->apPassword) > 0);
  json.addElem("roaming", this->roaming);
  json.addElem("hidden", this->hidden);
}

bool WifiSettings::save() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("WIFI");
  pref.clear();
  bool ok = true;  // invariant 2, ConfigSettings.h
  ok &= nvsPutOk(pref.putString("ssid", this->ssid), this->ssid);
  ok &= nvsPutOk(pref.putString("passphrase", this->passphrase), this->passphrase);
  ok &= nvsPutOk(pref.putString("apPassword", this->apPassword), this->apPassword);
  ok &= nvsPutOk(pref.putBool("roaming", this->roaming));
  ok &= nvsPutOk(pref.putBool("hidden", this->hidden));
  pref.end();
  if(!ok) Serial.println("[NVS] WifiSettings::save: at least one value was NOT persisted");
  return ok;
}
bool WifiSettings::load() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("WIFI");
  pref.getString("ssid", this->ssid, sizeof(this->ssid));
  pref.getString("passphrase", this->passphrase, sizeof(this->passphrase));
  // A missing key leaves the buffer untouched: the default stays empty, i.e. an open AP.
  pref.getString("apPassword", this->apPassword, sizeof(this->apPassword));
  this->ssid[sizeof(this->ssid) - 1] = '\0';
  this->passphrase[sizeof(this->passphrase) - 1] = '\0';
  this->apPassword[sizeof(this->apPassword) - 1] = '\0';
  this->roaming = pref.getBool("roaming", false);
  this->hidden = pref.getBool("hidden", false);
  pref.end();
  return true;
}
void WifiSettings::print() {
  if(!settings.enableDebugLogs) return;
  Serial.println("WIFI Settings");
  Serial.print(" SSID: [");
  Serial.print(this->ssid);
  Serial.print("] PassPhrase: [");
  size_t passLen = strlen(this->passphrase);
  for (size_t i = 0; i < passLen; i++) {
    Serial.print('*');
  }
  Serial.println("]");
}
// BLOCKING scan (2 to 6 s) run from handleConnectWifi(), i.e. on async_tcp, like /scanaps. The
// NetManager scan lock is shared by every scan user: without it, two /connectwifi, or one during a
// /scanaps, would clobber the Wi-Fi driver's single scan state. Results are freed with
// scanDelete() while the lock is still held.
bool WifiSettings::ssidExists(const char *ssid) {
  net.lockScan();
  // See WIFI_SCAN_MS_PER_CHAN_INVENTORY (NetManager.h): every millisecond here freezes HTTP for
  // all clients.
  int n = WiFi.scanNetworks(false, true, false, WIFI_SCAN_MS_PER_CHAN_INVENTORY);
  bool found = false;
  for(int i = 0; i < n; i++) {
    if(WiFi.SSID(i).compareTo(ssid) == 0) { found = true; break; }
  }
  WiFi.scanDelete();
  net.unlockScan();
  return found;
}
EthernetSettings::EthernetSettings() {}
bool EthernetSettings::begin() {
  this->load();
  return true;
}
bool EthernetSettings::fromJSON(JsonObject &obj) {
  jget(obj, "boardType", this->boardType);
  jget(obj, "phyAddress", this->phyAddress);
  jget(obj, "CLKMode", this->CLKMode);
  jget(obj, "phyType", this->phyType);
  jget(obj, "PWRPin", this->PWRPin);
  jget(obj, "MDCPin", this->MDCPin);
  jget(obj, "MDIOPin", this->MDIOPin);
  return true;
}
bool EthernetSettings::toJSON(JsonObject &obj) {
  obj["boardType"] = this->boardType;
  obj["phyAddress"] = this->phyAddress;
  obj["CLKMode"] = this->CLKMode;
  obj["phyType"] = this->phyType;
  obj["PWRPin"] = this->PWRPin;
  obj["MDCPin"] = this->MDCPin;
  obj["MDIOPin"] = this->MDIOPin;
  return true;
}
void EthernetSettings::toJSON(JsonFormatter &json) {
  json.addElem("boardType", this->boardType);
  json.addElem("phyAddress", this->phyAddress);
  json.addElem("CLKMode", this->CLKMode);
  json.addElem("phyType", this->phyType);
  json.addElem("PWRPin", this->PWRPin);
  json.addElem("MDCPin", this->MDCPin);
  json.addElem("MDIOPin", this->MDIOPin);
}

bool EthernetSettings::usesPin(uint8_t pin) {
  if((this->CLKMode == 0 || this->CLKMode == 1) && pin == 0) return true;
  else if(this->CLKMode == 2 && pin == 16) return true;
  else if(this->CLKMode == 3 && pin == 17) return true;
  else if(this->PWRPin == pin) return true;
  else if(this->MDCPin == pin) return true;
  else if(this->MDIOPin == pin) return true;
  return false;
}
bool EthernetSettings::save() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("ETH");
  pref.clear();
  bool ok = true;  // invariant 2, ConfigSettings.h
  ok &= nvsPutOk(pref.putChar("boardType", this->boardType));
  ok &= nvsPutOk(pref.putChar("phyAddress", this->phyAddress));
  ok &= nvsPutOk(pref.putChar("phyType", this->phyType));
  ok &= nvsPutOk(pref.putChar("CLKMode", this->CLKMode));
  ok &= nvsPutOk(pref.putChar("PWRPin", this->PWRPin));
  ok &= nvsPutOk(pref.putChar("MDCPin", this->MDCPin));
  ok &= nvsPutOk(pref.putChar("MDIOPin", this->MDIOPin));
  pref.end();
  if(!ok) Serial.println("[NVS] EthernetSettings::save: at least one value was NOT persisted");
  return ok;
}
bool EthernetSettings::load() {
  Preferences pref;  // local instance, see the NVS invariants in ConfigSettings.h
  pref.begin("ETH");
  this->boardType = pref.getChar("boardType", this->boardType);
  this->phyType = pref.getChar("phyType", this->phyType);
  this->CLKMode = pref.getChar("CLKMode", this->CLKMode);
  this->phyAddress = pref.getChar("phyAddress", this->phyAddress);
  this->PWRPin = pref.getChar("PWRPin", this->PWRPin);
  this->MDCPin = pref.getChar("MDCPin", this->MDCPin);
  this->MDIOPin = pref.getChar("MDIOPin", this->MDIOPin);
  pref.end();
  return true;
}
void EthernetSettings::print() {
  Serial.println("Ethernet Settings");
  Serial.printf("Board:%d PHYType:%d CLK:%d ADDR:%d PWR:%d MDC:%d MDIO:%d\n", this->boardType, this->phyType, this->CLKMode, this->phyAddress, this->PWRPin, this->MDCPin, this->MDIOPin);
}
void ConfigSettings::printAvailHeap() {
  if(!settings.enableDebugLogs) return;
  Serial.print("Max Heap: ");
  Serial.println(ESP.getMaxAllocHeap());
  Serial.print("Free Heap: ");
  Serial.println(ESP.getFreeHeap());
  Serial.print("Min Heap: ");
  Serial.println(ESP.getMinFreeHeap());
  // Never-used margin of the async_tcp stack (CONFIG_ASYNC_TCP_STACK_SIZE, platformio.ini),
  // needed before shrinking it. xTaskGetHandle() finds the task by name without patching
  // AsyncTCP; StackType_t is uint8_t on this port, so the value is already in BYTES.
  TaskHandle_t asyncTcpTask = xTaskGetHandle("async_tcp");
  if(asyncTcpTask) {
    Serial.print("AsyncTCP Stack HWM (free, bytes): ");
    Serial.println(uxTaskGetStackHighWaterMark(asyncTcpTask));
  }
}
void ConfigSettings::reportAsyncTcpStackLow(const char *label) {
  TaskHandle_t asyncTcpTask = xTaskGetHandle("async_tcp");
  if(!asyncTcpTask) return;   // no AsyncWebServer::begin() yet
  // StackType_t is uint8_t on this port (portmacro.h): the value is already in BYTES.
  UBaseType_t hwm = uxTaskGetStackHighWaterMark(asyncTcpTask);
  static UBaseType_t lowest = (UBaseType_t)-1;
  if(hwm >= lowest) return;
  lowest = hwm;
  Serial.printf("[ASYNC-STACK] new low after %s: %u bytes free of %u -- peak use %u\n",
    label, (unsigned)hwm, (unsigned)CONFIG_ASYNC_TCP_STACK_SIZE,
    (unsigned)(CONFIG_ASYNC_TCP_STACK_SIZE - hwm));
}
void ConfigSettings::dumpHeapBlocks(const char *label) {
  if(!settings.enableDebugLogs) return;
  multi_heap_info_t info;
  heap_caps_get_info(&info, MALLOC_CAP_8BIT);
  // One labelled line, to find and pair two dumps in a long serial log.
  Serial.printf("[HEAP-DUMP] ==== BEGIN %s ==== largest=%u free_total=%u free_blocks=%u alloc_blocks=%u min_free=%u\n",
    label, (unsigned)info.largest_free_block, (unsigned)info.total_free_bytes,
    (unsigned)info.free_blocks, (unsigned)info.allocated_blocks, (unsigned)info.minimum_free_bytes);
  // Per-region summary (about twenty lines, no long lock hold, safe at runtime): shows which
  // region really has free space.
  heap_caps_print_heap_info(MALLOC_CAP_8BIT);
  // Second reading: printing takes milliseconds while other tasks allocate, so header and body
  // describe two instants. A large gap means the heap moved during the dump, not an inconsistency.
  multi_heap_info_t after;
  heap_caps_get_info(&after, MALLOC_CAP_8BIT);
  if(after.largest_free_block != info.largest_free_block)
    Serial.printf("[HEAP-DUMP] (heap moved during the dump: largest %u -> %u)\n",
      (unsigned)info.largest_free_block, (unsigned)after.largest_free_block);
  // NO heap_caps_dump(): it holds the heap lock for the whole printout (seconds at 115200
  // baud), blocking every other task's allocations (async_tcp, Wi-Fi) with no chance to feed the
  // watchdog -- a reproducible TG1WDT_SYS_RESET. Do not add it back without stopping the network.
  Serial.printf("[HEAP-DUMP] ==== END %s ====\n", label);
}
