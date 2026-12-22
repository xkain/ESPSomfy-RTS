// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <time.h>
#include <esp_timer.h>
#include "AutoReboot.h"
#include "ConfigSettings.h"
#include "Utils.h"
#include "FwInfo.h"
#include "SysDiag.h"
#include "Schedule.h"
#include "somfy/Somfy.h"
#include "somfy/RadioJobs.h"
#include "web/WebSystem.h"

extern ConfigSettings settings;
extern rebootDelay_t rebootDelay;
extern SomfyShadeController somfy;
extern ScheduleController schedule;

#define AR_HEAP_LOW_MS (10UL * 60 * 1000)
#define AR_TIME_WINDOW_MS (60UL * 60 * 1000)
#define AR_HEAP_ARM_S (60UL * 60)
#define AR_HEAP_REARM_S (6UL * 60 * 60)

static uint32_t s_lastTick = 0;
static uint32_t s_lowSince = 0;
static bool s_low = false;
static uint32_t s_timeDueSince = 0;
static bool s_timeDue = false;

static bool isQuiet() {
  if(radioJobs.pending() || fsLocked || WebSystem::installUploading) return false;
  for(uint8_t i = 0; i < SOMFY_MAX_SHADES; i++) {
    SomfyShade &s = somfy.shades[i];
    if(s.getShadeId() != 255 && !s.isIdle()) return false;
  }
  for(uint8_t i = 0; i < SOMFY_MAX_SCHEDULES; i++)
    if(schedule.schedules[i].verifyAttemptsLeft) return false;
  return true;
}

static bool timeSlotNow() {
  time_t now = time(nullptr);
  if(now < 1700000000) return false;
  struct tm lt;
  localtime_r(&now, &lt);
  if(lt.tm_hour != settings.arHour || lt.tm_min != settings.arMinute) return false;
  uint64_t upS = esp_timer_get_time() / 1000000ULL;
  return upS >= (uint64_t)settings.arDays * 86400ULL - 82800ULL;
}

void AutoReboot::loop() {
  uint32_t now = millis();
  if(now - s_lastTick < 1000) return;
  s_lastTick = now;
  if(settings.arMode == 0 || rebootDelay.reboot) {
    s_low = s_timeDue = false;
    return;
  }
  uint32_t largest = 0;
  prevent_cause_t cause = prevent_cause_t::none;
  if(settings.arMode == 1) {
    s_low = false;
    if(!s_timeDue && timeSlotNow()) { s_timeDue = true; s_timeDueSince = now; }
    if(s_timeDue && now - s_timeDueSince > AR_TIME_WINDOW_MS) {
      s_timeDue = false;
      Serial.println("[AUTOREBOOT] no quiet moment within the hour, slot skipped");
    }
    if(s_timeDue) cause = prevent_cause_t::time;
  }
  else {
    s_timeDue = false;
    largest = ESP.getMaxAllocHeap();
    uint64_t upS = esp_timer_get_time() / 1000000ULL;
    uint32_t armS = SysDiag::bootPreventive() == prevent_cause_t::heap ? AR_HEAP_REARM_S : AR_HEAP_ARM_S;
    if(upS < armS || largest >= (uint32_t)settings.arHeapKb * 1024) s_low = false;
    else if(!s_low) { s_low = true; s_lowSince = now; }
    if(s_low && now - s_lowSince >= AR_HEAP_LOW_MS) cause = prevent_cause_t::heap;
  }
  if(cause == prevent_cause_t::none || !isQuiet()) return;
  if(!largest) largest = ESP.getMaxAllocHeap();
  Serial.printf("[AUTOREBOOT] %s, largest free block %u bytes\n",
    cause == prevent_cause_t::time ? "fixed time" : "low memory", (unsigned)largest);
  SysDiag::notePreventive(cause, (uint16_t)(largest / 1024));
  rebootDelay.rebootTime = now + 500;
  rebootDelay.reboot = true;
}
