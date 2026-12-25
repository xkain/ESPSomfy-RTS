// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef NetManager_h
#define NetManager_h

#include <Arduino.h>
#include <soc/soc_caps.h>

// Does this build speak wired Ethernet? One name for the whole code base instead of
// SOC_EMAC_SUPPORTED (a chip capability). Keep the two axes apart: SOMFY_HAS_ETHERNET for hardware,
// ESP_ARDUINO_VERSION_MAJOR / ESP_IDF_VERSION for API changes between cores.
#if SOC_EMAC_SUPPORTED
  #define SOMFY_HAS_ETHERNET 1
#else
  #define SOMFY_HAS_ETHERNET 0
#endif
#include <atomic>

#define CONNECT_TIMEOUT 20000
#define SSID_SCAN_INTERVAL 30000

// Per-channel time of the TARGETED scans in NetManager::loop() (known SSID, best BSSID). The Arduino
// default of 300 ms costs 4.2 s over 14 channels on the boot path. 120 ms is only valid for an
// ACTIVE scan (probe answered within milliseconds); a passive scan must wait for a beacon (102.4 ms
// by default) and would miss networks. Both callers are guarded by !settings.WIFI.hidden.
#define WIFI_SCAN_MS_PER_CHAN 120

// Per-channel time of the INVENTORY scans (/scanaps, ssidExists()). 120 ms was
// measured on hardware to be almost TWICE AS SLOW (7.8 s vs 4.3 s average on /scanaps) for the same
// APs. Cause not established; one lead is scanNetworks() hard-wiring scan_time.active.min to 100 ms,
// so a 100-120 window keeps the driver from cutting an empty channel short. Do not lower it without
// repeating that A/B measurement.
#define WIFI_SCAN_MS_PER_CHAN_INVENTORY 300

#define LINK_PROBE_MISSES 3
#define LISTEN_DELAY_MS 5000
#define LISTEN_FALLBACK_MS 30000

class NetManager {
protected:
  uint32_t lastEmit = 0;
  uint32_t lastMDNS = 0;
  int lastRSSI = 0;
  int lastChannel = 0;
  int linkSpeed = 0;
public:
  // Booleans grouped for packing.
  bool _connecting = false;
  bool ethStarted = false;
  bool wifiFallback = false;
  bool openingSoftAP = false;
  // Atomic: read by web handlers on async_tcp while written here on the main task (net.loop()).
  std::atomic<bool> softAPOpened{false};
  std::atomic<bool> apClosePending{false};
  std::atomic<bool> needsBroadcast{true};

  uint32_t lastWifiScan = 0;
  conn_types_t connType = conn_types_t::unset;
  conn_types_t connTarget = conn_types_t::unset;

  bool connected();
  bool connecting();
  void clearConnecting();
  conn_types_t preferredConnType();

  char ssid[33];
  char mac[18];

  int channel;
  int strength;
  int disconnected = 0;
  int connectAttempts = 0;
  uint32_t disconnectTime = 0;
  uint32_t connectStart = 0;
  uint32_t connectTime = 0;
  uint32_t connectedAt = 0;
  // 0 = AP closed. The AP never goes through setConnected(), so connectedAt does not cover it;
  // used for the network uptime reported to the UI.
  uint32_t apOpenedAt = 0;
  uint32_t linkProbeAt = 0;
  uint8_t linkMisses = 0;
  uint8_t linkMissLimit = LINK_PROBE_MISSES;
  bool linkArmed = false;
  bool listenersOpen = false;
  void watchLink();

  bool openSoftAP();
  // Lists the nearby networks BEFORE the AP opens: a scan takes the only radio off the AP channel
  // for seconds and some clients leave. Returns true while it runs.
  bool scanBeforeAP();
  uint8_t preScan = 0; // 0 = not started, 1 = running, 2 = done
  bool connect(conn_types_t ctype);
  bool connectWiFi(const uint8_t *bssid = nullptr, const int32_t channel = -1);
  bool connectWired();
  void setConnected(conn_types_t connType);
  // --- Wi-Fi SCAN lock, shared by every user ---
  // The ESP32 has ONE global scan state, used by /scanaps and WifiSettings::ssidExists() via
  // /connectwifi (both async_tcp, blocking 2-6 s) and by NetManager on the main task (async
  // scanNetworks(), scanComplete(), scanDelete()). Without a shared lock one can delete the results
  // another is reading.
  //
  // The main task MUST use waitMs = 0: no blocking network wait on loopTask. The caller just skips
  // its best-effort scan for this round.
  bool lockScan(uint32_t waitMs = portMAX_DELAY);
  void unlockScan();
  bool getStrongestAP(const char *ssid, uint8_t *bssid, int32_t *channel);
  bool changeAP(const uint8_t *bssid, const int32_t channel);
  void updateHostname();
  bool setup();
  void loop();
  void end();
  void emitSockets();
  void emitSockets(uint8_t num);
  void emitHeap(uint8_t num = 255);
  uint32_t getChipId();
  static void networkEvent(WiFiEvent_t event);
};
#endif
