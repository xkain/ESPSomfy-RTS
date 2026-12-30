// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <LittleFS.h>
#include <nvs_flash.h>
#include <Preferences.h>
#include <sdkconfig.h>
#include <esp_ota_ops.h>
#include <esp_system.h>
#include "Recovery.h"
#include "FwInfo.h"
#include "somfy/Somfy.h"
#include "ConfigSettings.h"
#include "ConfigFile.h"
#include "Utils.h"   // isUsableOutputPin()

extern ConfigSettings settings;
extern SomfyShadeController somfy;

Recovery recovery;

// Targeted erasures done DIRECTLY on NVS namespaces and files, bypassing ConfigSettings: this
// repairs the cases where the configuration may be unreadable, and depending on loading it would
// bring back the very failure being worked around.
static void clearNamespace(const char *ns) {
  Preferences p;
  if(p.begin(ns, false)) {
    p.clear();
    p.end();
    Serial.printf("[RECOVERY] NVS cleared: %s\n", ns);
  }
}
static void removeKeys(const char *ns, const char *const *keys, size_t count) {
  Preferences p;
  if(!p.begin(ns, false)) return;
  for(size_t i = 0; i < count; i++) {
    if(p.isKey(keys[i])) p.remove(keys[i]);
  }
  p.end();
}
static void removeFile(const char *path) {
  fs::FS &fs = CfgStore::fsFor(path);
  if(fs.exists(path)) {
    fs.remove(path);
    Serial.printf("[RECOVERY] Removed: %s\n", path);
  }
}

void Recovery::_resolveLed() {
  #if LED_PROFILE_FIXED
  this->_ledPin = LED_PROFILE_PIN;
  this->_ledActiveLow = LED_PROFILE_ACTIVE_LOW;
  // No box has an addressable LED: the wiring is authoritative, a stored value must not make RMT
  // drive a plain level output.
  this->_ledAddressable = false;
  #else
  // Direct NVS read: called BEFORE settings.begin(), so `settings` is not loaded yet. Same keys and
  // defaults as ConfigSettings::begin().
  Preferences p;
  if(p.begin("CFG", true)) {
    this->_ledPin = p.getChar("ledPin", -1);
    this->_ledActiveLow = p.getBool("ledActiveLow", false);
    // WARNING: the key is "ledAddr" while the ConfigSettings field is ledAddressable (unlike ledPin
    // and ledActiveLow). A mismatch breaks nothing visibly, it just leaves the indicator dark.
    // ConfigSettings.cpp is the reference for the key.
    this->_ledAddressable = p.getBool("ledAddr", false);
    p.end();
  }
  // Driving a flash pin crashes here, before the boot cycle is counted: Install mode would be out of
  // reach. The value may come from a restored backup or an older firmware.
  if(this->_ledPin >= 0 && !isUsableOutputPin(this->_ledPin)) this->_ledPin = -1;
  #endif
}
void Recovery::_led(bool on) {
  if(this->_ledPin < 0) return;
  this->_ledOn = on;
  if(this->_ledAddressable) {
    // Fixed colour from Recovery.h, not read from the configuration: RMT needs no loaded settings,
    // filesystem or network, which keeps the indicator reliable when the rest is broken. rmtInit()
    // is idempotent, so a repeated write only costs its frame.
    // The byte order is not read either, on purpose: pure blue is identical in GRB and RGB.
    if(on) ledPixelWrite((uint8_t)this->_ledPin, LED_RECOVERY_R, LED_RECOVERY_G, LED_RECOVERY_B);
    else ledPixelWrite((uint8_t)this->_ledPin, 0, 0, 0);
  }
  else digitalWrite(this->_ledPin, (on != this->_ledActiveLow) ? HIGH : LOW);
}

// The last boot hung in the radio init (see transceiver_config_t::apply()). radioTries reaches 3 once
// the radio is kept off: a later crash is no longer blamed on it and counts again.
static bool radioInitHung() {
  if(esp_reset_reason() != ESP_RST_TASK_WDT) return false;
  Preferences p;
  if(!p.begin("CC1101", true)) return false;
  const uint8_t tries = p.getUChar("radioTries", 0);
  p.end();
  return tries == 1 || tries == 2;
}
void Recovery::beginDetection() {
  this->_resolveLed();
  if(this->_ledPin >= 0) {
    // An addressable LED is driven by RMT, which takes over the pin itself: a prior
    // pinMode(OUTPUT) would be pointless and undone by the first write.
    if(!this->_ledAddressable) pinMode(this->_ledPin, OUTPUT);
    this->_led(false);
  }

  Preferences p;
  p.begin("rst_logic", false);
  // Marker set for Install mode: consumed on return.
  if(p.isKey("inst")) p.remove("inst");
  // Back from Install mode without a new image (see FwInfo::selectInstallMode): this firmware was
  // already proven, it does not need to go through FW_PROVEN_AFTER_MS again.
  if(p.isKey("ok")) {
    p.remove("ok");
    const esp_partition_t *run = esp_ota_get_running_partition();
    esp_ota_img_states_t st;
    if(run && esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY)
      esp_ota_mark_app_valid_cancel_rollback();
  }
  this->_cycle = (radioInitHung() ? 0 : p.getInt("c", 0)) + 1;
  p.putInt("c", this->_cycle);
  // Decided here, before the filesystem mount and settings load, so that firmware crashing later
  // in its boot can still be recovered.
  if(this->_cycle >= RECOVERY_CYCLES) {
    p.putInt("c", 0);
    if(FwInfo::selectInstallMode()) {
      p.putUChar("inst", 1);
      p.end();
      Serial.println(F("\n[BOOT] Install mode requested"));
      for(int i = 0; i < 10; i++) {
        this->_led(!this->_ledOn);
        delay(150);
      }
      this->_led(false);
      ESP.restart();
    }
    Serial.println(F("\n[BOOT] Install mode missing, normal start"));
  }
  p.end();

  Serial.print(F("\n[BOOT] Cycle: "));
  Serial.println(this->_cycle);
  this->_detectStart = millis();
  this->_lastBlink = 0;
}

void Recovery::_serviceLed() {
  if(this->_ledPin < 0) return;
  // Periodic re-assertion, not on every loop pass. Needed because a radio activity flash can switch
  // the pin off during the window; but on an addressable LED each write is an RMT frame of about
  // 30 us, and paying it thousands of times per second would slow the boot. 100 ms is well below
  // the perception threshold.
  if((uint32_t)(millis() - this->_lastBlink) >= 100) {
    this->_led(true);
    this->_lastBlink = millis();
  }
}
// Closes the window: the cycle counter is reset (the device ran BOOT_TIMEOUT without a power cut,
// which defines a normal boot) and the indicator is handed back to StatusLed.
// Idempotent: closeDetection() may call it on an already closed window.
void Recovery::_finishDetection() {
  if(this->_detectClosed) return;
  this->_detectClosed = true;

  Preferences p;
  p.begin("rst_logic", false);
  p.putInt("c", 0);
  p.end();

  if(this->_ledPin >= 0) this->_led(false);
}
void Recovery::endDetection() {
  // The window is still running: loopDetection() services it and closes it when it ends.
  Serial.println(F("Boot OK"));
}
void Recovery::loopDetection() {
  if(this->_detectClosed) return;
  if((uint32_t)(millis() - this->_detectStart) < BOOT_TIMEOUT) {
    this->_serviceLed();
    return;
  }
  this->_finishDetection();
  // Proves the window lasted BOOT_TIMEOUT although the boot no longer waits for it.
  if(settings.enableDebugLogs)
    Serial.printf("[BOOT] Detection window closed at t=%lums\n", (unsigned long)millis());
}

void Recovery::_apply(const RecoveryTargets &t) {
  Serial.println(F("\n[RECOVERY] Applying selection..."));

  if(t.network) {
    clearNamespace("WIFI");
    clearNamespace("IP");
    clearNamespace("ETH");
    // connType lives in CFG but belongs to the network: remove that key only.
    static const char *k[] = {"connType"};
    removeKeys("CFG", k, 1);
  }
  if(t.security) {
    clearNamespace("SEC");
    clearNamespace("authkey");
  }
  if(t.radio) clearNamespace("CC1101");
  if(t.system) {
    clearNamespace("MQTT");
    clearNamespace("NTP");
    // General settings only: connType (network) and enableDebugLogs (own switch) are deliberately
    // spared so each checkbox stays predictable.
    // The LED keys are included: a wrong pin can override a radio output, and this is the only way
    // back short of a full erase.
    static const char *k[] = {"hostname", "ssdpBroadcast", "checkForUpdate", "accentColor", "catColors", "themeMode", "sidebarMode",
                              "swShowGpio", "onboardingDone", "pendingLang", "langCode", "language",
                              "ledPin", "ledActiveLow", "ledAddr", "ledRfBlink",
                              "arMode", "arHour", "arMinute", "arDays", "arHeapKb"};
    removeKeys("CFG", k, sizeof(k) / sizeof(k[0]));
  }
  if(t.shades) {
    clearNamespace("Shades");
    removeFile("/shades.cfg");
    removeFile("/shades.cfg.bak");
    removeFile("/shades.tmp");
    removeFile("/controller.backup");
    removeFile("/scenes.cfg");
    removeFile("/scenes.cfg.bak");
  }
  // The .bak too: ScheduleConfigFile::load() falls back to it when schedules.cfg is missing, and
  // the erased schedules would come back on next boot.
  if(t.schedules) {
    removeFile("/schedules.cfg");
    removeFile("/schedules.cfg.bak");
  }
  if(t.langs) {
    // All downloaded packs go: the factory language lives in the app image.
    File dir = LittleFS.open("/locale");
    if(dir && dir.isDirectory()) {
      String victims[8];
      int n = 0;
      File f = dir.openNextFile();
      while(f && n < 8) {
        victims[n++] = String("/locale/") + String(f.name()).substring(String(f.name()).lastIndexOf('/') + 1);
        f = dir.openNextFile();
      }
      dir.close();
      for(int i = 0; i < n; i++) removeFile(victims[i].c_str());
    }
  }
  if(t.rollingCodes) clearNamespace("ShadeCodes");

  if(t.factory) {
    Serial.println(F("[RECOVERY] Full factory reset"));
    nvs_flash_erase();
    nvs_flash_init();
    removeFile("/shades.cfg");
    removeFile("/shades.cfg.bak");
    removeFile("/shades.tmp");
    removeFile("/controller.backup");
    removeFile("/schedules.cfg");
    removeFile("/schedules.cfg.bak");
    removeFile("/scenes.cfg");
    removeFile("/scenes.cfg.bak");
  }
  if(t.shades || t.factory) removeFile("/remotes/pack.json.gz");
  // Written LAST: otherwise an earlier factory erase would wipe the value the user just asked for.
  Preferences p;
  if(p.begin("CFG", false)) {
    p.putBool("enableDebugLogs", t.enableDebugLogs);
    p.end();
  }
  // Reset the cycle counter, otherwise the next boot would continue it.
  if(p.begin("rst_logic", false)) {
    p.putInt("c", 0);
    p.end();
  }
  Serial.println(F("[RECOVERY] Done."));
}

void Recovery::factoryReset(bool keepNetwork) {
  RecoveryTargets t;
  t.langs = true;
  if(!keepNetwork) t.factory = true;
  else {
    t.security = t.shades = t.schedules = t.rollingCodes = true;
    clearNamespace("MQTT");
    clearNamespace("NTP");
    // "mqttpub" stays: it lists what the broker retains, cleaned up on the next MQTT connection.
    // CFG is cleared entirely (the "system" checkbox only removes a list of keys).
    Preferences p;
    if(p.begin("CFG", false)) {
      int8_t conn = p.getChar("connType", 0);
      char host[sizeof(settings.hostname)] = "";
      p.getString("hostname", host, sizeof(host));
      p.clear();
      if(conn) p.putChar("connType", conn);
      if(host[0]) p.putString("hostname", host);
      p.end();
    }
  }
  this->_apply(t);
}
