// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef RECOVERY_H
#define RECOVERY_H

#include <Arduino.h>
#if !defined(ESP_ARDUINO_VERSION_MAJOR) || (ESP_ARDUINO_VERSION_MAJOR < 3)
#include <driver/rmt.h>   // rmt_set_gpio(), see ledPixelWrite()
#endif

// Successive power cuts (each one within the BOOT_TIMEOUT window of the previous boot) that lead
// to Install mode.
#define RECOVERY_CYCLES 3
#define BOOT_TIMEOUT 5000

// --- LED CONFIGURATION PER BOX ---
// These constants describe WIRING, not a preference. On the boxes they are authoritative and win
// over NVS (LED_PROFILE_FIXED): a bogus stored value -- typically a backup from a generic board
// restored on a box -- must not be able to turn off or hijack the LED of known-good hardware.
// On generic boards the user wires what they want: pin and polarity come from NVS and default to
// "no LED". StatusLed.h reuses these same constants.
#if defined(HARDWARE_BOX_ETH)
// Ethernet box (WT32-ETH01) -- active low
#define LED_PROFILE_PIN        5
#define LED_PROFILE_ACTIVE_LOW true
#define LED_PROFILE_FIXED      1

#elif defined(HARDWARE_BOX_WIFI)
// Wi-Fi box (ESP32 D1 Mini) -- active high
#define LED_PROFILE_PIN        2
#define LED_PROFILE_ACTIVE_LOW false
#define LED_PROFILE_FIXED      1

#else
// Generic boards: nothing wired by default, everything comes from the settings.
#define LED_PROFILE_PIN        -1
#define LED_PROFILE_ACTIVE_LOW false
#define LED_PROFILE_FIXED      0
#endif

// Level of the three channels of a lit ADDRESSABLE LED. Low on purpose: a full-scale WS2812 is
// dazzling up close. R=G=B also makes the byte ORDER irrelevant -- several boards wire RGB where
// the standard WS2812 expects GRB, and the firmware has no way to guess.
// Defined here rather than in StatusLed.h: both indicators light the SAME LED, and two diverging
// levels would be visible when switching from recovery to normal operation.
#define LED_ADDRESSABLE_LEVEL 24

// Colour of the BOOT and RECOVERY indicator on an addressable LED. Blue rather than white, to tell
// these phases apart from normal operation (off when idle, activity colour from
// ConfigSettings::ledColorActivity).
// Hard-wired and NOT configurable on purpose: this indicator is the only feedback left when nothing
// else works, and a setting could turn it off -- or be unreadable itself, since it lives in the
// configuration being repaired. Steady during the boot window, fast blinking for 1.5 s before
// switching to Install mode.
#define LED_RECOVERY_R 0
#define LED_RECOVERY_G 0
#define LED_RECOVERY_B LED_ADDRESSABLE_LEVEL

// Addressable pixel write, independent of the core version. BOTH indicators go through here
// (StatusLed::_write and Recovery::_led); it is the only place in the project that touches RMT.
//
// The branch is required: the project builds on two cores and neither name covers both.
// rgbLedWrite() is absent from core 2.0.17 (espressif32@6.8.1, eight of the nine environments);
// neopixelWrite() is [[deprecated]] in core 3.x. Only the esp32c6 environment uses pioarduino and
// thus core 3.x (see platformio.ini).
//
// The pin is passed as is. Both cores remap RGB_BUILTIN to the onboard LED pin, but RGB_BUILTIN is
// SOC_GPIO_PIN_COUNT + n (39 on C6, 97 on S3): a real GPIO number cannot hit it by accident.
//
// Core 2.0.17 attaches the pin to RMT on the FIRST neopixelWrite() only, and any pinMode() detaches
// it: hence rmt_set_gpio() before each write. Channel 0 because nothing else here allocates one.
// Core 3.x re-inits per pin.
// Pixel byte order. PREFIXED names: core 3.x already defines LED_COLOR_ORDER_RGB and friends in
// esp32-hal-rgb-led.h, and reusing them would pull in an enum that does not exist on core 2.0.17.
#define LED_PIXEL_ORDER_GRB 0
#define LED_PIXEL_ORDER_RGB 1

static inline void ledPixelWrite(uint8_t pin, uint8_t r, uint8_t g, uint8_t b,
                                 uint8_t order = LED_PIXEL_ORDER_GRB) {
  // BOTH cores send the bytes in GRB order (hard-wired in 2.0.17, RGB_BUILTIN_LED_COLOR_ORDER in
  // 3.x, whose default is GRB and which no variant used here redefines). For an RGB-wired pixel,
  // SWAPPING the first two arguments is enough. rgbLedWriteOrdered() would do it cleanly but only
  // exists on core 3.x; this swap works on all nine environments.
  // White (equal channels) and pure blue (red and green at zero) are the same in both orders.
  if(order == LED_PIXEL_ORDER_RGB) { uint8_t t = r; r = g; g = t; }
  #if defined(ESP_ARDUINO_VERSION_MAJOR) && (ESP_ARDUINO_VERSION_MAJOR >= 3)
  rgbLedWrite(pin, r, g, b);
  #else
  rmt_set_gpio(RMT_CHANNEL_0, RMT_MODE_TX, (gpio_num_t)pin, false);
  neopixelWrite(pin, r, g, b);
  #endif
}
// ------------------------------------------------

// What factoryReset() erases. Everything is false by default.
struct RecoveryTargets {
  bool network = false;       // WIFI + IP + ETH + connType
  bool security = false;      // SEC + API token
  bool radio = false;
  bool system = false;        // MQTT + NTP + general settings (except network and debug)
  bool shades = false;        // devices/groups/rooms (NVS Shades + config files)
  bool schedules = false;     // /schedules.cfg -- set together with shades
  bool langs = false;         // downloaded language packs
  bool rollingCodes = false;  // NVS ShadeCodes -- desyncs paired motors
  bool factory = false;       // full NVS erase + config files
  bool enableDebugLogs = false;
};

class Recovery {
  public:
    // Increments the cycle counter and arms the visual feedback. DOES NOT BLOCK: the rest of the
    // boot (filesystem mount, settings load) runs DURING the detection window.
    void beginDetection();
    // Does not block: the decision is made in beginDetection(); the BOOT_TIMEOUT window only delays
    // the counter reset ("the device ran without a power cut"). loopDetection() services it.
    void endDetection();
    // Services the detection window from the main loop, then closes it (cycle counter reset,
    // indicator handed back to StatusLed). No-op once closed.
    // Both drive the same pin meanwhile: StatusLed does not write while isDetecting() is true and
    // sets its idle state on the first loop pass after the window closes.
    void loopDetection();
    // Closes the window immediately. Call only from the deliberate restart path of loop(): without
    // it, a restart requested during the window would leave the cycle counter incremented, and
    // three in a row would open Install mode without any power cut.
    void closeDetection() { this->_finishDetection(); }
    // True while the detection window runs, so StatusLed does not overwrite the boot indicator.
    // Also true BEFORE beginDetection(), which is correct: nothing should write then either.
    bool isDetecting() const { return !this->_detectClosed; }
    // Reset requested from the normal UI (/factoryReset), right before ESP.restart().
    // keepNetwork keeps what is needed to reach the device at the same address, and the radio.
    void factoryReset(bool keepNetwork);
  private:
    // Resolved at the very start of beginDetection(), so BEFORE settings.begin(): read directly
    // through Preferences, like the cycle counter.
    int8_t _ledPin = -1;
    bool _ledActiveLow = false;
    // LED type, read from the same NVS key as StatusLed. Without it the recovery indicator stays
    // dark on an addressable pixel board -- where blinking is the ONLY proof the three power cuts
    // were counted.
    bool _ledAddressable = false;
    // Current indicator state: an addressable pixel cannot be read back (RMT owns the output), so
    // it is stored. Works the same for a level output.
    bool _ledOn = false;
    int _cycle = 0;
    bool _detectClosed = false;
    uint32_t _detectStart = 0;
    uint32_t _lastBlink = 0;
    void _apply(const RecoveryTargets &t);
    void _resolveLed();
    void _led(bool on);
    void _serviceLed();
    void _finishDetection();
};

extern Recovery recovery;

#endif
