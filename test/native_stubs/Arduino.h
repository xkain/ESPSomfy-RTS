// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
// Host stand-in for the Arduino core: only what the files built by [env:native] use.
#ifndef NATIVE_STUB_ARDUINO_H
#define NATIVE_STUB_ARDUINO_H
#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <time.h>

typedef uint8_t byte;
class String;
#define HEX 16

struct SerialStub {
  template <typename... A> void print(A...) {}
  template <typename... A> void println(A...) {}
};
inline SerialStub Serial;
#endif
