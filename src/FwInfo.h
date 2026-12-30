// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef FWINFO_H
#define FWINFO_H
#include <Arduino.h>
#include <atomic>
#include "web/WResp.h"

// The device downloads nothing: the browser or Home Assistant reads the release catalog on the
// Pages site and sends the image to /updateFirmware. This module only exposes what those relays
// need to know about the device.

// Write lock of the main filesystem: every async LittleFS writer
// (/restore, /updateShadeConfig, /uploadLang) must set it itself; readers test it. See the
// "lock then drain" pattern of Web::waitForFileReaders().
extern std::atomic<bool> fsLocked;

namespace FwInfo {
  // Board token of the asset names (esp32, esp32psram, esp32c6, esp32_BOX_eth...): the relay
  // uses it to pick the image to send.
  void boardToken(char *out, size_t len);
  // Copies the token to NVS (CFG/fwBoard) when it changed: install mode cannot recompute it (box
  // suffix fixed at compile time) and reads the file name to offer from there.
  void rememberBoard();
  // Makes install mode (factory partition) bootable if present and intact. False otherwise: the
  // reboot would land on an empty partition.
  bool selectInstallMode();
  // Reads the install partition: valid complete image, and the id after FW_INSTALL_TAG. Called at
  // boot and after /updateInstall; toJSON() publishes the result.
  void inspectInstall();
  void toJSON(JsonFormatter &json);
  // fwStatus socket event, to one client (num) or to all (255).
  void emit(uint8_t num = 255);
  // Automatic rollback: a freshly installed firmware boots "pending verify" and is only validated
  // after FW_PROVEN_AFTER_MS running with access possible (network or AP). A reboot before that
  // (crash, power cut) makes the bootloader start the rescue firmware. Call on every loop().
  void loopRollback(bool reachable);
  // A requested restart is not a crash: validates a reachable firmware without waiting. Call last,
  // so that a crash while saving still counts.
  void proveBeforeReboot(bool reachable);
}
#define FW_PROVEN_AFTER_MS 60000UL
#endif
