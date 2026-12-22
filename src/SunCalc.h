// SPDX-License-Identifier: AGPL-3.0-or-later
// SPDX-FileCopyrightText: 2026 xkain <https://github.com/xkain>
// Additional terms under AGPL-3.0 section 7(b): see LICENSE.ADDITIONAL-TERMS
#ifndef SUNCALC_H
#define SUNCALC_H
#include <Arduino.h>

// Sunrise/sunset with the NOAA method (Meeus, "Astronomical Algorithms"), no external dependency.
// Error under one minute against known references. About fifteen trig calls, run once a day.
class SunCalc {
  public:
    // Returns false when there is no event that day (polar night or day, beyond ~66.5 deg).
    // Results are UTC minutes since midnight and may fall a few minutes outside [0,1440): convert
    // with toEpoch() + localtime_r() so the libc applies the time zone and DST (NTPSettings::apply()).
    // Single precision on purpose: double pulls in ~10 KB of double libm. The Julian day (~2451545)
    // does not fit a float, so it stays an integer until J2000 is subtracted.
    static bool calculate(int year, int month, int day, float latitude, float longitude,
                          float &sunriseUtcMinutes, float &sunsetUtcMinutes);
    // UTC civil date + UTC minutes -> Unix epoch. Pure arithmetic (Howard Hinnant) rather than
    // timegm (GNU extension missing from some framework libcs) or mktime (uses the local zone).
    static time_t toEpoch(int year, int month, int day, float utcMinutes);
};
#endif
