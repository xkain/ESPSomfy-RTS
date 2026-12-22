// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#include "SunCalc.h"
#include <math.h>

// Days since 1970-01-01 for a UTC civil date. Howard Hinnant's algorithm (public domain,
// http://howardhinnant.github.io/date_algorithms.html).
static long daysFromCivil(int y, int m, int d) {
  y -= (m <= 2) ? 1 : 0;
  const long era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = (unsigned)(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097L + (long)doe - 719468L;
}

time_t SunCalc::toEpoch(int year, int month, int day, float utcMinutes) {
  long days = daysFromCivil(year, month, day);
  return (time_t)(days * 86400L + lroundf(utcMinutes * 60.0f));
}

// Arduino's radians()/degrees() use double constants and would promote the whole expression.
static inline float radf(float deg) { return deg * 0.017453292f; }
static inline float degf(float rad) { return rad * 57.29578f; }

bool SunCalc::calculate(int year, int month, int day, float lat, float lon,
                        float &sunriseUtcMinutes, float &sunsetUtcMinutes) {
  int y = year, m = month;
  if(m <= 2) { y -= 1; m += 12; }
  int a = y / 100;
  int b = 2 - a + a / 4;
  // Integer Julian day at 12:00 UTC: floor(365.25 (y+4716)) = 1461 (y+4716) / 4 and
  // floor(30.6001 (m+1)) = 306001 (m+1) / 10000, exact for m+1 in [4, 15].
  long jdn = (1461L * (y + 4716)) / 4 + (306001L * (m + 1)) / 10000 + day + b - 1524;
  // Julian centuries since J2000.0, at 00:00 UTC (jdn - 0.5).
  float jc = ((float)(jdn - 2451545L) - 0.5f) / 36525.0f;

  // Mean solar geometry + equation of center -> true ecliptic longitude.
  float gml = fmodf(280.46646f + jc * (36000.76983f + jc * 0.0003032f), 360.0f);
  if(gml < 0) gml += 360.0f;
  float gma = 357.52911f + jc * (35999.05029f - 0.0001537f * jc);
  float ecc = 0.016708634f - jc * (0.000042037f + 0.0000001267f * jc);
  float gmaRad = radf(gma);
  float ctr = sinf(gmaRad) * (1.914602f - jc * (0.004817f + 0.000014f * jc))
            + sinf(2 * gmaRad) * (0.019993f - 0.000101f * jc)
            + sinf(3 * gmaRad) * 0.000289f;
  // Apparent ecliptic longitude (nutation + aberration) and corrected obliquity.
  float al = gml + ctr - 0.00569f - 0.00478f * sinf(radf(125.04f - 1934.136f * jc));
  float oe = 23.0f + (26.0f + (21.448f - jc * (46.815f + jc * (0.00059f - jc * 0.001813f))) / 60.0f) / 60.0f;
  float oc = oe + 0.00256f * cosf(radf(125.04f - 1934.136f * jc));
  float decl = degf(asinf(sinf(radf(oc)) * sinf(radf(al))));

  // Equation of time (true minus mean solar noon).
  float t = tanf(radf(oc / 2.0f));
  float vy = t * t;
  float eot = 4.0f * degf(
      vy * sinf(2 * radf(gml))
      - 2 * ecc * sinf(gmaRad)
      + 4 * ecc * vy * sinf(gmaRad) * cosf(2 * radf(gml))
      - 0.5f * vy * vy * sinf(4 * radf(gml))
      - 1.25f * ecc * ecc * sinf(2 * gmaRad));

  // 90.833 deg = apparent solar radius + standard refraction: upper limb on the horizon, the
  // convention used by public almanacs.
  float cosH = cosf(radf(90.833f)) / (cosf(radf(lat)) * cosf(radf(decl)))
             - tanf(radf(lat)) * tanf(radf(decl));
  if(cosH > 1.0f || cosH < -1.0f) return false; // polar night or polar day
  float ha = degf(acosf(cosH)); // half day length, in degrees of Earth rotation

  float solarNoon = 720.0f - 4.0f * lon - eot; // minutes UTC
  sunriseUtcMinutes = solarNoon - 4.0f * ha;
  sunsetUtcMinutes  = solarNoon + 4.0f * ha;
  return true;
}
