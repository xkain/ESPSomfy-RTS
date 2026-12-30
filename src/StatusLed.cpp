// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include "ConfigSettings.h"
#include "Recovery.h"   // LED_PROFILE_*, LED_ADDRESSABLE_LEVEL, ledPixelWrite(), recovery
#include "somfy/Somfy.h"      // somfyPinInUse()
#include "StatusLed.h"
#include "Utils.h"   // isUsableOutputPin()

extern ConfigSettings settings;

StatusLed statusLed;

// Linear scaling (x * LED_ADDRESSABLE_LEVEL / 255) keeps hue and relative intensity while full
// brightness, dazzling up close, stays out of reach. An invalid string gives black, not a fallback
// colour.
static void parseLedColor(const char *hex, uint8_t out[3]) {
  out[0] = out[1] = out[2] = 0;
  if(!hex) return;
  if(*hex == '#') hex++;
  if(strlen(hex) != 6) return;
  for(uint8_t i = 0; i < 6; i++)
    if(!isxdigit((unsigned char)hex[i])) return;
  char buf[3] = {0, 0, 0};
  for(uint8_t i = 0; i < 3; i++) {
    buf[0] = hex[i * 2];
    buf[1] = hex[i * 2 + 1];
    out[i] = (uint8_t)((strtoul(buf, nullptr, 16) * LED_ADDRESSABLE_LEVEL) / 255);
  }
}

void StatusLed::_resolve() {
  #if LED_PROFILE_FIXED
  // Fixed boards: the wiring wins, settings are ignored (and hidden in the UI). Their LED is a
  // plain level output; none has an addressable LED.
  this->_pin = LED_PROFILE_PIN;
  this->_activeLow = LED_PROFILE_ACTIVE_LOW;
  this->_addressable = false;
  this->_colorActivity[0] = this->_colorActivity[1] = this->_colorActivity[2] = LED_ADDRESSABLE_LEVEL;
  this->_colorOrder = LED_PIXEL_ORDER_GRB;
  #else
  this->_pin = settings.ledPin;
  this->_activeLow = settings.ledActiveLow;
  this->_addressable = settings.ledAddressable;
  parseLedColor(settings.ledColorActivity, this->_colorActivity);
  this->_colorOrder = settings.ledColorOrder;
  // Safety net beyond the check in WebNetwork::handleSetGeneral: the value may come from a
  // restored backup or clash with a radio pin changed later. Driving a radio pin breaks it silently.
  if(this->_pin >= 0 && !isUsableOutputPin(this->_pin)) {
    Serial.printf("Status LED disabled: GPIO%d cannot be used as an output\n", this->_pin);
    this->_pin = -1;
  }
  const char *owner = nullptr;
  if(somfyPinInUse(this->_pin, &owner)) {
    Serial.printf("Status LED disabled: GPIO%d already used by %s\n", this->_pin, owner ? owner : "?");
    this->_pin = -1;
  }
  #endif
}
void StatusLed::_write(bool on) {
  if(this->_pin < 0) return;
  if(this->_addressable) {
    // ledPixelWrite (Recovery.h) hides the API name difference between the project's two cores.
    // Byte order matters for any non-white colour and the pixel protocol cannot report it, hence
    // _colorOrder.
    static const uint8_t off[3] = {0, 0, 0};
    const uint8_t *c = on ? this->_colorActivity : off;
    ledPixelWrite((uint8_t)this->_pin, c[0], c[1], c[2], this->_colorOrder);
  }
  else digitalWrite(this->_pin, (on != this->_activeLow) ? HIGH : LOW);
  this->_on = on;
}
void StatusLed::begin() {
  this->_resolve();
  if(this->_pin < 0) return;
  // An addressable LED is driven through RMT, which claims the pin itself.
  if(!this->_addressable) pinMode(this->_pin, OUTPUT);
  // Nothing is written during the detection window: Recovery drives the same pin. loop() writes
  // the idle state when the window closes.
  if(!recovery.isDetecting()) {
    this->_idleAsserted = true;
    this->_write(false);
  }
  Serial.printf("Status LED on GPIO%d (%s)\n", this->_pin,
    this->_addressable ? "addressable" : (this->_activeLow ? "active low" : "active high"));
}
void StatusLed::reconfigure() {
  // Captured before _resolve() overwrites them: releasing the old pin needs its old drive mode.
  int8_t oldPin = this->_pin;
  bool oldActiveLow = this->_activeLow;
  bool oldAddressable = this->_addressable;
  this->_resolve();
  // Pin or type changed: return the old pin to a neutral state, otherwise it keeps its last level
  // (and an addressable LED would stay lit).
  if(oldPin >= 0 && (oldPin != this->_pin || oldAddressable != this->_addressable)) {
    if(oldAddressable) ledPixelWrite((uint8_t)oldPin, 0, 0, 0);
    else digitalWrite(oldPin, oldActiveLow ? HIGH : LOW);
    pinMode(oldPin, INPUT);
  }
  this->_on = false;
  this->_offAt = 0;
  if(this->_pin >= 0) {
    if(!this->_addressable) pinMode(this->_pin, OUTPUT);
    // Settings changes come from the UI, long after the detection window: write idle now.
    this->_idleAsserted = true;
    this->_write(false);
  }
}
#define LED_TEST_FLASHES 3
#define LED_TEST_STEP_MS 300
bool StatusLed::test(int8_t pin, bool activeLow, bool addressable, const char *color, uint8_t order) {
  if(this->_testing || this->_tPending) return false;
  this->_tPin = pin;
  this->_tActiveLow = activeLow;
  this->_tAddressable = addressable;
  parseLedColor(color, this->_tColor);
  if(!this->_tColor[0] && !this->_tColor[1] && !this->_tColor[2])
    this->_tColor[0] = this->_tColor[1] = this->_tColor[2] = LED_ADDRESSABLE_LEVEL;
  this->_tOrder = order;
  this->_tPending = true;
  return true;
}
void StatusLed::_testWrite(bool on) {
  if(this->_tAddressable) {
    static const uint8_t off[3] = {0, 0, 0};
    const uint8_t *c = on ? this->_tColor : off;
    ledPixelWrite((uint8_t)this->_tPin, c[0], c[1], c[2], this->_tOrder);
  }
  else digitalWrite(this->_tPin, (on != this->_tActiveLow) ? HIGH : LOW);
}
void StatusLed::_testEnd() {
  this->_testWrite(false);
  if(this->_tPin != this->_pin || this->_tAddressable != this->_addressable) pinMode(this->_tPin, INPUT);
  this->_testing = false;
  if(this->_pin >= 0) {
    if(!this->_addressable) pinMode(this->_pin, OUTPUT);
    this->_on = false;
    this->_write(false);
  }
}
void StatusLed::_testLoop() {
  if(this->_tPending) {
    this->_tPending = false;
    this->_testing = true;
    this->_tStep = 0;
    this->_tNext = millis();
    // The RMT signal feeds every pin attached to it: the saved LED would flash with the tested one.
    if(this->_tAddressable && this->_addressable && this->_pin >= 0 && this->_pin != this->_tPin) pinMode(this->_pin, INPUT);
    if(!this->_tAddressable) pinMode(this->_tPin, OUTPUT);
  }
  if(!this->_testing || (int32_t)(millis() - this->_tNext) < 0) return;
  if(this->_tStep >= LED_TEST_FLASHES * 2) { this->_testEnd(); return; }
  this->_testWrite((this->_tStep & 1) == 0);
  this->_tStep++;
  this->_tNext = millis() + LED_TEST_STEP_MS;
}
void StatusLed::blink() {
  if(this->_pin < 0 || this->_testing || this->_tPending) return;
  uint32_t now = millis();
  // Dropped, not queued: queued flashes would keep blinking long after the activity ended.
  if(this->_on && (uint32_t)(now - this->_lastBlink) < LED_BLINK_MIN_INTERVAL) return;
  this->_lastBlink = now;
  this->_offAt = now + LED_BLINK_MS;
  this->_write(true);
}
void StatusLed::loop() {
  this->_testLoop();
  if(this->_testing) return;
  if(this->_pin < 0) return;
  // Take the LED back when the detection window closes. Recovery already leaves it off; the
  // explicit write removes that dependency. Written once: on a pixel each write is an RMT frame.
  if(!this->_idleAsserted && !recovery.isDetecting()) {
    this->_idleAsserted = true;
    if(!this->_on) this->_write(false);
  }
  if(!this->_on) return;
  if((int32_t)(millis() - this->_offAt) >= 0) this->_write(false);
}
