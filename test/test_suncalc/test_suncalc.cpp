// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include <unity.h>
#include "SunCalc.h"

void setUp() {}
void tearDown() {}

// Reference times: US Naval Observatory (aa.usno.navy.mil/data/RS_OneDay), UTC, rounded to the
// minute. SunCalc takes the position of the sun at 00:00 UTC, not at the event: over 2026 that costs
// up to 0.8 min on sunrise and 1.8 min on sunset at the places below. Half a minute more covers the
// rounding of the reference.
static const float RISE_TOLERANCE_MIN = 1.5f;
static const float SET_TOLERANCE_MIN = 2.5f;

struct sun_case_t {
  const char *name;
  int y, m, d;
  float lat, lon;
  int riseH, riseM, setH, setM;
};
static const sun_case_t CASES[] = {
  {"Greenwich, March equinox",  2026, 3, 20,  51.48f,   0.00f,  6,  3, 18, 13},
  {"Greenwich, June solstice",  2026, 6, 21,  51.48f,   0.00f,  3, 43, 20, 21},
  {"Greenwich, Dec solstice",   2026, 12, 21, 51.48f,   0.00f,  8,  3, 15, 53},
  {"Paris, leap day",           2024, 2, 29,  48.85f,   2.35f,  6, 34, 17, 33},
  {"Paris, October",            2026, 10, 15, 48.85f,   2.35f,  6, 11, 17,  1},
  {"Equator, January 1st",      2026, 1, 1,    0.00f,   0.00f,  6,  0, 18,  7},
  {"Sydney, June solstice",     2026, 6, 21, -33.87f, 151.21f, 21,  0,  6, 54},
  {"Sydney, Dec solstice",      2026, 12, 21, -33.87f, 151.21f, 18, 41,  9,  5},
  {"New York, June solstice",   2026, 6, 21,  40.71f, -74.01f,  9, 25,  0, 31},
};

// Far from Greenwich an event belongs to the previous or next UTC day: compare the time of day.
static float clockGap(float minutes, int h, int m) {
  float gap = fmodf(minutes - (h * 60 + m), 1440.0f);
  if(gap > 720.0f) gap -= 1440.0f;
  if(gap < -720.0f) gap += 1440.0f;
  return gap;
}

static void test_matches_almanac() {
  for(const sun_case_t &c : CASES) {
    float rise = 0, set = 0;
    TEST_ASSERT_TRUE_MESSAGE(SunCalc::calculate(c.y, c.m, c.d, c.lat, c.lon, rise, set), c.name);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(RISE_TOLERANCE_MIN, 0.0f, clockGap(rise, c.riseH, c.riseM), c.name);
    TEST_ASSERT_FLOAT_WITHIN_MESSAGE(SET_TOLERANCE_MIN, 0.0f, clockGap(set, c.setH, c.setM), c.name);
    TEST_ASSERT_TRUE_MESSAGE(rise < set, c.name);
  }
}
// The results stay around the LOCAL day asked for, not folded back into [0,1440).
static void test_far_longitudes_are_not_wrapped() {
  float rise = 0, set = 0;
  TEST_ASSERT_TRUE(SunCalc::calculate(2026, 6, 21, -33.87f, 151.21f, rise, set));
  TEST_ASSERT_TRUE(rise < 0.0f);     // Sydney: sunrise is on the previous UTC day
  TEST_ASSERT_TRUE(SunCalc::calculate(2026, 6, 21, 40.71f, -74.01f, rise, set));
  TEST_ASSERT_TRUE(set > 1440.0f);   // New York: sunset is on the next UTC day
}
static void test_no_event_beyond_the_polar_circle() {
  float rise = 0, set = 0;
  TEST_ASSERT_FALSE(SunCalc::calculate(2026, 6, 21, 69.65f, 18.96f, rise, set));   // Tromso, midnight sun
  TEST_ASSERT_FALSE(SunCalc::calculate(2026, 12, 21, 69.65f, 18.96f, rise, set));  // Tromso, polar night
}
static void test_to_epoch() {
  TEST_ASSERT_EQUAL_INT64(0, SunCalc::toEpoch(1970, 1, 1, 0));
  TEST_ASSERT_EQUAL_INT64(951782400, SunCalc::toEpoch(2000, 2, 29, 0));
  TEST_ASSERT_EQUAL_INT64(1709164800, SunCalc::toEpoch(2024, 2, 29, 0));
  TEST_ASSERT_EQUAL_INT64(1709251200, SunCalc::toEpoch(2024, 3, 1, 0));
  TEST_ASSERT_EQUAL_INT64(4107542400, SunCalc::toEpoch(2100, 3, 1, 0));            // 2100 is not a leap year
}
static void test_to_epoch_crosses_midnight() {
  TEST_ASSERT_EQUAL_INT64(SunCalc::toEpoch(2025, 12, 31, 1430), SunCalc::toEpoch(2026, 1, 1, -10));
  TEST_ASSERT_EQUAL_INT64(SunCalc::toEpoch(2026, 1, 1, 10), SunCalc::toEpoch(2025, 12, 31, 1450));
  TEST_ASSERT_EQUAL_INT64(30, SunCalc::toEpoch(1970, 1, 1, 0.5f));
}

int main(int, char **) {
  UNITY_BEGIN();
  RUN_TEST(test_matches_almanac);
  RUN_TEST(test_far_longitudes_are_not_wrapped);
  RUN_TEST(test_no_event_beyond_the_polar_circle);
  RUN_TEST(test_to_epoch);
  RUN_TEST(test_to_epoch_crosses_midnight);
  return UNITY_END();
}
