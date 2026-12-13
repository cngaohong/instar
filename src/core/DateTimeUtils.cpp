#include "core/DateTimeUtils.h"

#include <cmath>

#include "swephexp.h"

namespace jyotish {

double localToJulianDayUT(const BirthData& data) {
    double localHours = data.hour + data.minute / 60.0 + data.second / 3600.0;
    double offset = data.timezoneHours + (data.daylightSaving ? 1.0 : 0.0);
    double utHours = localHours - offset;

    int utDay = data.day;
    int utMonth = data.month;
    int utYear = data.year;
    while (utHours < 0.0) {
        utHours += 24.0;
        --utDay;
        if (utDay < 1) {
            --utMonth;
            if (utMonth < 1) {
                utMonth = 12;
                --utYear;
            }
            utDay = 31;
        }
    }
    while (utHours >= 24.0) {
        utHours -= 24.0;
        ++utDay;
        if (utDay > 31) {
            utDay = 1;
            ++utMonth;
            if (utMonth > 12) {
                utMonth = 1;
                ++utYear;
            }
        }
    }
    return swe_julday(utYear, utMonth, utDay, utHours, SE_GREG_CAL);
}

double normalizeDegrees(double value) {
    double result = std::fmod(value, 360.0);
    if (result < 0.0) result += 360.0;
    return result;
}

double signIndex(double siderealLongitude) {
    return static_cast<int>(normalizeDegrees(siderealLongitude) / 30.0);
}

double degreesWithinSign(double siderealLongitude) {
    return normalizeDegrees(siderealLongitude) - signIndex(siderealLongitude) * 30.0;
}

void julianDayToGregorian(double julianDay, int& year, int& month, int& day) {
    double unusedHour = 0.0;
    swe_revjul(julianDay, SE_GREG_CAL, &year, &month, &day, &unusedHour);
}

void julianDayToDateTime(double julianDay, int& year, int& month, int& day, int& hour,
                         int& minute, double& second) {
    double decimalHour = 0.0;
    swe_revjul(julianDay, SE_GREG_CAL, &year, &month, &day, &decimalHour);
    // 四舍五入到秒，避免 59.9999 秒被截成 59 秒后的边界问题。
    double totalSeconds = std::round(decimalHour * 3600.0);
    if (totalSeconds >= 86400.0) {
        totalSeconds -= 86400.0;
        julianDayToGregorian(julianDay + 1.0, year, month, day);
    }
    hour = static_cast<int>(totalSeconds / 3600.0);
    minute = static_cast<int>((totalSeconds - hour * 3600.0) / 60.0);
    second = totalSeconds - hour * 3600.0 - minute * 60.0;
}

}  // namespace jyotish
