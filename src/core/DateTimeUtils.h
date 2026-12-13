#pragma once

#include "core/AstroTypes.h"

namespace jyotish {

double localToJulianDayUT(const BirthData& data);
double normalizeDegrees(double value);
double signIndex(double siderealLongitude);
double degreesWithinSign(double siderealLongitude);

void julianDayToGregorian(double julianDay, int& year, int& month, int& day);

// 儒略日 → 日期 + 时分秒（含秒的小数），用于把 UTC 儒略日换回本地时刻。
void julianDayToDateTime(double julianDay, int& year, int& month, int& day, int& hour,
                         int& minute, double& second);

}  // namespace jyotish
