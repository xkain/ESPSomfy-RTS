// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <ArduinoJson.h>
#include <Arduino.h>
// No <ETH.h> here: this header is included almost everywhere, and on a chip without EMAC
// (ESP32-C6) core 3.x's <ETH.h> provides neither eth_clock_mode_t nor ETH_PHY_LAN8720 (both sit
// behind CONFIG_ETH_USE_ESP32_EMAC).
//
// The four pin values below come from the board variant (pins_arduino.h, pulled in by
// <Arduino.h>) when it defines them -- wt32-eth01 sets ETH_PHY_ADDR 1 and ETH_PHY_POWER 16; the
// fallbacks only serve boards that say nothing. Core 3.x dropped its own defaults.
#ifndef ETH_PHY_ADDR
#define ETH_PHY_ADDR 0
#endif
#ifndef ETH_PHY_POWER
#define ETH_PHY_POWER -1
#endif
#ifndef ETH_PHY_MDC
#define ETH_PHY_MDC 23
#endif
#ifndef ETH_PHY_MDIO
#define ETH_PHY_MDIO 18
#endif
#ifndef configsettings_h
#define configsettings_h
#include "web/WResp.h"
#include <Preferences.h>
// A local build adds the commit to it, see resolve_firmware_version() in tools/build_data_image.py.
#define FW_VERSION "v3.0.0"
// Precedes FW_VERSION in the image: install mode reads the installed firmware version there, the
// app descriptor only carries the ESP-IDF version.
#define FW_VERSION_PREFIX "ESPSomfyRTS-VER/"
// Precedes the install-mode identifier in its image (hash of its sources, see
// install/main_contract.py): the main firmware reads which one is in place.
#define FW_INSTALL_TAG "ESPSomfyRTS-INSTALL/"
// GitHub tag this build's assets come from: build.yaml injects "dev" for the development
// pre-release, whose FW_VERSION (v3.0.0-<sha>) is not an existing tag.
#ifndef FW_RELEASE_TAG
#define FW_RELEASE_TAG FW_VERSION
#endif

// --- NVS access: TWO invariants ---
//
// 1. ONE `Preferences` INSTANCE PER SCOPE, never a shared global. A Preferences object holds a
//    single handle: shared between namespaces and used from loopTask and async_tcp (which really
//    run in parallel on two cores), one task's `pref.end()` closes the handle the other is using
//    (`nvs_set_u8 fail: ... INVALID_HANDLE`). The ESP-IDF NVS API locks internally, so separate
//    handles are enough -- no lock needed. Declare the instance in the function that uses it.
//
// 2. ALWAYS CHECK THE RETURN OF put*(), or a setting can fail to persist silently while the UI
//    reports success.
//
//    TRAP: `Preferences::putString()` returns `strlen(value)`, so 0 for an empty string --
//    indistinguishable from a failure, while an empty username or password is legitimate.
//    `nvsPutOk()` below makes the distinction; never test `putString(...) > 0` directly.
[[maybe_unused]] static inline bool nvsPutOk(size_t written, const char *value) {
  return written > 0 || (value != nullptr && value[0] == '\0');
}
[[maybe_unused]] static inline bool nvsPutOk(size_t written) { return written > 0; }
// Arduino String overload (IPSettings::save() persists IPAddress::toString()).
[[maybe_unused]] static inline bool nvsPutOk(size_t written, const String &value) {
  return written > 0 || value.length() == 0;
}

// Partition TABLE generation, independent of FW_VERSION. Bump it ONLY when a partitions_*.csv
// changes (offsets, sizes, variant added or removed): Update never rewrites the table, so such a
// change needs a USB flash. Each generation is described in KNOWN_LAYOUTS
// (tools/check_partition_layout.py), which breaks the build if a .csv moves without this number.
#define FW_PARTITION_LAYOUT 6

// Marker install mode requires in every image it receives: a binary built for another table is
// refused. /loginContext keeps this literal in the image, and check_image_header.py breaks the
// build if it disappears -- otherwise no update would get through.
#define _FW_STR2(x) #x
#define _FW_STR(x) _FW_STR2(x)
#define FW_IMAGE_MARKER "ESPSomfyRTS-PART/" _FW_STR(FW_PARTITION_LAYOUT) "/"
// Logging gated by settings.enableDebugLogs. Boot messages and critical errors use Serial
// directly; anything that repeats in normal operation (per request, per loop, per RF frame) goes
// through these macros. Each unit using them needs `extern ConfigSettings settings;` in scope.
#define DBG_PRINT(...) do { if (settings.enableDebugLogs) Serial.print(__VA_ARGS__); } while(0)
#define DBG_PRINTLN(...) do { if (settings.enableDebugLogs) Serial.println(__VA_ARGS__); } while(0)
#define DBG_PRINTF(...) do { if (settings.enableDebugLogs) Serial.printf(__VA_ARGS__); } while(0)
enum class conn_types_t : byte {
    unset = 0x00,
    wifi = 0x01,
    ethernet = 0x02,
    ethernetpref = 0x03,
    ap = 0x04
};

enum DeviceStatus {
  DS_OK = 0,
  DS_ERROR = 1,
  DS_FWUPDATE = 2
};
// Values of ConfigSettings::headerMobileDisplay, which is stored as a raw uint8_t.
enum header_mobile_display_t : uint8_t {
  HMD_ALL = 0,
  HMD_NET_ONLY = 1,
  HMD_UPTIME_ONLY = 2,
  HMD_NONE = 3
};
struct restore_options_t {
  bool settings = false;
  bool shades = false;
  bool network = false;
  bool transceiver = false;
  bool repeaters = false;
  bool listeners = false;
  bool mqtt = false;
  void fromJSON(JsonObject &obj);
};
struct appver_t {
  char name[24] = ""; // up to "v3.0.100-a1b2c3d-dirty"
  uint8_t major = 0;
  uint8_t minor = 0;
  uint8_t build = 0;
  // Not part of any file format: only `fwVersion.name` is persisted, this struct is never
  // written field by field.
  char suffix[16] = "";
  void parse(const char *ver);
  void toJSON(JsonFormatter &json);
  void toJSON(JsonSockEvent *json);
  int8_t compare(appver_t &ver);
  void copy(appver_t &ver);
};
class BaseSettings {
  public:
    bool fromJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
    bool parseIPAddress(JsonObject &obj, const char *prop, IPAddress *);
    bool parseValueString(JsonObject &obj, const char *prop, char *dest, size_t size);
    // For secrets (passwords, PIN): a missing OR empty value leaves the field unchanged. The client
    // never receives the existing secret, so empty means "not retyped", not "clear it".
    bool parseSecretString(JsonObject &obj, const char *prop, char *dest, size_t size);
    int parseValueInt(JsonObject &obj, const char *prop, int defVal);
    double parseValueDouble(JsonObject &obj, const char *prop, double defVal);
    bool save();
    bool load();
};
class NTPSettings: BaseSettings {
  public:
    char ntpServer[65] = "pool.ntp.org";
    #if defined(HARDWARE_BOX_ETH) || defined(HARDWARE_BOX_WIFI)
    char posixZone[64] = "CET-1CEST-2,M3.5.0/02:00:00,M10.5.0/03:00:00";
    #else
    char posixZone[64] = "UTC0";
    #endif
    bool fromJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
    bool apply();
    bool begin();
    bool save();
    bool load();
    void print();
};
class WifiSettings: BaseSettings {
  public:
    WifiSettings();
    bool roaming = false;
    bool hidden = false;
    char ssid[65] = "";
    char passphrase[65] = "";
    // WPA2 password of the fallback access point. EMPTY by default, so the AP is open: a factory
    // password shared by every device is no secret and locks out the user who just flashed it;
    // an unconfigured device has nothing to protect. A non-empty value must be 8 to 63 chars.
    char apPassword[65] = "";
    bool begin();
    bool fromJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
    bool ssidExists(const char *ssid);
    bool save();
    bool load();
    void print();
};
class EthernetSettings: BaseSettings {
  public:
    EthernetSettings();
    #if defined(HARDWARE_BOX_ETH)
    uint8_t boardType = 1;
    #else
    uint8_t boardType = 0;
    #endif
    // Core enum indices, NOT eth_phy_type_t / eth_clock_mode_t themselves (missing on a chip
    // without EMAC, see the top of this file). Cast only at ETH.begin() in
    // NetManager::connectWired(); stored as one byte in NVS and in the config file, where 0/0 means
    // ETH_PHY_LAN8720 and ETH_CLOCK_GPIO0_IN.
    //
    // TRAP: these indices are only stable on core 2.x. From IDF 5.4, core 3.x inserts
    // ETH_PHY_GENERIC at the head of the enum (ETH_PHY_LAN8720 becomes 1). Moving the classic ESP32
    // to core 3.x means translating stored values, and the indices the web UI sends. The C6 has no
    // EMAC, so none of these PHYs exist there.
    uint8_t phyType = 0;
    uint8_t CLKMode = 0;
    int8_t phyAddress = ETH_PHY_ADDR;
    int8_t PWRPin = ETH_PHY_POWER;
    int8_t MDCPin = ETH_PHY_MDC;
    int8_t MDIOPin = ETH_PHY_MDIO;
    
    bool begin();
    bool fromJSON(JsonObject &obj);
    bool toJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
    bool load();
    bool save();
    void print();
    bool usesPin(uint8_t pin);
};
class IPSettings: BaseSettings {
  public:
    IPSettings();
    bool dhcp = true;
    IPAddress ip;
    IPAddress subnet = IPAddress(255,255,255,0);
    IPAddress gateway = IPAddress(0,0,0,0);
    IPAddress dns1 = IPAddress(0,0,0,0);
    IPAddress dns2 = IPAddress(0,0,0,0);
    bool begin();
    bool fromJSON(JsonObject &obj);
    bool toJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
    bool load();
    bool save();
    void print();
};
enum class security_types : byte {
  None = 0x00,
  PinEntry = 0x01,
  Password = 0x02
};
enum class security_permissions : byte {
  ConfigOnly = 0x01
};
class SecuritySettings: BaseSettings {
  public:
    security_types type = security_types::None;
    char username[33] = "";
    char password[33] = "";
    char pin[5] = "";
    uint8_t permissions = 0;
    bool begin();
    bool save();
    bool load();
    void print();
    bool toJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
    bool fromJSON(JsonObject &obj);
};
class MQTTSettings: BaseSettings {
  public:
    bool enabled = false;
    bool pubDisco = false;
    char hostname[65] = "ESPSomfyRTS";
    // CONSTANT, not a setting: this firmware only speaks plain MQTT (MQTTClass::connect() uses a
    // bare WiFiClient and never reads this). A settable field would suggest an encrypted link
    // while the broker credentials go out in clear; being const, no path (old backup, forged
    // /connectmqtt payload, value already in NVS) can write it.
    //
    // Offering TLS again means implementing it, at ~34 KB of heap held for the whole connection.
    // Still emitted in JSON so the payload shape stays stable.
    static const char *const protocol;
    uint16_t port = 1883;
    char username[33] = "";
    char password[33] = "";
    char rootTopic[65] = "";
    char discoTopic[65] = "homeassistant";
    // Client id sent to the broker. Empty = fallback to "client-<mac>", unique per device.
    char clientId[65] = "";
    // The root topic is the ONLY thing scoping this device on the broker: empty, makeTopic() would
    // publish and subscribe at the broker root, where any publisher could drive the devices.
    // Also rejects wildcards (`+`, `#`, which widen a subscription), a leading `/` or `$` (empty
    // level, broker-reserved space) and control characters.
    static bool isValidRootTopic(const char *topic);
    // Fills an empty root topic with a stable default derived from the device id. Returns true if
    // the value changed, so the caller knows it must persist it.
    bool ensureRootTopic();
    bool begin();
    bool save();
    bool load();
    void toJSON(JsonFormatter &json);
    bool fromJSON(JsonObject &obj);
};
// Mapping to the legacy uint8_t language enum (0=en,1=fr,2=de,3=es), used only to migrate old NVS
// values (ConfigSettings::load()) and by shades.cfg (ConfigFile.cpp), which stores one byte. The
// in-memory value is the ISO code (ConfigSettings::language).
void langIndexToCode(uint8_t idx, char *dest, size_t destSize);
uint8_t langCodeToIndex(const char *code);

class ConfigSettings: BaseSettings {
  public:
    static void printAvailHeap();
    // Per-region summary of the MALLOC_CAP_8BIT heap, between labelled BEGIN/END lines. A reference
    // call (right after network boot) diffed against one in a degraded state shows what fragments
    // the heap (ESP.getMaxAllocHeap() far below the free total), hence one function and one
    // output format for both. Only with `enableDebugLogs`.
    static void dumpHeapBlocks(const char *label);
    // Low-water tracer of the async_tcp task stack. Prints ONLY on a new minimum, naming the path
    // that just ran -- what you need before shrinking CONFIG_ASYNC_TCP_STACK_SIZE. The high-water
    // mark is monotonic, so calling after the fact misses nothing. Rarely prints, hence not gated
    // by enableDebugLogs.
    static void reportAsyncTcpStackLow(const char *label);
    char serverId[10] = "";
    char hostname[32] = "ESPSomfyRTS";
    char chipModel[10] = "ESP32";
    char hardwareProfile[15];
    char accentColor[8] = "#1a5fb4";
    char catColors[36] = "";
    uint8_t themeMode = 0;
    conn_types_t connType = conn_types_t::unset;
    appver_t fwVersion;
    appver_t appVersion;
    bool ssdpBroadcast = true;
    bool checkForUpdate = true;
    bool swShowGpio = false;
    bool enableDebugLogs = false;
    // Status LED. BOX profiles have fixed wiring and ignore pin and polarity in favour of the
    // Recovery.h constants, so a bogus value (e.g. a backup from a generic board) cannot turn off
    // or hijack a known-good box LED. Only the GENERIC profile reads them.
    // -1 = no LED wired (default); ledActiveLow inverts the on level.
    int8_t ledPin = -1;
    bool ledActiveLow = false;
    // ADDRESSABLE LED (WS2812 and compatible) instead of a plain level output; many compact boards
    // only have that (e.g. Waveshare ESP32-C6-Zero: WS2812 on GPIO8, which digitalWrite() cannot
    // drive). Makes ledActiveLow meaningless; the UI hides it when this is on.
    bool ledAddressable = false;
    // Activity colour, ONLY for an addressable LED (the UI hides it otherwise). #rrggbb like
    // accentColor, so <input type="color"> takes it as is.
    //
    // Each component is scaled linearly to LED_ADDRESSABLE_LEVEL (Recovery.h): hue and relative
    // intensity are kept, and full scale, which dazzles up close, stays out of reach.
    //
    // White default: equal components, so independent of the pixel byte order.
    //
    // No idle colour: the LED is always off when idle. A settable one could mimic the boot and
    // recovery blue, or the activity colour, and hide what the LED says. The boot/recovery colour
    // is hard-wired in Recovery.h: that LED is the only feedback left when everything else is
    // broken, a setting must not be able to turn it off.
    char ledColorActivity[8] = "#ffffff";
    // Pixel byte order: 0 = GRB (standard WS2812B, default), 1 = RGB. The firmware cannot detect
    // it, and many cheap "WS2812" boards are wired RGB (the Waveshare ESP32-C6-Zero is one).
    // White and the recovery blue look the same in both orders (see ledPixelWrite, Recovery.h).
    uint8_t ledColorOrder = 0;
    // Short blink on every burst sent and every frame received. Global, not per device: the
    // sender of a received frame is often unknown (a neighbour's remote).
    bool ledRfBlink = false;
    // Dashboard/header preferences. Unlike theme, accent colour or haptic/visual feedback
    // (client-only, see General.getFeedbackPrefs()), these must follow the user across browsers
    // and devices, so they live in NVS via /setgeneral, not in localStorage.
    // Header items at mobile width: see header_mobile_display_t.
    uint8_t headerMobileDisplay = 0;
    // Header dot showing RTS radio activity or a device/group moving -- on-screen counterpart of
    // the ledRfBlink LED, for devices without one or in addition to it.
    bool showRadioActivity = false;
    // Movement indicator on dashboard cards (data-show-movement, overlays.css). On by default,
    // unlike showRadioActivity: it is the cards' normal behaviour, the option removes it.
    bool showMovementIndicator = true;
    // Compact dashboard cards: bit 0 = groups (one line), bit 1 = devices (no scene).
    uint8_t dashCompact = 0;
    uint8_t dashOrder = 0;
    uint8_t sidebarMode = 0;
    uint8_t dashLayout = 4;
    uint32_t dashHideS = 0;
    uint16_t dashHideG = 0;
    char homeName[21] = "";
    // Position for sunrise/sunset (SunCalc). "Not set" sentinel: geoLat = 99.0, outside -90..90,
    // rather than NaN, which is not a JSON number. fromJSON() rounds to 2 decimals (~1.1 km)
    // before saving: enough for minute precision, and kinder to privacy.
    float geoLat = 99.0f;
    float geoLon = 0.0f;
    bool hasGeoPosition() { return this->geoLat >= -90.0f && this->geoLat <= 90.0f; }
    uint8_t arMode = 0;
    uint8_t arHour = 3;
    uint8_t arMinute = 30;
    uint8_t arDays = 7;
    uint8_t arHeapKb = 16;
    void clampAutoReboot();
    void clearDashHide(bool group, uint8_t id);
    uint8_t status;
    // ISO language code ("en", "fr"). See langIndexToCode()/langCodeToIndex() for shades.cfg and
    // the migration of old NVS values.
    #if defined(HARDWARE_BOX_ETH) || defined(HARDWARE_BOX_WIFI)
    char language[8] = "fr";
    #else
    char language[8] = "en";
    #endif
    // Language picked in AP mode (no Internet route), waiting to be downloaded once the device is
    // online (see checkPendingLangApplied, 10-core-utils.js). Transient queue state, not a
    // preference: absent from backups and from fromJSON(), only changed through /setPendingLang.
    char pendingLang[8] = "";
    // First-run wizard: true once finished OR skipped. While false and in AP mode, the UI shows
    // the wizard instead of the dashboard (see /setOnboardingDone).
    bool onboardingDone = false;
    IPSettings IP;
    WifiSettings WIFI;
    EthernetSettings Ethernet;
    NTPSettings NTP;
    MQTTSettings MQTT;
    SecuritySettings Security;
    bool requiresAuth();
    bool fromJSON(JsonObject &obj);
    bool toJSON(JsonObject &obj);
    void toJSON(JsonFormatter &json);
    bool begin();
    bool save();
    bool load();
    void print();
    void emitSockets(uint8_t num);
    bool getAppVersion();
};
#endif
