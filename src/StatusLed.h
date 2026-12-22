// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef STATUSLED_H
#define STATUSLED_H

#include <Arduino.h>

// Normal-operation status LED. Kept apart from the Recovery LED driver, whose full independence
// (no ConfigSettings, filesystem or network) is what makes it reliable when everything else is
// broken: both read the same NVS keys without sharing code. The wiring profile lives in Recovery.h.

// Flash length: long enough to be seen, short enough to tell two close commands apart.
#define LED_BLINK_MS 80
// Minimum gap between flashes, so the LED does not stay lit in a dense RF environment (reception
// fires for ANY frame in range, neighbours included). Only applies while the LED is on: once loop()
// has turned it off, LED_BLINK_MS is the real floor.
#define LED_BLINK_MIN_INTERVAL 150

class StatusLed {
  public:
    // Resolves pin and polarity (wiring profile on fixed boards, NVS on generic boards), then
    // takes over the output.
    void begin();
    void loop();
    // Applies a setting changed at runtime and releases the old pin cleanly: no reboot needed.
    void reconfigure();
    // No-op when no pin is configured: callers need not check.
    void blink();
    bool test(int8_t pin, bool activeLow, bool addressable, const char *color, uint8_t order);
    bool isEnabled() { return this->_pin >= 0; }
    // Read by the radio pin validation so the radio cannot take the LED pin (the reverse is
    // refused in WebNetwork.cpp).
    int8_t pin() const { return this->_pin; }
  private:
    int8_t _pin = -1;
    bool _activeLow = false;
    bool _addressable = false;
    bool _on = false;
    // Colour already scaled to the LED level, set once by _resolve() so the write path does not
    // parse hex on every flash. Zero-initialised because the scale lives in Recovery.h, which would
    // pull ESPAsyncWebServer.h and DNSServer.h into every unit including this header.
    uint8_t _colorActivity[3] = {0, 0, 0};
    uint8_t _colorOrder = 0;
    // Recovery drives the same pin during its detection window: the idle (off) state is written
    // once when the window closes, not on every loop.
    bool _idleAsserted = false;
    uint32_t _offAt = 0;
    uint32_t _lastBlink = 0;
    bool _testing = false;
    int8_t _tPin = -1;
    bool _tActiveLow = false;
    bool _tAddressable = false;
    uint8_t _tColor[3] = {0, 0, 0};
    uint8_t _tOrder = 0;
    uint8_t _tStep = 0;
    uint32_t _tNext = 0;
    volatile bool _tPending = false;
    void _testWrite(bool on);
    void _testLoop();
    void _testEnd();
    void _resolve();
    void _write(bool on);
};

extern StatusLed statusLed;

#endif
