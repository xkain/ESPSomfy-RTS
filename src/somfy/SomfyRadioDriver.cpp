// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <Arduino.h>
#include <Preferences.h>
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include <SPI.h>
#include <esp_system.h>
#include <esp_chip_info.h>   // esp_chip_info(): not pulled in by esp_system.h on IDF 5
#include <esp_arduino_version.h>   // ESP_ARDUINO_VERSION_MAJOR, see the C6 case below
#include "ConfigSettings.h"
#include "Utils.h"   // isUsableOutputPin()
#include "Somfy.h"
#include "RadioJobs.h"
#include "Sockets.h"
#include "StatusLed.h"
#include "../JsonHelpers.h"

// CC1101 driver: TX/RX queues, pulse decoding in the ISR (Transceiver::handleReceive), radio
// settings, and Transceiver::loop() feeding SomfyShadeController::processFrame(). The only place
// where microsecond timing is critical: handleReceive runs as an IRAM_ATTR ISR, and sendFrame()
// chains calibrated delays; add no blocking call or digitalWrite to either.

extern SomfyShadeController somfy;
extern SocketEmitter sockEmit;
extern ConfigSettings settings;
// Defined in Somfy.cpp: default frame length when a remote's bitLength is 0. Updated by
// transceiver_config_t::apply() on every protocol change (56/80 bits).
extern uint8_t bit_length;

uint8_t rxmode = 0;  // Indicates whether the radio is in receive mode.  Just to ensure there isn't more than one interrupt hooked.
#define SYMBOL 640
#if defined(ESP8266)
    #define RECEIVE_ATTR ICACHE_RAM_ATTR
#elif defined(ESP32)
    #define RECEIVE_ATTR IRAM_ATTR
#else
    #define RECEIVE_ATTR
#endif
#define TX_QUEUE_DELAY 100

static int interruptPin = 0;

#define TOLERANCE_MIN 0.7
#define TOLERANCE_MAX 1.3

static const uint32_t tempo_wakeup_pulse = 9415;
static const uint32_t tempo_wakeup_min = 9415 * TOLERANCE_MIN;
static const uint32_t tempo_wakeup_max = 9415 * TOLERANCE_MAX;
static const uint32_t tempo_wakeup_silence = 89565;
static const uint32_t tempo_wakeup_silence_min = 89565 * TOLERANCE_MIN;
static const uint32_t tempo_wakeup_silence_max = 89565 * TOLERANCE_MAX;
static const uint32_t tempo_synchro_hw_min = SYMBOL * 4 * TOLERANCE_MIN;
static const uint32_t tempo_synchro_hw_max = SYMBOL * 4 * TOLERANCE_MAX;
static const uint32_t tempo_synchro_sw_min = 4850 * TOLERANCE_MIN;
static const uint32_t tempo_synchro_sw_max = 4850 * TOLERANCE_MAX;
static const uint32_t tempo_half_symbol_min = SYMBOL * TOLERANCE_MIN;
static const uint32_t tempo_half_symbol_max = SYMBOL * TOLERANCE_MAX;
static const uint32_t tempo_symbol_min = SYMBOL * 2 * TOLERANCE_MIN;
static const uint32_t tempo_symbol_max = SYMBOL * 2 * TOLERANCE_MAX;
static const uint32_t tempo_if_gap = 30415;  // Gap between frames


static int16_t  bitMin = SYMBOL * TOLERANCE_MIN;
static somfy_rx_t somfy_rx;
static somfy_rx_queue_t rx_queue;
// length and index[] are read-modify-written by the ISR (handleReceive) AND loopTask (pop): without
// a critical section length can stay > 0 with every index at 255, and pop() returns an unread buffer.
static portMUX_TYPE g_rxQueueMux = portMUX_INITIALIZER_UNLOCKED;
static somfy_tx_queue_t tx_queue;
bool somfy_tx_queue_t::pop(somfy_tx_t *tx) {
  // Read the oldest index.
  for(int8_t i = MAX_TX_BUFFER - 1; i >= 0; i--) {
    if(this->index[i] < MAX_TX_BUFFER) {
      uint8_t ndx = this->index[i];
      memcpy(tx, &this->items[ndx], sizeof(somfy_tx_t));
      this->items[ndx].clear();
      if(this->length > 0) this->length--;
      this->index[i] = 255;
      return true;
    }
  }
  return false;
}
void somfy_tx_queue_t::push(somfy_rx_t *rx) { this->push(rx->cpt_synchro_hw, rx->payload, rx->bit_length); }
void somfy_tx_queue_t::push(uint8_t hwsync, uint8_t *payload, uint8_t bit_length) {
  if(this->length >= MAX_TX_BUFFER) {
    // We have overflowed the buffer simply empty the last item
    // in this instance we will simply throw it away.
    uint8_t ndx = this->index[MAX_TX_BUFFER - 1];
    if(ndx < MAX_TX_BUFFER) this->items[ndx].clear();
    this->index[MAX_TX_BUFFER - 1] = 255;
    this->length--;
  }
  uint8_t first = 0;
  // Place this record in the first empty slot.  There will
  // be one since we cleared a space above should there
  // be an overflow.
  for(uint8_t i = 0; i < MAX_TX_BUFFER; i++) {
    if(this->items[i].bit_length == 0) {
      first = i;
      this->items[i].bit_length = bit_length;
      this->items[i].hwsync = hwsync;
      memcpy(&this->items[i].payload, payload, sizeof(this->items[i].payload));
      break;
    }
  }
  // Move the index so that it is the at position 0.  The oldest item will fall off.
  for(uint8_t i = MAX_TX_BUFFER - 1; i > 0; i--) {
    this->index[i] = this->index[i - 1];
  }
  this->length++;
  // When popping from the queue we always pull from the end
  this->index[0] = first;
  this->delay_time = millis() + TX_QUEUE_DELAY; // We do not want to process this frame until a full frame beat has passed.
}
void somfy_rx_queue_t::init() {
  DBG_PRINTLN("Initializing RX Queue");
  for (uint8_t i = 0; i < MAX_RX_BUFFER; i++)
    this->items[i].clear();
  memset(&this->index[0], 0xFF, MAX_RX_BUFFER);
  this->length = 0;
}
bool somfy_rx_queue_t::pop(somfy_rx_t *rx) {
  bool found = false;
  portENTER_CRITICAL(&g_rxQueueMux);
  for(int8_t i = MAX_RX_BUFFER - 1; i >= 0 && !found; i--) {
    if(this->index[i] < MAX_RX_BUFFER) {
      uint8_t ndx = this->index[i];
      memcpy(rx, &this->items[ndx], sizeof(somfy_rx_t));
      this->items[ndx].clear();
      if(this->length > 0) this->length--;
      this->index[i] = 255;
      found = true;
    }
  }
  portEXIT_CRITICAL(&g_rxQueueMux);
  return found;
}

#define TX_FRAME_SILENCE_US 27434
static uint32_t g_lastTxEndUs = 0;

void Transceiver::sendFrame(byte *frame, uint8_t sync, uint8_t bitLength) {
  if(!this->config.ready()) return;
  // Last line of defence: every caller passes a `byte frm[10]` (80 bits). A larger bitLength would
  // read the caller's stack and broadcast it over the air. Callers validate it too (0, 56 or 80).
  if(bitLength > 80) bitLength = 80;
  uint32_t pin = 1 << this->config.TXPin;
  if (sync == 2 || sync == 12) {  // Only with the first frame.  Repeats do not get a wakeup pulse.
    // All information online for the wakeup pulse appears to be incorrect.  While there is a wakeup
    // pulse it only sends an initial pulse.  There is no further delay after this.

    // Wake-up pulse
    REG_WRITE(GPIO_OUT_W1TS_REG, pin);
    delayMicroseconds(10920);

    // There is no silence after the wakeup pulse.  I tested this with Telis and no silence
    // was detected.  I suspect that for some battery powered shades the shade would go back
    // to sleep from the time of the initial pulse while the silence was occurring.
    REG_WRITE(GPIO_OUT_W1TC_REG, pin);
    delayMicroseconds(7357);
  }
  // Depending on the bitness of the protocol we will be sending a different hwsync.
  // 56-bit 2 pulses for the first frame and 7 for the repeats
  // 80-bit 24 pulses for the first frame and 14 pulses for the repeats
  for (int i = 0; i < sync; i++) {
    REG_WRITE(GPIO_OUT_W1TS_REG, pin);
    delayMicroseconds(4 * SYMBOL);
    REG_WRITE(GPIO_OUT_W1TC_REG, pin);
    delayMicroseconds(4 * SYMBOL);
  }
  // Software sync
  REG_WRITE(GPIO_OUT_W1TS_REG, pin);
  delayMicroseconds(4850);
  // Start 0
  REG_WRITE(GPIO_OUT_W1TC_REG, pin);
  delayMicroseconds(SYMBOL);
  // Payload starting with the most significant bit.  The frame is always supplied in 80 bits
  // but if the protocol is calling for 56 bits it will only send 56 bits of the frame.
  uint8_t last_bit = 0;
  for (byte i = 0; i < bitLength; i++) {
    if (((frame[i / 8] >> (7 - (i % 8))) & 1) == 1) {
      REG_WRITE(GPIO_OUT_W1TC_REG, pin);
      delayMicroseconds(SYMBOL);
      REG_WRITE(GPIO_OUT_W1TS_REG, pin);
      delayMicroseconds(SYMBOL);
      last_bit = 1;
    } else {
      REG_WRITE(GPIO_OUT_W1TS_REG, pin);
      delayMicroseconds(SYMBOL);
      REG_WRITE(GPIO_OUT_W1TC_REG, pin);
      delayMicroseconds(SYMBOL);
      last_bit = 0;
    }
  }
  // End with a 0 no matter what.  This accommodates the 56-bit protocol by telling the
  // motor that there are no more follow on bits.
  if(last_bit == 0) {
    REG_WRITE(GPIO_OUT_W1TS_REG, pin);
  }

  REG_WRITE(GPIO_OUT_W1TC_REG, pin);
  g_lastTxEndUs = micros();
  // Inter-frame silence measured on a real remote is close to 27500 us. delayMicroseconds() cannot
  // take values above 16383, hence two halves. An 80-bit frame ends with no silence here:
  // beginTransmit() enforces the floor before the next burst.
  if(bitLength != 80) {
    delayMicroseconds(TX_FRAME_SILENCE_US / 2);
    delayMicroseconds(TX_FRAME_SILENCE_US / 2);
  }
}
void RECEIVE_ATTR Transceiver::handleReceive() {
    static unsigned long last_time = 0;
    const unsigned long time = micros();
    const unsigned int duration = time - last_time;
    if (duration < bitMin) {
        // Shorter than bitMin (448 us): probably a glitch, ignored for decoding. Still logged in
        // pulses once a hardware sync has started.
        if(somfy_rx.pulseCount < MAX_TIMINGS && somfy_rx.cpt_synchro_hw > 0) somfy_rx.pulses[somfy_rx.pulseCount++] = duration;
        return;
    }
    last_time = time;
    switch (somfy_rx.status) {
    case waiting_synchro:
        if(somfy_rx.pulseCount < MAX_TIMINGS) somfy_rx.pulses[somfy_rx.pulseCount++] = duration;
        if (duration > tempo_synchro_hw_min && duration < tempo_synchro_hw_max) {
            // We have found a hardware sync bit.  There should be at least 4 of these.
            ++somfy_rx.cpt_synchro_hw;
        }
        else if (duration > tempo_synchro_sw_min && duration < tempo_synchro_sw_max && somfy_rx.cpt_synchro_hw >= 4) {
            // If we have a full hardware sync then we should look for the software sync.  If we have a software sync
            // bit and enough hardware sync bits then we should start receiving data.  A 56 bit packet
            // gives 4 or 14 bits of hardware sync.  An 80 bit packet gives 12, 13 or 24 bits of hw sync.
            memset(somfy_rx.payload, 0x00, sizeof(somfy_rx.payload));
            somfy_rx.previous_bit = 0x00;
            somfy_rx.waiting_half_symbol = false;
            somfy_rx.cpt_bits = 0;
            // Keep an eye on this as it is possible that we might get fewer or more synchro bits.
            if (somfy_rx.cpt_synchro_hw <= 7) somfy_rx.bit_length = 56;
            else if (somfy_rx.cpt_synchro_hw == 14) somfy_rx.bit_length = 56;
            else if (somfy_rx.cpt_synchro_hw == 13) somfy_rx.bit_length = 80; // The RS485 device sends this sync.
            else if (somfy_rx.cpt_synchro_hw == 12) somfy_rx.bit_length = 80;
            else if (somfy_rx.cpt_synchro_hw > 17) somfy_rx.bit_length = 80;
            else somfy_rx.bit_length = 56;
            somfy_rx.status = receiving_data;
        }
        else {
            // Reset and start looking for hardware sync again.
            somfy_rx.cpt_synchro_hw = 0;
            // Try to capture the wakeup pulse.
            if(duration > tempo_wakeup_min && duration < tempo_wakeup_max)
            {
                memset(&somfy_rx.payload, 0x00, sizeof(somfy_rx.payload));
                somfy_rx.previous_bit = 0x00;
                somfy_rx.waiting_half_symbol = false;
                somfy_rx.cpt_bits = 0;
                somfy_rx.bit_length = 56;
            }
            else if((somfy_rx.pulseCount > 20 && somfy_rx.cpt_synchro_hw == 0) || duration > 250000) {
              somfy_rx.pulseCount = 0;
            }
        }
        break;
    case receiving_data:
        if(somfy_rx.pulseCount < MAX_TIMINGS) somfy_rx.pulses[somfy_rx.pulseCount++] = duration;
        // We should be receiving data at this point.
        if (duration > tempo_symbol_min && duration < tempo_symbol_max && !somfy_rx.waiting_half_symbol) {
            somfy_rx.previous_bit = 1 - somfy_rx.previous_bit;
            // Bits come in high order bit first.
            somfy_rx.payload[somfy_rx.cpt_bits / 8] += somfy_rx.previous_bit << (7 - somfy_rx.cpt_bits % 8);
            ++somfy_rx.cpt_bits;
        }
        else if (duration > tempo_half_symbol_min && duration < tempo_half_symbol_max) {
            if (somfy_rx.waiting_half_symbol) {
                somfy_rx.waiting_half_symbol = false;
                somfy_rx.payload[somfy_rx.cpt_bits / 8] += somfy_rx.previous_bit << (7 - somfy_rx.cpt_bits % 8);
                ++somfy_rx.cpt_bits;
            }
            else {
                somfy_rx.waiting_half_symbol = true;
            }
        }
        else {
            // Start over we are not within our parameters for bit timing.
            memset(&somfy_rx.payload, 0x00, sizeof(somfy_rx.payload));
            somfy_rx.pulseCount = 1;
            somfy_rx.cpt_synchro_hw = 0;
            somfy_rx.previous_bit = 0x00;
            somfy_rx.waiting_half_symbol = false;
            somfy_rx.cpt_bits = 0;
            somfy_rx.bit_length = 56;
            somfy_rx.status = waiting_synchro;
            somfy_rx.pulses[0] = duration;
        }
        break;
    default:
        break;
    }
    if (somfy_rx.status == receiving_data && somfy_rx.cpt_bits >= somfy_rx.bit_length) {
        // Inside the interrupt: frames are handed to the decoder through a static queue of
        // MAX_RX_BUFFER frames, in case the loop falls behind.
        portENTER_CRITICAL_ISR(&g_rxQueueMux);
        if(rx_queue.length >= MAX_RX_BUFFER) {
          // We have overflowed the buffer simply empty the last item
          // in this instance we will simply throw it away.
          uint8_t ndx = rx_queue.index[MAX_RX_BUFFER - 1];
          if(ndx < MAX_RX_BUFFER) rx_queue.items[ndx].pulseCount = 0;
          rx_queue.index[MAX_RX_BUFFER - 1] = 255;
          rx_queue.length--;
        }
        uint8_t first = 0;
        // Place this record in the first empty slot.  There will
        // be one since we cleared a space above should there
        // be an overflow.
        for(uint8_t i = 0; i < MAX_RX_BUFFER; i++) {
          if(rx_queue.items[i].pulseCount == 0) {
            first = i;
            memcpy(&rx_queue.items[i], &somfy_rx, sizeof(somfy_rx_t));
            break;
          }
        }
        // Move the index so that it is the at position 0.  The oldest item will fall off.
        for(uint8_t i = MAX_RX_BUFFER - 1; i > 0; i--) {
          rx_queue.index[i] = rx_queue.index[i - 1];
        }
        rx_queue.length++;
        rx_queue.index[0] = first;
        portEXIT_CRITICAL_ISR(&g_rxQueueMux);
        memset(&somfy_rx.payload, 0x00, sizeof(somfy_rx.payload));
        somfy_rx.cpt_synchro_hw = 0;
        somfy_rx.previous_bit = 0x00;
        somfy_rx.waiting_half_symbol = false;
        somfy_rx.cpt_bits = 0;
        somfy_rx.pulseCount = 0;
        somfy_rx.status = waiting_synchro;
    }
}
float currFreq = 433.0f;
int currRSSI = -100;
float markFreq = 433.0f;
int markRSSI = -100;
uint32_t lastScan = 0;
void Transceiver::beginFrequencyScan() {
  if(this->config.ready()) {
    this->disableReceive();
    rxmode = 3;
    pinMode(this->config.RXPin, INPUT);
    interruptPin = digitalPinToInterrupt(this->config.RXPin);
    ELECHOUSE_cc1101.setRxBW(this->config.rxBandwidth);              // Set the Receive Bandwidth in kHz. Value from 58.03 to 812.50. Default is 812.50 kHz.
    ELECHOUSE_cc1101.SetRx();
    markFreq = currFreq = 433.0f;
    markRSSI = -100;
    ELECHOUSE_cc1101.setMHZ(currFreq);
    DBG_PRINTF("Begin frequency scan on Pin #%d\n", this->config.RXPin);
    attachInterrupt(interruptPin, handleReceive, CHANGE);
    this->emitFrequencyScan();
  }
}
void Transceiver::processFrequencyScan(bool received) {
  if(this->config.ready() && rxmode == 3) {
    if(received) {
      currRSSI = ELECHOUSE_cc1101.getRssi();
      if((long)(markFreq * 100) == (long)(currFreq * 100)) {
        markRSSI = currRSSI;
      }
      else if(currRSSI >-75) {
        if(currRSSI > markRSSI) {
          markRSSI = currRSSI;
          markFreq = currFreq;
        }
      }
    }
    else {
      currRSSI = -100;
    }

    if(millis() - lastScan > 100 && somfy_rx.status == waiting_synchro) {
      lastScan = millis();
      this->emitFrequencyScan();
      currFreq += 0.01f;
      if(currFreq > 434.0f) currFreq = 433.0f;
      ELECHOUSE_cc1101.setMHZ(currFreq);
    }
  }
}
void Transceiver::endFrequencyScan() {
  if(rxmode == 3) {
    rxmode = 0;
    if(interruptPin > 0) detachInterrupt(interruptPin);
    interruptPin = 0;
    this->config.apply();
    this->emitFrequencyScan();
  }
}
void Transceiver::emitFrequencyScan(uint8_t num) {
  JsonSockEvent *json = sockEmit.beginEmit("frequencyScan");
  json->beginObject();
  json->addElem("scanning", rxmode == 3);
  json->addElem("testFreq", currFreq);
  json->addElem("testRSSI", (int32_t)currRSSI);
  json->addElem("frequency", markFreq);
  json->addElem("RSSI", (int32_t)markRSSI);
  json->endObject();
  sockEmit.endEmit(num);
}
bool Transceiver::receive(somfy_rx_t *rx) {
    // Check to see if there is anything in the buffer
    if(rx_queue.length > 0) {
      if(!rx_queue.pop(rx)) return false;   // rx would be the caller's uninitialised stack
      this->frame.decodeFrame(rx);
      this->emitFrame(&this->frame, rx);
      return this->frame.valid;
    }
    return false;
}
void Transceiver::emitFrame(somfy_frame_t *frame, somfy_rx_t *rx) {
  if(sockEmit.activeClients(ROOM_EMIT_FRAME) > 0) {
    JsonSockEvent *json = sockEmit.beginEmit("remoteFrame");
    json->beginObject();
    json->addElem("encKey", frame->encKey);
    json->addElem("address", (uint32_t)frame->remoteAddress);
    json->addElem("rcode", (uint32_t)frame->rollingCode);
    json->addElem("command", translateSomfyCommand(frame->cmd));
    json->addElem("rssi", (int32_t)frame->rssi);
    json->addElem("bits", rx->bit_length);
    json->addElem("proto", static_cast<uint8_t>(frame->proto));
    json->addElem("valid", frame->valid);
    json->addElem("sync", frame->hwsync);
    if(frame->cmd == somfy_commands::StepUp || frame->cmd == somfy_commands::StepDown)
      json->addElem("stepSize", frame->stepSize);
    json->beginArray("pulses");
    if(rx) {
      for(uint16_t i = 0; i < rx->pulseCount; i++) {
        json->addElem((uint32_t)rx->pulses[i]);
      }
    }
    json->endArray();
    json->endObject();
    sockEmit.endEmitRoom(ROOM_EMIT_FRAME);
  }
}
void Transceiver::clearReceived(void) {
    if(this->config.ready())
      attachInterrupt(interruptPin, handleReceive, CHANGE);
}
void Transceiver::enableReceive(void) {
    uint32_t timing = millis();
    if(rxmode > 0) return;
    if(this->config.ready()) {
      rxmode = 1;
      pinMode(this->config.RXPin, INPUT);
      interruptPin = digitalPinToInterrupt(this->config.RXPin);
      // Free: MCSM0 already recalibrates the synthesizer on every IDLE->RX/TX transition.
      ELECHOUSE_cc1101.SetRx(this->config.rxFrequency);
      attachInterrupt(interruptPin, handleReceive, CHANGE);
      DBG_PRINTF("Enabled receive on Pin #%d Timing: %ld\n", this->config.RXPin, millis() - timing);
    }
}
void Transceiver::disableReceive(void) {
  rxmode = 0;
  if(interruptPin > 0) detachInterrupt(interruptPin);
  interruptPin = 0;

}
void Transceiver::toJSON(JsonFormatter& json) {
    json.beginObject("config");
    this->config.toJSON(json);
    json.endObject();
    json.addElem("txDropped", radioJobs.dropped());
}
bool Transceiver::fromJSON(JsonObject& obj) {
    if (obj.containsKey("config")) {
      JsonObject objConfig = obj["config"];
      this->config.fromJSON(objConfig);
    }
    return true;
}
bool Transceiver::usesPin(uint8_t pin) {
  if(this->config.enabled) {
    if(this->config.SCKPin == pin ||
      this->config.TXPin == pin ||
      this->config.RXPin == pin ||
      this->config.MOSIPin == pin ||
      this->config.MISOPin == pin ||
      this->config.CSNPin == pin)
      return true;
  }
  return false;
}
bool Transceiver::save() {
    this->config.save();
    this->applyRequested = true;
    return true;
}
bool Transceiver::end() {
    this->disableReceive();
    return true;
}
// Out-of-range or non-finite value: keep the current one (see fromJSON below).
static void clampRadioFloat(JsonObject& obj, const char *key, float &dest, float lo, float hi) {
  if(!obj.containsKey(key)) return;
  float v = obj[key].as<float>();
  if(isnan(v) || isinf(v) || v < lo || v > hi) {
    Serial.printf("Radio: %s=%g out of range [%g..%g], value ignored\n", key, v, lo, hi);
    return;
  }
  dest = v;
}
// The pin test depends on the ROLE:
//   - TX is bit-banged through 1 << TXPin in GPIO_OUT_W1TS_REG (see sendFrame): it MUST be an
//     output within 0-31, or the shift hits the wrong bit of the wrong register;
//   - SCK, MOSI and CSN go through ELECHOUSE_cc1101.setSpiPin(): outputs, no upper bound;
//   - MISO and RX are only READ: input-only pins 34-39 are fine.
// Destructive pins (internal SPI flash, PSRAM) are refused for every role. Single decision point:
// the code is returned and the sentence derives from it, so both always name the same reason.
const char *radioPinFault(int v, radio_pin_role role) {
  switch(role) {
    case radio_pin_role::tx_bitbang:
      if(!isUsableOutputPin(v)) return "RADIO_PIN_NOT_OUTPUT";
      if(v > 31) return "RADIO_PIN_TX_TOO_HIGH";
      return nullptr;
    case radio_pin_role::spi_out:
      return isUsableOutputPin(v) ? nullptr : "RADIO_PIN_NOT_OUTPUT";
    case radio_pin_role::spi_in:
      return isUsableInputPin(v) ? nullptr : "RADIO_PIN_NOT_INPUT";
  }
  return "RADIO_PIN_INVALID";
}
const char *radioPinFaultText(const char *code) {
  if(strcmp(code, "RADIO_PIN_NOT_OUTPUT") == 0) return "not usable as an output";
  if(strcmp(code, "RADIO_PIN_NOT_INPUT") == 0) return "not usable as an input";
  if(strcmp(code, "RADIO_PIN_TX_TOO_HIGH") == 0) return "above GPIO31, unusable for the bit-banged TX line";
  return "not a valid pin for this line";
}
static void setRadioPin(JsonObject& obj, const char *key, uint8_t &dest, radio_pin_role role) {
  if(!obj.containsKey(key)) return;
  int v = obj[key].as<int>();
  const char *fault = radioPinFault(v, role);
  if(fault) {
    Serial.printf("Radio: %s=%d %s, value ignored\n", key, v, radioPinFaultText(fault));
    return;
  }
  dest = (uint8_t)v;
}
// Every value is validated: /saveRadio persists it to NVS and writes it to the CC1101. An unbounded
// float can overflow _numbuff in WResp.cpp on every later serialisation (persistent crash loop), a
// pin on the internal SPI flash (6-11) crashes at once, and setMHZ() outside the 433 ISM band is a
// regulatory issue. Bounds are those documented by the ELECHOUSE library. fromJSON has no error
// channel: a refused value is logged and the current setting kept.
void transceiver_config_t::fromJSON(JsonObject& obj) {
    if(obj.containsKey("type")) {
      uint8_t t = obj["type"].as<uint8_t>();
      // The only frame lengths the codec can encode and decode (see encodeFrame/sendFrame).
      if(t == 56 || t == 80) this->type = t;
      else Serial.printf("Radio: type=%u invalid (56 or 80 expected), value ignored\n", t);
    }
    setRadioPin(obj, "CSNPin", this->CSNPin, radio_pin_role::spi_out);
    setRadioPin(obj, "MISOPin", this->MISOPin, radio_pin_role::spi_in);
    setRadioPin(obj, "MOSIPin", this->MOSIPin, radio_pin_role::spi_out);
    setRadioPin(obj, "RXPin", this->RXPin, radio_pin_role::spi_in);
    setRadioPin(obj, "SCKPin", this->SCKPin, radio_pin_role::spi_out);
    setRadioPin(obj, "TXPin", this->TXPin, radio_pin_role::tx_bitbang);
    clampRadioFloat(obj, "rxBandwidth", this->rxBandwidth, 58.03f, 812.50f);
    // 433 MHz ISM band only: RTS/RTW/RTV all live there.
    clampRadioFloat(obj, "frequency", this->frequency, 433.0f, 434.79f);
    clampRadioFloat(obj, "rxFrequency", this->rxFrequency, 433.0f, 434.79f);
    jget(obj, "enabled", this->enabled);
    if(obj.containsKey("txPower")) {
      int p = obj["txPower"].as<int>();
      // Values accepted by setPA(); outside this table the library falls back to an arbitrary
      // register value.
      static const int8_t allowed[] = {-30, -20, -15, -10, -6, 0, 5, 7, 10, 11, 12};
      bool ok = false;
      for(uint8_t i = 0; i < sizeof(allowed); i++) if(allowed[i] == p) { ok = true; break; }
      if(ok) this->txPower = (int8_t)p;
      else Serial.printf("Radio: txPower=%d not in table, value ignored\n", p);
    }
    if(obj.containsKey("txGap")) this->txGap = (uint16_t)constrain(obj["txGap"].as<int>(), 0, 1000);
    if(obj.containsKey("proto")) this->proto = static_cast<radio_proto>(obj["proto"].as<uint8_t>());
    jget(obj, "radioBoardType", this->radioBoardType);
    DBG_PRINTF("SCK:%u MISO:%u MOSI:%u CSN:%u RX:%u TX:%u\n", this->SCKPin, this->MISOPin, this->MOSIPin, this->CSNPin, this->RXPin, this->TXPin);
}
void transceiver_config_t::toJSON(JsonFormatter &json) {
    json.addElem("type", this->type);
    json.addElem("TXPin", this->TXPin);
    json.addElem("RXPin", this->RXPin);
    json.addElem("SCKPin", this->SCKPin);
    json.addElem("MOSIPin", this->MOSIPin);
    json.addElem("MISOPin", this->MISOPin);
    json.addElem("CSNPin", this->CSNPin);
    json.addElem("rxBandwidth", this->rxBandwidth); // float
    json.addElem("frequency", this->frequency);  // float
    json.addElem("rxFrequency", this->rxFrequency);  // float
    json.addElem("txPower", this->txPower);
    json.addElem("txGap", static_cast<uint32_t>(this->txGap));
    json.addElem("proto", static_cast<uint8_t>(this->proto));
    json.addElem("enabled", this->enabled);
    json.addElem("radioInit", this->radioInit);
    json.addElem("radioFault", this->radioFault);
    json.addElem("radioBoardType", this->radioBoardType);
}
void transceiver_config_t::save() {
  Preferences pref;  // LOCAL instance, see the invariant at the top of ConfigSettings.h
    pref.begin("CC1101");
    pref.clear();
    pref.putUChar("type", this->type);
    pref.putUChar("TXPin", this->TXPin);
    pref.putUChar("RXPin", this->RXPin);
    pref.putUChar("SCKPin", this->SCKPin);
    pref.putUChar("MOSIPin", this->MOSIPin);
    pref.putUChar("MISOPin", this->MISOPin);
    pref.putUChar("CSNPin", this->CSNPin);
    pref.putFloat("frequency", this->frequency);  // float
    pref.putFloat("rxFrequency", this->rxFrequency);  // float
    pref.putFloat("rxBandwidth", this->rxBandwidth); // float
    pref.putBool("enabled", this->enabled);
    pref.putUChar("radioTries", 0);
    pref.putChar("txPower", this->txPower);
    pref.putUShort("txGap", this->txGap);
    pref.putChar("proto", static_cast<uint8_t>(this->proto));
    pref.putUChar("radioBoardType", this->radioBoardType);
    pref.end();

    DBG_PRINT("Save Radio Settings ");
    DBG_PRINTF("SCK:%u MISO:%u MOSI:%u CSN:%u RX:%u TX:%u\n", this->SCKPin, this->MISOPin, this->MOSIPin, this->CSNPin, this->RXPin, this->TXPin);
}
void transceiver_config_t::removeNVSKey(const char *key) {
  Preferences pref;  // LOCAL instance, see the invariant at the top of ConfigSettings.h
  if(pref.isKey(key)) {
    TRACEF("Removing NVS Key: CC1101.%s\n", key);
    pref.remove(key);
  }
}
void transceiver_config_t::load() {
  Preferences pref;  // LOCAL instance, see the invariant at the top of ConfigSettings.h
    esp_chip_info_t ci;
    esp_chip_info(&ci);
    switch(ci.model) {
      case esp_chip_model_t::CHIP_ESP32S3:
        TRACELN("Setting S3 Transceiver Defaults...");
        this->TXPin = 15;
        this->RXPin = 14;
        this->MOSIPin = 11;
        this->MISOPin = 13;
        this->SCKPin = 12;
        this->CSNPin = 10;
        break;
      case esp_chip_model_t::CHIP_ESP32C3:
        this->TXPin = 13;
        this->RXPin = 12;
        this->MOSIPin = 16;
        this->MISOPin = 17;
        this->SCKPin = 15;
        this->CSNPin = 14;
        break;
      // Waveshare ESP32-C6-Zero ([env:esp32c6] in platformio.ini). Pinout taken from the
      // lenoxys/somfy-thread project, which drives a CC1101 from the same board; setGDO(TXPin,
      // RXPin) sets GDO0 then GDO2, the same convention (GDO0 = TX, GDO2 = RX).
      //
      // AVOID on this board: GPIO12/13 (USB D-/D+), GPIO14 (on-board RF antenna switch), GPIO8
      // (addressable RGB LED), GPIO23 (pad on the back, not wireable), GPIO24-30 (in-package flash
      // of the C6FH8). GPIO4/5 are MTMS/MTDI (external JTAG), free since the console uses the
      // internal USB-Serial-JTAG; the C6 strapping pins are 8, 9 and 15.
      //
      // Chosen by CHIP MODEL, not board: another C6 board gets the same defaults, editable in the UI.
#if ESP_ARDUINO_VERSION_MAJOR >= 3
      case esp_chip_model_t::CHIP_ESP32C6:
        this->TXPin = 22;   // GDO0
        this->RXPin = 5;    // GDO2
        this->MOSIPin = 4;
        this->MISOPin = 20;
        this->SCKPin = 19;
        this->CSNPin = 21;
        break;
      case esp_chip_model_t::CHIP_ESP32C5:
        this->TXPin = 4;    // GDO0
        this->RXPin = 5;    // GDO2
        this->MOSIPin = 8;
        this->MISOPin = 9;
        this->SCKPin = 10;
        this->CSNPin = 6;
        break;
#endif
      default:
        this->TXPin = 13;
        this->RXPin = 12;
        this->MOSIPin = 23;
        this->MISOPin = 19;
        this->SCKPin = 18;
        this->CSNPin = 5;
        break;
    }
    pref.begin("CC1101");
    this->type = pref.getUChar("type", 56);
    this->TXPin = pref.getUChar("TXPin", this->TXPin);
    this->RXPin = pref.getUChar("RXPin", this->RXPin);
    this->SCKPin = pref.getUChar("SCKPin", this->SCKPin);
    this->MOSIPin = pref.getUChar("MOSIPin", this->MOSIPin);
    this->MISOPin = pref.getUChar("MISOPin", this->MISOPin);
    this->CSNPin = pref.getUChar("CSNPin", this->CSNPin);
    this->frequency = pref.getFloat("frequency", this->frequency);  // float
    // Falls back to frequency: a config with a single setting keeps listening exactly where it did.
    this->rxFrequency = pref.getFloat("rxFrequency", this->frequency);  // float
    this->enabled = pref.getBool("enabled", this->enabled);
    this->txPower = pref.getChar("txPower", this->txPower);
    this->txGap = min<uint16_t>(pref.getUShort("txGap", this->txGap), 1000);
    this->rxBandwidth = pref.getFloat("rxBandwidth", this->rxBandwidth);
    this->proto = static_cast<radio_proto>(pref.getChar("proto", static_cast<uint8_t>(this->proto)));
    #if defined(HARDWARE_BOX_WIFI)
    uint8_t defRadioBoard = 1;
    #elif defined(HARDWARE_BOX_ETH)
    uint8_t defRadioBoard = 2;
    #else
    uint8_t defRadioBoard = 0;
    #endif

    this->radioBoardType = pref.getUChar("radioBoardType", defRadioBoard);
    this->removeNVSKey("radioInit");
    this->removeNVSKey("deviation");
    this->removeNVSKey("internalCCMode");
    this->removeNVSKey("modulationMode");
    this->removeNVSKey("channel");
    this->removeNVSKey("channelSpacing");
    this->removeNVSKey("dataRate");
    this->removeNVSKey("syncMode");
    this->removeNVSKey("syncWordHigh");
    this->removeNVSKey("syncWordLow");
    this->removeNVSKey("addrCheckMode");
    this->removeNVSKey("checkAddr");
    this->removeNVSKey("dataWhitening");
    this->removeNVSKey("pktFormat");
    this->removeNVSKey("pktLengthMode");
    this->removeNVSKey("pktLength");
    this->removeNVSKey("useCRC");
    this->removeNVSKey("autoFlushCRC");
    this->removeNVSKey("disableDCFilter");
    this->removeNVSKey("enableManchester");
    this->removeNVSKey("enableFEC");
    this->removeNVSKey("minPreambleBytes");
    this->removeNVSKey("pqtThreshold");
    this->removeNVSKey("appendStatus");
    pref.end();
}
void transceiver_config_t::apply() {
  Preferences pref;  // LOCAL instance, see the invariant at the top of ConfigSettings.h
    somfy.transceiver.disableReceive();
    bit_length = this->type;
    if(this->enabled) {
      // A silent CC1101 hangs Init() until the watchdog. Two boots lost in a row keep the radio
      // off until the next save; a single reset (power cut) only costs a retry.
      pref.begin("CC1101");
      uint8_t tries = pref.getUChar("radioTries", 0);
      if(tries < 3) pref.putUChar("radioTries", tries + 1);   // 3: see Recovery.cpp
      pref.end();
      this->radioInit = false;
      this->radioFault = tries >= 2 ? 2 : 0;
      if(this->radioFault) return;
      DBG_PRINT("Applying radio settings ");
      DBG_PRINTF("Setting Data Pins RX:%u TX:%u\n", this->RXPin, this->TXPin);
      // These calls essentially only set the TX/RX pin modes.
      if(this->TXPin == this->RXPin)
        ELECHOUSE_cc1101.setGDO0(this->TXPin); // This pin may be shared.
      else
        ELECHOUSE_cc1101.setGDO(this->TXPin, this->RXPin); // GDO0, GDO2
      DBG_PRINTF("Setting SPI Pins SCK:%u MISO:%u MOSI:%u CSN:%u\n", this->SCKPin, this->MISOPin, this->MOSIPin, this->CSNPin);
      ELECHOUSE_cc1101.setSpiPin(this->SCKPin, this->MISOPin, this->MOSIPin, this->CSNPin);
      DBG_PRINTLN("Radio Pins Configured!");
      ELECHOUSE_cc1101.Init();
      ELECHOUSE_cc1101.setCCMode(0);                            // set config for internal transmission mode.
      ELECHOUSE_cc1101.setMHZ(this->rxFrequency);               // Idle state is listening; beginTransmit() retunes to frequency.
      ELECHOUSE_cc1101.setRxBW(this->rxBandwidth);              // Set the Receive Bandwidth in kHz. Value from 58.03 to 812.50. Default is 812.50 kHz.
      ELECHOUSE_cc1101.setPA(this->txPower);                    // Set TxPower. The following settings are possible depending on the frequency band.  (-30  -20  -15  -10  -6    0    5    7    10   11   12) Default is max!
      ELECHOUSE_cc1101.setModulation(2);                        // Set modulation mode. 0 = 2-FSK, 1 = GFSK, 2 = ASK/OOK, 3 = 4-FSK, 4 = MSK.
      ELECHOUSE_cc1101.setManchester(1);                        // Enables Manchester encoding/decoding. 0 = Disable. 1 = Enable.
      ELECHOUSE_cc1101.setPktFormat(3);                         // Format of RX and TX data.
                                                                // 0 = Normal mode, use FIFOs for RX and TX.
                                                                // 1 = Synchronous serial mode, Data in on GDO0 and data out on either of the GDOx pins.
                                                                // 2 = Random TX mode; sends random data using PN9 generator. Used for test. Works as normal mode, setting 0 (00), in RX.
                                                                // 3 = Asynchronous serial mode, Data in on GDO0 and data out on either of the GDOx pins.
      ELECHOUSE_cc1101.setDcFilterOff(0);                       // Disable digital DC blocking filter before demodulator. Only for data rates <= 250 kBaud The recommended IF frequency changes when the DC blocking is disabled.
                                                                // 1 = Disable (current optimized).
                                                                // 0 = Enable (better sensitivity).
      ELECHOUSE_cc1101.setCrc(0);                               // 1 = CRC calculation in TX and CRC check in RX enabled. 0 = CRC disabled for TX and RX.
      ELECHOUSE_cc1101.setCRC_AF(0);                            // Enable automatic flush of RX FIFO when CRC is not OK. This requires that only one packet is in the RXIFIFO and that packet length is limited to the RX FIFO size.
      ELECHOUSE_cc1101.setSyncMode(4);                          // Combined sync-word qualifier mode.
                                                                // 0 = No preamble/sync.
                                                                // 1 = 16 sync word bits detected.
                                                                // 2 = 16/16 sync word bits detected.
                                                                // 3 = 30/32 sync word bits detected.
                                                                // 4 = No preamble/sync, carrier-sense above threshold.
                                                                // 5 = 15/16 + carrier-sense above threshold.
                                                                // 6 = 16/16 + carrier-sense above threshold.
                                                                // 7 = 30/32 + carrier-sense above threshold.
      ELECHOUSE_cc1101.setAdrChk(0);                            // Controls address check configuration of received packages.
                                                                // 0 = No address check.
                                                                // 1 = Address check, no broadcast.
                                                                // 2 = Address check and 0 (0x00) broadcast.
                                                                // 3 = Address check and 0 (0x00) and 255 (0xFF) broadcast.


      if (!ELECHOUSE_cc1101.getCC1101()) {
          Serial.println("Error setting up the radio");
          this->radioInit = false;
          this->radioFault = 1;
      }
      else {
          DBG_PRINTLN("Successfully set up the radio");
          this->radioInit = true;   // before enableReceive(), which checks it
          somfy.transceiver.enableReceive();
      }
      pref.begin("CC1101");
      pref.putUChar("radioTries", 0);
      pref.end();

    }
    else {
      if(this->radioInit) ELECHOUSE_cc1101.setSidle();
      somfy.transceiver.disableReceive();
      this->radioInit = false;
      this->radioFault = 0;
    }
}
bool Transceiver::begin() {
    this->config.load();
    this->config.apply();
    rx_queue.init();
    return true;
}
void Transceiver::loop() {
  somfy_rx_t rx;
  // Requests deferred by web handlers run HERE, on the main task, the only one that may touch the
  // CC1101 and its interrupts. `exchange` reads and clears in one step, so a request arriving from
  // async_tcp during this round is seen on the next one, never lost.
  if(this->applyRequested.exchange(false)) this->config.apply();
  const uint8_t demande = this->scanRequest.exchange(SCAN_REQ_NONE);
  if(demande == SCAN_REQ_BEGIN) this->beginFrequencyScan();
  else if(demande == SCAN_REQ_END) this->endFrequencyScan();
  if(rxmode == 3) {
    if(this->receive(&rx))
      this->processFrequencyScan(true);
    else
      this->processFrequencyScan(false);
  }
  else if (this->receive(&rx)) {
    // Here, not in handleReceive(): that is an IRAM_ATTR ISR, no place for a digitalWrite on an
    // arbitrary pin.
    if(settings.ledRfBlink) statusLed.blink();
    emitRadioActivity();
    for(uint8_t i = 0; i < SOMFY_MAX_REPEATERS; i++) {
      if(somfy.repeaters[i] == frame.remoteAddress) {
        tx_queue.push(&rx);
        if(settings.enableDebugLogs) Serial.println("Queued repeater frame...");
        break;
      }
    }
    somfy.processListenerFrame(this->frame);
    somfy.processFrame(this->frame, false);
  }
  else {
    somfy.processWaitingFrame();
    // Check to see if there is anything in the buffer
    if(tx_queue.length > 0 && (int32_t)(millis() - tx_queue.delay_time) >= 0 && somfy_rx.cpt_synchro_hw == 0) {
      this->beginTransmit();
      somfy_tx_t tx;

      tx_queue.pop(&tx);
      if(settings.enableDebugLogs) {
        Serial.printf("Sending frame %d - %d-BIT [", tx.hwsync, tx.bit_length);
        for(uint8_t j = 0; j < 10; j++) {
          Serial.print(tx.payload[j]);
          if(j < 9) Serial.print(", ");
        }
        Serial.println("]");
      }
      this->sendFrame(tx.payload, tx.hwsync, tx.bit_length);
      tx_queue.delay_time = millis() + TX_QUEUE_DELAY;
      this->endTransmit();
    }
  }
}
somfy_frame_t& Transceiver::lastFrame() { return this->frame; }
// NARROW radio lock: bursts are sent from several tasks. SomfyShadeController::sendFrame() runs on
// async_tcp (/shadeCommand, /groupCommand, MQTT) while Transceiver::loop() and the scheduler
// transmit from loopTask, on the other core. Without it, two begin/endTransmit pairs can interleave
// and leave the CC1101 in an inconsistent state.
//
// A lock, NOT a deferral to loopTask: the HTTP reply leaves AFTER the frame, so a success means
// the frame was sent.
//
// RECURSIVE like g_mqttMutex and g_sockMutex, so a future nested begin/end cannot deadlock.
// portMAX_DELAY: the wait is bounded by one burst (17 to 320 ms); on a timeout the only choices
// would be sending unlocked or dropping the command silently.
//
// Taken/given UNCONDITIONALLY, outside `if(config.ready())`: the flag can change in between
// (concurrent /saveRadio).
//
// LOCK ORDER: radio, then socket (emitRadioActivity() takes g_sockMutex). WebSocket message
// handling never drives the radio, so there is no reverse path.
static SemaphoreHandle_t g_radioMutex = xSemaphoreCreateRecursiveMutex();

void Transceiver::beginTransmit() {
    xSemaphoreTakeRecursive(g_radioMutex, portMAX_DELAY);
    // An 80-bit burst ends with no silence: without this floor the next one would follow at once.
    const uint32_t quiet = micros() - g_lastTxEndUs;
    if(quiet < TX_FRAME_SILENCE_US) delay((TX_FRAME_SILENCE_US - quiet) / 1000 + 1);
    // Once per BURST and outside the timing-critical section: a digitalWrite inside sendFrame()
    // would distort the frame.
    if(settings.ledRfBlink) statusLed.blink();
    emitRadioActivity();
    if(this->config.ready()) {
      this->disableReceive();
      pinMode(this->config.TXPin, OUTPUT);
      digitalWrite(this->config.TXPin, 0);
      ELECHOUSE_cc1101.SetTx(this->config.frequency);
    }
}
bool Transceiver::rxBusy() { return somfy_rx.cpt_synchro_hw > 0; }
void Transceiver::endTransmit() {
    if(this->config.ready()) {
      ELECHOUSE_cc1101.setSidle();
      this->enableReceive();
    }
    xSemaphoreGiveRecursive(g_radioMutex);
}
