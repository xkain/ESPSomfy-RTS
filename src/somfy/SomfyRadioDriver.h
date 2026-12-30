// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef SOMFY_RADIO_DRIVER_H
#define SOMFY_RADIO_DRIVER_H
#include "web/WResp.h"
#include "SomfyRadioCodec.h"
#include <atomic>

// CC1101 radio driver: hardware configuration and the Transceiver class. Depends on
// SomfyRadioCodec.h for frame types, on no class of the domain model (SomfyShade/Group/...).

struct transceiver_config_t {
    bool printBuffer = false;
    bool enabled = false;
    uint8_t type = 56;                // 56 or 80 bit protocol..
    #if defined(HARDWARE_BOX_WIFI)
    uint8_t radioBoardType = 1; // Wi-Fi Edition box
    #elif defined(HARDWARE_BOX_ETH)
    uint8_t radioBoardType = 2; // Ethernet Edition box
    #else
    uint8_t radioBoardType = 0; // generic board
    #endif
    radio_proto proto = radio_proto::RTS;
    uint8_t SCKPin = 18;
    uint8_t TXPin = 13;
    uint8_t RXPin = 12;
    uint8_t MOSIPin = 23;
    uint8_t MISOPin = 19;
    uint8_t CSNPin = 5;
    bool radioInit = false;
    uint8_t radioFault = 0;           // 0 none, 1 CC1101 silent, 2 off after boots lost in init
    // Required before any CC1101 access: the library waits on MISO with no timeout, so a chip that did
    // not answer in apply() would hang the device until the watchdog.
    bool ready() const { return this->enabled && this->radioInit; }
    float frequency = 433.42;         // TRANSMIT frequency, the motors'.
    float rxFrequency = 433.42;       // LISTEN frequency, the remotes': their resonators drift, the motors' do not.
    float rxBandwidth = 99.97;        // Receive bandwidth in kHz.  Value from 58.03 to 812.50.  Default is 99.97kHz.
    int8_t txPower = 10;              // Transmission power, exact table: {-30, -20, -15, -10, -6, 0, 5, 7, 10, 11, 12}.
    uint16_t txGap = 100;
    void fromJSON(JsonObject& obj);
    void toJSON(JsonFormatter& json);
    void save();
    void load();
    void apply();
    void removeNVSKey(const char *key);
};
// What a radio pin must be able to do, depending on the line it is assigned to.
enum class radio_pin_role : uint8_t { tx_bitbang, spi_out, spi_in };
// nullptr if the pin suits the role, else the error CODE carried by the HTTP 400 and translated by
// the UI. radioPinFaultText() gives the English sentence; both come from the same test.
const char *radioPinFault(int pin, radio_pin_role role);
const char *radioPinFaultText(const char *code);

class Transceiver {
  private:
    static void handleReceive();
    bool _received = false;
    somfy_frame_t frame;
  public:
    transceiver_config_t config;
    bool printBuffer = false;
    void toJSON(JsonFormatter& json);
    bool fromJSON(JsonObject& obj);
    bool save();
    bool begin();
    void loop();
    bool end();
    bool receive(somfy_rx_t *rx);
    void clearReceived();
    void enableReceive();
    void disableReceive();
    somfy_frame_t& lastFrame();
    void sendFrame(byte *frame, uint8_t sync, uint8_t bitLength = 56);
    void beginTransmit();
    void endTransmit();
    bool rxBusy();
    void emitFrame(somfy_frame_t *frame, somfy_rx_t *rx = nullptr);
    // Frequency scan start/stop is DEFERRED to the main task: these drive the CC1101 over SPI,
    // attach/detach interrupts and write rxmode/currFreq/markFreq/markRSSI, which
    // processFrequencyScan() uses on loopTask (core 1). Run from a web handler they would race it
    // on async_tcp (core 0). Handlers post a request and Transceiver::loop() runs it; the client
    // only waits for no error, the result comes over the socket.
    //
    // Deliberately NOT applied to device commands, which also transmit from async_tcp: their HTTP
    // reply leaves AFTER the frame, so a success means the frame was sent. Deferring would break
    // that guarantee.
    enum scan_request_t : uint8_t { SCAN_REQ_NONE = 0, SCAN_REQ_BEGIN, SCAN_REQ_END };
    std::atomic<uint8_t> scanRequest{SCAN_REQ_NONE};
    // save() runs on async_tcp and does not touch the CC1101: apply() runs from loop().
    std::atomic<bool> applyRequested{false};
    void requestFrequencyScan(bool begin) { this->scanRequest.store(begin ? SCAN_REQ_BEGIN : SCAN_REQ_END); }
    void beginFrequencyScan();
    void endFrequencyScan();
    void processFrequencyScan(bool received = false);
    void emitFrequencyScan(uint8_t num = 255);
    bool usesPin(uint8_t pin);
};
#endif
