// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <esp_chip_info.h>   // esp_chip_info(): not pulled in by esp_system.h on IDF 5
#include <esp_arduino_version.h>
#include <esp_ota_ops.h>
#include <esp_image_format.h>
#include "FwInfo.h"
#include "ConfigSettings.h"
#include "Sockets.h"

extern ConfigSettings settings;
extern SocketEmitter sockEmit;

std::atomic<bool> fsLocked{false};

// Variant and box are EXCLUSIVE: both boxes are 4 MB ESP32s on the common partition table and
// never get a second image.
#if defined(FW_ASSET_VARIANT) && (defined(HARDWARE_BOX_ETH) || defined(HARDWARE_BOX_WIFI))
  #error "FW_ASSET_VARIANT cannot be combined with a box: 4 MB ESP32 on the common table, one app image."
#endif
void FwInfo::boardToken(char *out, size_t len) {
  esp_chip_info_t ci;
  esp_chip_info(&ci);
  char carte[24] = "esp32";
  switch(ci.model) {
    case esp_chip_model_t::CHIP_ESP32S3: strlcpy(carte, "esp32s3", sizeof(carte)); break;
    case esp_chip_model_t::CHIP_ESP32C3: strlcpy(carte, "esp32c3", sizeof(carte)); break;
    // The enumerator does not exist in the core 2.x SDK. Without this case a C6 would ask for the
    // "esp32" image, an Xtensa binary that cannot boot on RISC-V.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
    case esp_chip_model_t::CHIP_ESP32C6: strlcpy(carte, "esp32c6", sizeof(carte)); break;
    case esp_chip_model_t::CHIP_ESP32C5: strlcpy(carte, "esp32c5", sizeof(carte)); break;
#endif
    case esp_chip_model_t::CHIP_ESP32:
      strlcpy(carte, psramFound() ? "esp32psram" : "esp32", sizeof(carte));
      break;
    default: strlcpy(carte, "esp32", sizeof(carte)); break;
  }
  #if defined(HARDWARE_BOX_ETH)
  snprintf(out, len, "%s_BOX_eth", carte);
  #elif defined(HARDWARE_BOX_WIFI)
  snprintf(out, len, "%s_BOX_wifi", carte);
  #elif defined(FW_ASSET_VARIANT)
  snprintf(out, len, "%s_" FW_ASSET_VARIANT, carte);
  #else
  strlcpy(out, carte, len);
  #endif
}

void FwInfo::rememberBoard() {
  char board[40], stored[40] = "";
  boardToken(board, sizeof(board));
  Preferences p;
  if(!p.begin("CFG", false)) return;
  if(p.isKey("fwBoard")) p.getString("fwBoard", stored, sizeof(stored));
  if(strcmp(board, stored) != 0) p.putString("fwBoard", board);
  p.end();
}

static struct {
  bool valid = false;
  char id[16] = "";
  char ver[8] = "";
  uint32_t used = 0, size = 0;
} installState;

void FwInfo::inspectInstall() {
  installState.valid = false;
  installState.id[0] = '\0';
  installState.ver[0] = '\0';
  installState.used = installState.size = 0;
  const esp_partition_t *install = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
  if(!install) return;
  installState.size = install->size / 1024;
  const esp_partition_pos_t pos = {install->address, install->size};
  esp_image_metadata_t meta;
  if(esp_image_verify(ESP_IMAGE_VERIFY_SILENT, &pos, &meta) != ESP_OK) return;
  installState.valid = true;
  installState.used = meta.image_len / 1024;
  static const char tag[] = FW_INSTALL_TAG;
  const size_t tlen = sizeof(tag) - 1;
  uint8_t buf[512];
  size_t matched = 0, got = 0, vlen = 0;
  bool slash = false;
  for(uint32_t off = 0; off < meta.image_len; off += sizeof(buf)) {
    size_t n = min((uint32_t)sizeof(buf), meta.image_len - off);
    if(esp_partition_read(install, off, buf, n) != ESP_OK) return;
    for(size_t i = 0; i < n; i++) {
      if(got == 12) {
        // "/1.0" after the id; absent from older images.
        char c = (char)buf[i];
        if(!slash && c == '/') { slash = true; continue; }
        if(slash && vlen < sizeof(installState.ver) - 1 && ((c >= '0' && c <= '9') || c == '.' || c == '+')) {
          installState.ver[vlen++] = c;
          installState.ver[vlen] = '\0';
          continue;
        }
        return;
      }
      if(matched == tlen) {
        // The bare prefix also appears in install mode (it searches for it): only the occurrence
        // followed by 12 hex characters is its id.
        bool hex = (buf[i] >= '0' && buf[i] <= '9') || (buf[i] >= 'a' && buf[i] <= 'f');
        if(hex) {
          installState.id[got++] = (char)buf[i];
          if(got == 12) installState.id[12] = '\0';
        }
        else { matched = buf[i] == (uint8_t)tag[0] ? 1 : 0; got = 0; }
      }
      else if(buf[i] == (uint8_t)tag[matched]) matched++;
      else matched = buf[i] == (uint8_t)tag[0] ? 1 : 0;
    }
  }
  if(got < 12) installState.id[0] = '\0';
}

bool FwInfo::selectInstallMode() {
  const esp_partition_t *install = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_FACTORY, nullptr);
  if(!install) return false;
  const esp_partition_pos_t pos = {install->address, install->size};
  esp_image_metadata_t meta;
  if(esp_image_verify(ESP_IMAGE_VERIFY_SILENT, &pos, &meta) != ESP_OK) return false;
  // Read BEFORE esp_ota_set_boot_partition, which erases otadata: an already validated firmware
  // records it so it revalidates itself on return (mark consumed by Recovery::beginDetection,
  // removed by install mode if it writes another image).
  const esp_partition_t *run = esp_ota_get_running_partition();
  esp_ota_img_states_t st;
  bool proven = !run || esp_ota_get_state_partition(run, &st) != ESP_OK || st != ESP_OTA_IMG_PENDING_VERIFY;
  if(esp_ota_set_boot_partition(install) != ESP_OK) return false;
  if(proven) {
    Preferences p;
    if(p.begin("rst_logic", false)) { p.putUChar("ok", 1); p.end(); }
  }
  return true;
}

// fwVersion, appVersion and checkForUpdate are read by the UI and the Home Assistant integration.
// The device does not know which version is published: the relay finds out.
void FwInfo::toJSON(JsonFormatter &json) {
  char board[40];
  boardToken(board, sizeof(board));
  json.addElem("board", board);
  // Partition table generation: the relay only offers images built for it (the /updateFirmware
  // marker would refuse the others anyway).
  json.addElem("layout", (uint8_t)FW_PARTITION_LAYOUT);
  json.addElem("checkForUpdate", settings.checkForUpdate);
  json.beginObject("fwVersion");
  settings.fwVersion.toJSON(json);
  json.endObject();
  json.beginObject("appVersion");
  settings.appVersion.toJSON(json);
  json.endObject();
  json.beginObject("install");
  json.addElem("valid", installState.valid);
  json.addElem("id", installState.id);
  json.addElem("ver", installState.ver);
  json.addElem("used", installState.used);
  json.addElem("size", installState.size);
  json.endObject();
}

// The Arduino core calls esp_ota_mark_app_valid_cancel_rollback() at boot unless this weak
// function (esp32-hal-misc.c, C linkage) returns true. The bootloader is built with
// CONFIG_BOOTLOADER_APP_ROLLBACK_ENABLE: without validation it reverts to the previous image.
extern "C" bool verifyRollbackLater() { return true; }

void FwInfo::loopRollback(bool reachable) {
  static bool settled = false;
  if(settled) return;
  const esp_partition_t *running = esp_ota_get_running_partition();
  esp_ota_img_states_t state;
  if(!running || esp_ota_get_state_partition(running, &state) != ESP_OK || state != ESP_OTA_IMG_PENDING_VERIFY) {
    // Already validated, or flashed over USB (otadata erased: no state): nothing to decide.
    settled = true;
    return;
  }
  if(!reachable || millis() < FW_PROVEN_AFTER_MS) return;
  if(esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) {
    Serial.println("New firmware proven: rollback cancelled");
    settled = true;
  }
}

void FwInfo::proveBeforeReboot(bool reachable) {
  const esp_partition_t *running = esp_ota_get_running_partition();
  esp_ota_img_states_t state;
  if(!reachable || !running || esp_ota_get_state_partition(running, &state) != ESP_OK || state != ESP_OTA_IMG_PENDING_VERIFY) return;
  if(esp_ota_mark_app_valid_cancel_rollback() == ESP_OK) Serial.println("New firmware proven by a requested restart");
}

void FwInfo::emit(uint8_t num) {
  JsonSockEvent *json = sockEmit.beginEmit("fwStatus");
  json->beginObject();
  toJSON(*json);
  json->endObject();
  sockEmit.endEmit(num);
}
