// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <WiFi.h>
#include <LittleFS.h>
#include <esp_task_wdt.h>
#include <esp_arduino_version.h>   // ESP_ARDUINO_VERSION_MAJOR, see the watchdog setup
#include "ConfigSettings.h"
#include "ConfigFile.h"
#include "NetManager.h"
#include "web/Web.h"
#include "web/WebI18n.h"
#include "Sockets.h"
#include "Utils.h"
#include "somfy/Somfy.h"
#include "MQTT.h"
#include "FwInfo.h"
#include "Recovery.h"
#include "Schedule.h"
#include "Scene.h"
#include "StatusLed.h"
#include "DiagConn.h"
#include "SysDiag.h"
#include "AutoReboot.h"

ConfigSettings settings;
Web webServer;
SocketEmitter sockEmit;
NetManager net;
rebootDelay_t rebootDelay;
SomfyShadeController somfy;
MQTTClass mqtt;
ScheduleController schedule;
SceneController scenes;

uint32_t oldheap = 0;

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("Startup/Boot....");

  SysDiag::begin();
  SysDiag::readCrash();

  // Arms the detection of successive power cuts (and the LED if one is configured). Does not block:
  // the filesystem mount and settings load below run DURING the detection window.
  recovery.beginDetection();

  Serial.println("Mounting File System...");
  // formatOnFail: spiffs only holds regenerable files, and Install mode wipes it whole (Languages,
  // Erase all).
  if (LittleFS.begin(true)) {
    Serial.println("File system mounted successfully");
  } else {
    // Even formatting failed: Install mode can erase the partition (Languages), and without it the
    // device still boots, the UI being in the app image.
    Serial.println("Error mounting file system");
    if(FwInfo::selectInstallMode()) ESP.restart();
  }
  CfgStore::begin();

  settings.begin();
  WebI18n::activateFlashLang();
  FwInfo::rememberBoard();
  FwInfo::inspectInstall();

  recovery.endDetection();

  if (WiFi.status() == WL_CONNECTED) WiFi.disconnect(true);
  delay(10);

  Serial.println();
  webServer.startup();
  webServer.begin();
  // Routes only: the listening sockets open later, see NetManager::loop().
  net.setup();

  // The task watchdog is ALREADY initialized by the IDF startup (CONFIG_ESP_TASK_WDT=y, 5 s):
  // the code below only raises the timeout to WDT_TIMEOUT_SEC.
  //
  // The two forms are not interchangeable. In 2.x, esp_task_wdt_init(timeout, panic) on an
  // initialized watchdog only updates timeout and panic mode, WITHOUT touching the idle tasks
  // already watched (IDF 4.4 esp_task_wdt.h). In 3.x it takes a struct and returns
  // ESP_ERR_INVALID_STATE if the watchdog runs: esp_task_wdt_reconfigure() is needed, and it
  // REAPPLIES idle_core_mask. Hence bit 0 rather than 0: the shipped sdkconfig watches the core 0
  // idle task (CONFIG_ESP_TASK_WDT_CHECK_IDLE_TASK_CPU0=y, CPU1 not), and a zero mask would
  // silently unsubscribe it, losing core 0 starvation detection.
  //
  // Only [env:esp32c6] builds the 3.x branch. Field-by-field assignment avoids depending on the
  // struct declaration order. Still to confirm on hardware: that reconfigure() returns ESP_OK at
  // this point of the boot, and that idle task watching behaves as in 2.x.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  esp_task_wdt_config_t wdtConfig = {};
  wdtConfig.timeout_ms = WDT_TIMEOUT_SEC * 1000;
  wdtConfig.idle_core_mask = 1 << 0;
  wdtConfig.trigger_panic = true;
  esp_task_wdt_reconfigure(&wdtConfig);
#else
  esp_task_wdt_init(WDT_TIMEOUT_SEC, true); // enable panic so ESP32 restarts
#endif
  // Watched before somfy.begin(): a silent CC1101 can hang the radio init, and only a watchdog
  // reboot lets SomfyRadioDriver count the lost boot and keep the radio off.
  esp_task_wdt_add(NULL);
  somfy.begin();
  schedule.begin();
  scenes.begin();
  // After somfy.begin(): the LED pin is refused if the radio or a device relay already uses it,
  // which requires their configuration to be loaded.
  statusLed.begin();
}

// A DELIBERATE restart is not a power cut: the window is closed first, otherwise the cycle
// counter would stay incremented (see closeDetection()).
static void rebootNow() {
  recovery.closeDetection();
  const bool reachable = net.connected() || net.softAPOpened;   // read before net.end()
  if(rebootDelay.wipe) {
    // No commit: it would rewrite what is being erased. fsLocked keeps file uploads out.
    fsLocked = true;
    net.end();
    recovery.factoryReset(rebootDelay.wipe == 1);
  }
  else {
    // Commits are deferred on loopTask: flush what is still pending before restarting.
    if(somfy.isDirty) somfy.commit();
    schedule.commit();
    scenes.commit();
    net.end();
  }
  FwInfo::proveBeforeReboot(reachable);
  ESP.restart();
}

void loop() {
  // Power-cut detection window: runs HERE, alongside the rest of the boot instead of behind a
  // blocking wait. No-op once closed (after BOOT_TIMEOUT). At the top of the loop, before the
  // restart path below: the indicator must be serviced at a steady rate.
  recovery.loopDetection();

  if (rebootDelay.reboot && (int32_t)(millis() - rebootDelay.rebootTime) >= 0) {
    if(settings.enableDebugLogs) {
      Serial.print("Rebooting after ");
      Serial.print(rebootDelay.rebootTime);
      Serial.println("ms");
    }
    rebootNow();
    return;
  }
  uint32_t timing = millis();

  // At the top of the loop and unconditional: this deferred switch-off is what makes blink()
  // non-blocking for its callers, including timing-critical RF transmission.
  statusLed.loop();

  net.loop();
  if (millis() - timing > 100) {
    DBG_PRINTF("Timing Net: %ldms\n", millis() - timing);
  }

  timing = millis();
  wdtReset();
  somfy.loop();

  if (millis() - timing > 100) {
    DBG_PRINTF("Timing Somfy: %ldms\n", millis() - timing);
  }

  timing = millis();
  wdtReset();
  // Independent of network connectivity: depends only on the local clock (synced by NTP, then
  // kept by the RTC between syncs).
  schedule.loop();
  scenes.loop();

  if (millis() - timing > 100) {
    DBG_PRINTF("Timing Schedule: %ldms\n", millis() - timing);
  }

  timing = millis();
  wdtReset();

  FwInfo::loopRollback(net.connected() || net.softAPOpened);
  AutoReboot::loop();

  if (net.connected() || net.softAPOpened) {
    // Connection census. BEFORE the baseline dump below, so the first [CONN] log line predates it
    // and proves the baseline was taken with zero clients.
    DiagConn::loop();
    wdtReset();
    // Heap BASELINE dump, once per boot. Taken here rather than at GOT_IP: setConnected() runs on
    // the Arduino/WiFi event task (wrong place for ~140 serial lines), and the delay lets SSDP, mDNS
    // and MQTT finish their startup allocations, which would otherwise blur the diff. Ideally before
    // any page load. No effect without `enableDebugLogs` (checked in dumpHeapBlocks).
    static uint32_t heapBaselineSince = 0;
    static bool heapBaselineDone = false;
    if (!heapBaselineDone && net.connected()) {
      if (heapBaselineSince == 0) heapBaselineSince = millis();
      else if ((int32_t)(millis() - heapBaselineSince) >= 3000) {
        heapBaselineDone = true;
        ConfigSettings::dumpHeapBlocks("post-boot network baseline");
      }
    }

    if (millis() - timing > 100) {
      DBG_PRINTF("Timing WebServer: %ldms\n", millis() - timing);
    }

    // No sockEmit.loop() here: net.loop() above already calls it on every pass (end of
    // NetManager::loop()).
    wdtReset();
    timing = millis();
  }

  if (rebootDelay.reboot && (int32_t)(millis() - rebootDelay.rebootTime) >= 0) rebootNow();
  wdtReset();
}
