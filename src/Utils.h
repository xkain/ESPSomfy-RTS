// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2023 Robert Strouse <https://github.com/rstrouse>
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef utils_h
#define utils_h
#include <Arduino.h>
#include <atomic>
#include <esp_task_wdt.h>

// Feeds the watchdog ONLY if the current task is subscribed. Only loopTask is (setup()), but some
// functions also run on the Arduino/WiFi event task (e.g. NetManager::setConnected() from
// networkEvent()), where IDF 5 logs "task_wdt: esp_task_wdt_reset: task not found" at level E.
// esp_task_wdt_status() exists in IDF 4.4 and 5.5: no version guard needed.
[[maybe_unused]] static void wdtReset() {
  if(esp_task_wdt_status(nullptr) == ESP_OK) esp_task_wdt_reset();
}


// Three logging levels: TRACE* = dev traces, compiled out of releases (-D FW_TRACE=1 in
// [env:esp32_dev]); DBG_* (ConfigSettings.h) = user setting enableDebugLogs, always compiled;
// plain Serial = boot and errors. TRACE_ONLY(stmt) also drops a call made only for tracing, so
// gc-sections removes the function itself.
#ifndef FW_TRACE
#define FW_TRACE 0
#endif
#if FW_TRACE
#define TRACE(...)       Serial.print(__VA_ARGS__)
#define TRACELN(...)     Serial.println(__VA_ARGS__)
#define TRACEF(...)      Serial.printf(__VA_ARGS__)
#define TRACE_ONLY(stmt) stmt
#define DEBUG_SOMFY Serial
#else
#define TRACE(...)       do {} while(0)
#define TRACELN(...)     do {} while(0)
#define TRACEF(...)      do {} while(0)
#define TRACE_ONLY(stmt) do {} while(0)
// Silent stream for DEBUG_SOMFY.print(...): empty methods emit no code, and since DEBUG_SOMFY is
// not a macro here, `#ifdef DEBUG_SOMFY` blocks compile out too.
struct NullTrace {
  template<typename... A> size_t print(A&&...) { return 0; }
  template<typename... A> size_t println(A&&...) { return 0; }
  template<typename... A> size_t printf(A&&...) { return 0; }
};
static NullTrace DEBUG_SOMFY;
#endif




[[maybe_unused]] static void SETCHARPROP(char *prop, const char *value, size_t size) {strncpy(prop, value, size); prop[size - 1] = '\0';}

// Escapes a string for use as the VALUE of a hand-built JSON string. API error messages embed
// user-typed device names: an unescaped quote or backslash makes the body invalid, the client
// (xhr.responseType = json) gets null and shows "500: Service Error" instead of the real message.
String jsonEscape(const char *s);

// Can this pin be driven as an OUTPUT without crashing the device? Excludes:
//   - pins missing on the variant or input-only (34-39 on classic ESP32): GPIO_IS_VALID_OUTPUT_GPIO;
//   - internal SPI flash pins (6-11 on classic ESP32): the SDK accepts them, writing kills flash
//     access and crashes at once;
//   - PSRAM pins on WROVER modules (16/17), same effect; checked at runtime because the same esp32
//     binary runs on both.
// Used wherever a pin number comes from the network (radioPinFault, SomfyShade::validateJSON).
// Says nothing about availability: conflicts between radio, Ethernet and devices are somfyPinInUse().
bool isUsableOutputPin(int pin);
// Same for a pin that is only READ: 34-39 (input-only on classic ESP32) are accepted, as several
// preset boards use them for RX. Flash and PSRAM pins stay excluded.
bool isUsableInputPin(int pin);

static void _ltrim(char *str) {
  int s = 0, j, k = 0;
  int e = strlen(str);
  while(s < e && (str[s] == ' ' || str[s] == '\n' || str[s] == '\r' || str[s] == '\t' || str[s] == '"')) s++;
  if(s > 0) {
    for(j = s; j < e; j++) {
      str[k] = str[j];
      k++;
    }
    str[k] = '\0';
  }
}
static void _rtrim(char *str) {
  int e = strlen(str) - 1;
  while(e >= 0 && (str[e] == ' ' || str[e] == '\n' || str[e] == '\r' || str[e] == '\t' || str[e] == '"')) {str[e] = '\0'; e--;}
}
[[maybe_unused]] static void _trim(char *str) { _ltrim(str); _rtrim(str); }
// Removes a trailing incomplete UTF-8 sequence after a byte-wise truncation. strlcpy() cuts at
// the Nth BYTE: an orphan lead byte makes every JSON that reserializes the name invalid for strict
// UTF-8 consumers such as Home Assistant (browsers silently replace it). Invalid UTF-8 (bad lead
// byte, only continuation bytes) is truncated the same way.
[[maybe_unused]] static void _trimPartialUtf8(char *str) {
  size_t len = strlen(str);
  if(len == 0) return;
  // Walk back to the LEAD byte of the last sequence (continuation bytes are 10xxxxxx). The
  // unsigned char cast matters: `char` is SIGNED on xtensa.
  size_t i = len;
  while(i > 0 && ((unsigned char)str[i - 1] & 0xC0) == 0x80) i--;
  if(i == 0) { str[0] = '\0'; return; } // only continuation bytes
  const unsigned char lead = (unsigned char)str[i - 1];
  size_t need;
  if((lead & 0x80) == 0x00) need = 1;       // ASCII
  else if((lead & 0xE0) == 0xC0) need = 2;
  else if((lead & 0xF0) == 0xE0) need = 3;
  else if((lead & 0xF8) == 0xF0) need = 4;
  else { str[i - 1] = '\0'; return; }       // invalid lead byte
  // Bytes actually present for this sequence, terminator excluded.
  if((len - (i - 1)) < need) str[i - 1] = '\0';
}
// Secret comparison (PIN, password, token) without early exit on the first differing byte.
bool secureEquals(const char *a, const char *b);
// Use wherever user input is copied into a fixed-size field that is later serialized (device,
// room, group and schedule names, hostname, MQTT topics, credentials). Same signature as strlcpy().
[[maybe_unused]] static size_t strlcpyUtf8(char *dst, const char *src, size_t size) {
  size_t r = strlcpy(dst, src, size);
  if(r >= size) _trimPartialUtf8(dst); // truncated
  return r;
}
// reboot is atomic: read by loop() on loopTask, written by web handlers on async_tcp. rebootTime is
// a plain uint32_t: writers set it BEFORE reboot=true, and seq_cst ordering makes a reader that sees
// reboot==true also see the final rebootTime.
struct rebootDelay_t {
  std::atomic<bool> reboot{false};
  uint32_t rebootTime = 0;
  // Wipe before reboot: 0 none, 1 everything except network and radio, 2 factory.
  // Written before reboot=true, like rebootTime.
  uint8_t wipe = 0;
};
[[maybe_unused]] static bool toBoolean(const char *str, bool def) {
  if(!str) return def;
  if(strlen(str) == 0) return def;
  else if(str[0] == 't' || str[0] == 'T' || str[0] == '1') return true;
  else if(str[0] == 'f' || str[0] == 'F' || str[0] == '0') return false;
  return def;
}

class Timestamp {
  char _timeBuffer[128];
  public:
    time_t getUTC();
    time_t getUTC(time_t epoch);
    char * getISOTime();
    char * getISOTime(time_t epoch);
    char * formatISO(struct tm *dt, int tz);
    int tzOffset();
    static time_t parseUTCTime(const char *buff);
    static time_t mkUTCTime(struct tm *dt);
    static int calcTZOffset(time_t *dt);
    static time_t now();
    static unsigned long epoch();
};
// Sort an array
template<typename AnyType> void sortArray(AnyType array[], size_t sizeOfArray);
// Sort in reverse
template<typename AnyType> void sortArrayReverse(AnyType array[], size_t sizeOfArray);
// Sort an array with custom comparison function
template<typename AnyType> void sortArray(AnyType array[], size_t sizeOfArray, bool (*largerThan)(AnyType, AnyType));
// Sort in reverse with custom comparison function
template<typename AnyType> void sortArrayReverse(AnyType array[], size_t sizeOfArray, bool (*largerThan)(AnyType, AnyType));
namespace ArduinoSort {
  template<typename AnyType> bool builtinLargerThan(AnyType first, AnyType second) { return first > second; }
  template<typename AnyType> void insertionSort(AnyType array[], size_t sizeOfArray, bool reverse, bool (*largerThan)(AnyType, AnyType)) { for (size_t i = 1; i < sizeOfArray; i++) {
    for (size_t j = i; j > 0 && (largerThan(array[j-1], array[j]) != reverse); j--) {
        AnyType tmp = array[j-1];
        array[j-1] = array[j];
        array[j] = tmp;
      }
    }
  }
}
template<typename AnyType> void sortArray(AnyType array[], size_t sizeOfArray) { ArduinoSort::insertionSort(array, sizeOfArray, false, ArduinoSort::builtinLargerThan); }
template<typename AnyType> void sortArrayReverse(AnyType array[], size_t sizeOfArray) { ArduinoSort::insertionSort(array, sizeOfArray, true, ArduinoSort::builtinLargerThan); }
template<typename AnyType> void sortArray(AnyType array[], size_t sizeOfArray, bool (*largerThan)(AnyType, AnyType)) { ArduinoSort::insertionSort(array, sizeOfArray, false, largerThan); }
template<typename AnyType> void sortArrayReverse(AnyType array[], size_t sizeOfArray, bool (*largerThan)(AnyType, AnyType)) { ArduinoSort::insertionSort(array, sizeOfArray, true, largerThan); }
#endif
