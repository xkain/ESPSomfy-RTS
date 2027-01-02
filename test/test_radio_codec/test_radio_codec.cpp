// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <initializer_list>
#include <stdio.h>
#include <unity.h>
#include <ELECHOUSE_CC1101_SRC_DRV.h>
#include "somfy/SomfyRadioCodec.h"

void setUp() {}
void tearDown() {}

static const uint32_t ADDR = 0x123456;

static somfy_frame_t makeFrame(somfy_commands cmd, uint8_t bits = 56, uint16_t rcode = 0x1234, uint32_t addr = ADDR) {
  somfy_frame_t f;
  f.cmd = cmd;
  f.bitLength = bits;
  f.rollingCode = rcode;
  f.remoteAddress = addr;
  return f;
}
static somfy_frame_t decode(byte *bytes, uint8_t bits = 56) {
  somfy_frame_t f;
  f.bitLength = bits;
  f.decodeFrame(bytes);
  return f;
}

// --- Exact bytes on air ---

struct vector_t {
  const char *name;
  uint8_t key;
  somfy_commands cmd;
  uint16_t rcode;
  uint32_t addr;
  byte bytes[7];
};
// Computed apart from this code, from the public description of the RTS protocol: a mistake made in
// both encodeFrame() and decodeFrame() still shows here. They are not captures of a real remote.
static const vector_t VECTORS_56[] = {
  {"Up",     0xA7, somfy_commands::Up,     0x0001, 0x123456, {0xA7, 0x8E, 0x8E, 0x8F, 0x9D, 0xA9, 0xFF}},
  {"My",     0xA7, somfy_commands::My,     0x1234, 0x123456, {0xA7, 0xB8, 0xAA, 0x9E, 0x8C, 0xB8, 0xEE}},
  {"Down",   0xA7, somfy_commands::Down,   0xFFFF, 0xABCDEF, {0xA7, 0xEF, 0x10, 0xEF, 0x44, 0x89, 0x66}},
  {"Prog",   0xA0, somfy_commands::Prog,   0x0100, 0x000001, {0xA0, 0x22, 0x23, 0x23, 0x23, 0x23, 0x22}},
  {"Sensor", 0xA7, somfy_commands::Sensor, 0x0000, 0x123456, {0xA7, 0x43, 0x43, 0x43, 0x51, 0x65, 0x33}},
};
static void test_encode_56_exact_bytes() {
  for(const vector_t &v : VECTORS_56) {
    somfy_frame_t f = makeFrame(v.cmd, 56, v.rcode, v.addr);
    f.encKey = v.key;
    byte out[10] = {0};
    f.encodeFrame(out);
    TEST_ASSERT_EQUAL_HEX8_ARRAY_MESSAGE(v.bytes, out, 7, v.name);
  }
}
static void test_decode_56_exact_bytes() {
  for(const vector_t &v : VECTORS_56) {
    byte in[10] = {0};
    memcpy(in, v.bytes, 7);
    somfy_frame_t f = decode(in);
    TEST_ASSERT_TRUE_MESSAGE(f.valid, v.name);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(static_cast<byte>(v.cmd), static_cast<byte>(f.cmd), v.name);
    TEST_ASSERT_EQUAL_HEX16_MESSAGE(v.rcode, f.rollingCode, v.name);
    TEST_ASSERT_EQUAL_HEX32_MESSAGE(v.addr, f.remoteAddress, v.name);
    TEST_ASSERT_EQUAL_HEX8_MESSAGE(v.key, f.encKey, v.name);
    TEST_ASSERT_TRUE_MESSAGE(f.proto == radio_proto::RTS, v.name);
  }
}
// The three extra bytes of an 80-bit frame. They pin what the firmware sends today: a change here
// must be deliberate and tried on a real motor.
static void test_encode_80_extension_bytes() {
  static const struct { const char *name; somfy_commands cmd; byte ext[3]; } CASES[] = {
    {"Up",       somfy_commands::Up,       {0xC4, 0x20, 0x0A}},
    {"Down",     somfy_commands::Down,     {0xC4, 0x2C, 0x8E}},
    {"My",       somfy_commands::My,       {0xC4, 0x00, 0x19}},
    {"Prog",     somfy_commands::Prog,     {0xC4, 0x00, 0x19}},
    {"Stop",     somfy_commands::Stop,     {0xC4, 0x2F, 0xFA}},
    {"Favorite", somfy_commands::Favorite, {0xC4, 0x2C, 0x9F}},
  };
  for(const auto &c : CASES) {
    byte out[10] = {0};
    makeFrame(c.cmd, 80).encodeFrame(out);
    TEST_ASSERT_EQUAL_HEX8_ARRAY_MESSAGE(c.ext, out + 7, 3, c.name);
  }
}

// --- Round trips ---

static void checkRoundTrip(somfy_commands cmd, uint8_t bits, radio_proto proto) {
  char msg[48];
  snprintf(msg, sizeof(msg), "cmd 0x%02X, %u bits, proto %u", (unsigned)cmd, bits, (unsigned)proto);
  somfy_frame_t f = makeFrame(cmd, bits);
  f.proto = proto;
  byte out[10] = {0};
  f.encodeFrame(out);
  somfy_frame_t r = decode(out, bits);
  TEST_ASSERT_TRUE_MESSAGE(r.valid, msg);
  TEST_ASSERT_EQUAL_HEX8_MESSAGE(static_cast<byte>(cmd), static_cast<byte>(r.cmd), msg);
  TEST_ASSERT_TRUE_MESSAGE(r.proto == proto, msg);
  TEST_ASSERT_EQUAL_HEX16_MESSAGE(f.rollingCode, r.rollingCode, msg);
  TEST_ASSERT_EQUAL_HEX32_MESSAGE(f.remoteAddress, r.remoteAddress, msg);
}
static const somfy_commands BUTTONS[] = {
  somfy_commands::My, somfy_commands::Up, somfy_commands::MyUp, somfy_commands::Down, somfy_commands::MyDown,
  somfy_commands::UpDown, somfy_commands::MyUpDown, somfy_commands::Prog,
};
static void test_round_trip_rts() {
  for(somfy_commands cmd : BUTTONS) {
    checkRoundTrip(cmd, 56, radio_proto::RTS);
    checkRoundTrip(cmd, 80, radio_proto::RTS);
  }
  checkRoundTrip(somfy_commands::SunFlag, 56, radio_proto::RTS);
  checkRoundTrip(somfy_commands::Flag, 56, radio_proto::RTS);
}
static void test_round_trip_80_bit_commands() {
  checkRoundTrip(somfy_commands::Stop, 80, radio_proto::RTS);
  checkRoundTrip(somfy_commands::Favorite, 80, radio_proto::RTS);
  checkRoundTrip(somfy_commands::Toggle, 80, radio_proto::RTS);
}
static void test_round_trip_rtw_rtv() {
  for(radio_proto proto : {radio_proto::RTW, radio_proto::RTV}) {
    for(somfy_commands cmd : BUTTONS) checkRoundTrip(cmd, 56, proto);
    checkRoundTrip(somfy_commands::SunFlag, 56, proto);
    checkRoundTrip(somfy_commands::Flag, 56, proto);
  }
}
static void test_step_size_round_trip() {
  for(somfy_commands cmd : {somfy_commands::StepUp, somfy_commands::StepDown}) {
    for(int step = 0; step <= 127; step++) {
      somfy_frame_t f = makeFrame(cmd, 80);
      f.stepSize = step;
      byte out[10] = {0};
      f.encodeFrame(out);
      somfy_frame_t r = decode(out, 80);
      TEST_ASSERT_TRUE(r.valid);
      TEST_ASSERT_EQUAL_HEX8(static_cast<byte>(cmd), static_cast<byte>(r.cmd));
      TEST_ASSERT_EQUAL_UINT8(step == 0 ? 1 : step, r.stepSize);   // no size given: one step
    }
  }
}

// --- Repeats of an 80-bit frame ---

static void test_repeat_leaves_obfuscated_bytes_alone() {
  for(somfy_commands cmd : {somfy_commands::Up, somfy_commands::Down, somfy_commands::My, somfy_commands::Stop,
                            somfy_commands::Favorite, somfy_commands::Toggle, somfy_commands::StepUp, somfy_commands::StepDown}) {
    somfy_frame_t f = makeFrame(cmd, 80);
    byte first[10] = {0}, again[10];
    f.encodeFrame(first);
    memcpy(again, first, sizeof(again));
    for(uint8_t repeat = 1; repeat <= 20; repeat++) {
      f.encode80BitFrame(again, repeat);
      TEST_ASSERT_EQUAL_HEX8_ARRAY(first, again, 7);
      somfy_frame_t r = decode(again, 80);
      TEST_ASSERT_TRUE(r.valid);
      TEST_ASSERT_EQUAL_HEX8(static_cast<byte>(cmd), static_cast<byte>(r.cmd));
    }
  }
}
static void test_repeat_counter_byte() {
  somfy_frame_t f;
  TEST_ASSERT_EQUAL_UINT8(196, f.encode80Byte7(196, 0));
  TEST_ASSERT_EQUAL_UINT8(200, f.encode80Byte7(196, 1));
  TEST_ASSERT_EQUAL_UINT8(252, f.encode80Byte7(196, 14));
  TEST_ASSERT_EQUAL_UINT8(196, f.encode80Byte7(196, 15));   // wraps instead of overflowing the byte
}

// --- Frames to refuse ---

static void test_rejects_bad_checksum() {
  // Byte 6 is the last one obfuscated. A flip in an earlier byte also changes the byte after it once
  // decoded, and the two can cancel out in this 4-bit checksum.
  for(int bit = 0; bit < 8; bit++) {
    byte out[10] = {0};
    makeFrame(somfy_commands::Up).encodeFrame(out);
    out[6] ^= 1 << bit;
    TEST_ASSERT_FALSE(decode(out).valid);
  }
}
static void test_rejects_bad_80_bit_checksum() {
  for(int i = 7; i < 10; i++) {
    for(int bit = 0; bit < 8; bit++) {
      byte out[10] = {0};
      makeFrame(somfy_commands::Up, 80).encodeFrame(out);
      out[i] ^= 1 << bit;
      TEST_ASSERT_FALSE(decode(out, 80).valid);
      TEST_ASSERT_TRUE(decode(out, 56).valid);   // a 56-bit frame has no such bytes
    }
  }
}
static bool accepted(somfy_frame_t f) {
  byte out[10] = {0};
  f.encodeFrame(out);
  return decode(out).valid;
}
static void test_rejects_impossible_values() {
  TEST_ASSERT_FALSE(accepted(makeFrame(somfy_commands::Up, 56, 1, 0)));
  TEST_ASSERT_FALSE(accepted(makeFrame(somfy_commands::Up, 56, 1, 0xFFFFFF)));
  TEST_ASSERT_TRUE(accepted(makeFrame(somfy_commands::Up, 56, 1, 0xFFFFFE)));
  TEST_ASSERT_FALSE(accepted(makeFrame(somfy_commands::Up, 56, 0)));
  TEST_ASSERT_TRUE(accepted(makeFrame(somfy_commands::Sensor, 56, 0)));   // sensors may send code 0
  TEST_ASSERT_FALSE(accepted(makeFrame(somfy_commands::Unknown0)));
  TEST_ASSERT_FALSE(accepted(makeFrame(somfy_commands::UnknownD)));
  somfy_frame_t noKey = makeFrame(somfy_commands::Up);
  noKey.encKey = 0;
  TEST_ASSERT_FALSE(accepted(noKey));
  byte zeros[10] = {0};
  TEST_ASSERT_FALSE(decode(zeros).valid);
}

// --- Received frames ---

static void test_decode_from_receiver() {
  static somfy_rx_t rx;
  rx.clear();
  rx.bit_length = 80;
  rx.cpt_synchro_hw = 7;
  rx.pulseCount = 123;
  makeFrame(somfy_commands::Stop, 80).encodeFrame(rx.payload);
  ELECHOUSE_cc1101.rssi = -42;
  somfy_frame_t f;
  f.processed = true;
  f.decodeFrame(&rx);
  TEST_ASSERT_TRUE(f.valid);
  TEST_ASSERT_FALSE(f.processed);
  TEST_ASSERT_TRUE(f.cmd == somfy_commands::Stop);
  TEST_ASSERT_EQUAL_UINT8(80, f.bitLength);
  TEST_ASSERT_EQUAL_UINT8(7, f.hwsync);
  TEST_ASSERT_EQUAL_UINT16(123, f.pulseCount);
  TEST_ASSERT_EQUAL_INT(-42, f.rssi);
}
static void test_copy_repeat_and_new_frame() {
  somfy_frame_t last = makeFrame(somfy_commands::StepUp, 80);
  last.stepSize = 3;
  last.processed = true;
  somfy_frame_t same = last;
  last.copy(same);
  TEST_ASSERT_EQUAL_UINT8(1, last.repeats);
  TEST_ASSERT_TRUE(last.processed);

  somfy_frame_t next = makeFrame(somfy_commands::StepUp, 80, 0x1235);
  next.stepSize = 9;
  last.copy(next);
  TEST_ASSERT_EQUAL_UINT8(0, last.repeats);
  TEST_ASSERT_FALSE(last.processed);
  TEST_ASSERT_FALSE(last.synonym);
  TEST_ASSERT_EQUAL_HEX16(0x1235, last.rollingCode);
  TEST_ASSERT_EQUAL_UINT8(9, last.stepSize);
}
static void test_copy_synonym_stays_processed() {
  somfy_frame_t last = makeFrame(somfy_commands::My);
  last.processed = true;
  somfy_frame_t other = makeFrame(somfy_commands::Stop);   // same remote, same rolling code
  last.copy(other);
  TEST_ASSERT_TRUE(last.synonym);
  TEST_ASSERT_TRUE(last.processed);
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_encode_56_exact_bytes);
  RUN_TEST(test_decode_56_exact_bytes);
  RUN_TEST(test_encode_80_extension_bytes);
  RUN_TEST(test_round_trip_rts);
  RUN_TEST(test_round_trip_80_bit_commands);
  RUN_TEST(test_round_trip_rtw_rtv);
  RUN_TEST(test_step_size_round_trip);
  RUN_TEST(test_repeat_leaves_obfuscated_bytes_alone);
  RUN_TEST(test_repeat_counter_byte);
  RUN_TEST(test_rejects_bad_checksum);
  RUN_TEST(test_rejects_bad_80_bit_checksum);
  RUN_TEST(test_rejects_impossible_values);
  RUN_TEST(test_decode_from_receiver);
  RUN_TEST(test_copy_repeat_and_new_frame);
  RUN_TEST(test_copy_synonym_stays_processed);
  return UNITY_END();
}
