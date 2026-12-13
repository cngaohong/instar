#include "core/VimshottariDasha.h"

#include <array>

#include "core/DateTimeUtils.h"

namespace jyotish {

namespace {
constexpr double kJulianYear = 365.24225;
constexpr double kNakshatraSpan = 360.0 / 27.0;

const std::array<Planet, 9> kLordSequence = {
    Planet::Ketu, Planet::Venus, Planet::Sun, Planet::Moon, Planet::Mars,
    Planet::Rahu, Planet::Jupiter, Planet::Saturn, Planet::Mercury
};

const std::array<int, 9> kLordYears = {7, 20, 6, 10, 7, 18, 16, 19, 17};

int nakshatraIndex(double siderealLongitude) {
    const double normalized = normalizeDegrees(siderealLongitude);
    return static_cast<int>(normalized / kNakshatraSpan) % 27;
}

double elapsedFraction(double siderealLongitude) {
    const double normalized = normalizeDegrees(siderealLongitude);
    const int index = nakshatraIndex(normalized);
    return (normalized - index * kNakshatraSpan) / kNakshatraSpan;
}

int sequenceIndex(Planet lord) {
    for (std::size_t i = 0; i < kLordSequence.size(); ++i) {
        if (kLordSequence[i] == lord) return static_cast<int>(i);
    }
    return 0;
}

DashaPeriod makePeriod(Planet lord, double startJulianDay, double years) {
    DashaPeriod period;
    period.lord = lord;
    period.startJulianDay = startJulianDay;
    period.endJulianDay = startJulianDay + years * kJulianYear;
    julianDayToGregorian(period.startJulianDay, period.startYear, period.startMonth, period.startDay);
    julianDayToGregorian(period.endJulianDay, period.endYear, period.endMonth, period.endDay);
    return period;
}

// 把父周期（主星 parentLord、名义起点 nominalStart、名义全长 nominalDays）等比细分成 9 个子周期。
// 名义起点 = 未截断的起点：出生所在的第一个大运在出生前就已开始，只有名义起点才能让子周期正确对齐。
std::vector<DashaPeriod> subPeriods(Planet parentLord, double nominalStart, double nominalDays) {
    const int lordIndex = sequenceIndex(parentLord);
    std::vector<DashaPeriod> periods;
    periods.reserve(kLordSequence.size());
    double cursor = nominalStart;
    for (std::size_t step = 0; step < kLordSequence.size(); ++step) {
        const int innerIndex = (lordIndex + static_cast<int>(step)) % 9;
        const double days = nominalDays * kLordYears[innerIndex] / 120.0;
        periods.push_back(makePeriod(kLordSequence[innerIndex], cursor, days / kJulianYear));
        cursor += days;
    }
    return periods;
}
}  // namespace

std::vector<DashaPeriod> VimshottariDasha::mahadasha(double birthJulianDayUT, double moonSiderealLongitude) const {
    const int nak = nakshatraIndex(moonSiderealLongitude);
    const int startingLordIndex = nak % 9;
    const double remainingYears = kLordYears[startingLordIndex] * (1.0 - elapsedFraction(moonSiderealLongitude));

    std::vector<DashaPeriod> periods;
    periods.reserve(kLordSequence.size());
    double cursor = birthJulianDayUT;
    for (std::size_t step = 0; step < kLordSequence.size(); ++step) {
        const int lordIndex = (startingLordIndex + static_cast<int>(step)) % 9;
        const double years = (step == 0) ? remainingYears : kLordYears[lordIndex];
        periods.push_back(makePeriod(kLordSequence[lordIndex], cursor, years));
        cursor += years * kJulianYear;
    }
    return periods;
}

std::vector<DashaPeriod> VimshottariDasha::antardasha(const DashaPeriod& mahadashaPeriod) const {
    const int lordIndex = sequenceIndex(mahadashaPeriod.lord);
    const double fullDays = kLordYears[lordIndex] * kJulianYear;
    const double totalDays = mahadashaPeriod.endJulianDay - mahadashaPeriod.startJulianDay;

    // 出生所在的第一个大运是「余额」：其真实起点在出生之前。
    // 小运必须从这个真实起点铺排，否则会把余额误当成一个完整大运，
    // 得到的小运序列既错位、总长也不等于大运长度。
    const double elapsedDays = fullDays - totalDays;
    double cursor = mahadashaPeriod.startJulianDay - elapsedDays;

    std::vector<DashaPeriod> periods;
    periods.reserve(kLordSequence.size());
    for (std::size_t step = 0; step < kLordSequence.size(); ++step) {
        const int innerIndex = (lordIndex + static_cast<int>(step)) % 9;
        // 小运长度 = 大运全长 × 该主星年数 / 120。
        const double days = fullDays * kLordYears[innerIndex] / 120.0;
        periods.push_back(makePeriod(kLordSequence[innerIndex], cursor, days / kJulianYear));
        cursor += days;
    }
    return periods;
}

std::vector<DashaPeriod> VimshottariDasha::chainAt(double targetJulianDay, double birthJulianDayUT,
                                                  double moonSiderealLongitude, int depth) const {
    std::vector<DashaPeriod> chain;
    if (depth <= 0) return chain;

    const int startingLordIndex = nakshatraIndex(moonSiderealLongitude) % 9;
    const double elapsedYears =
        kLordYears[startingLordIndex] * elapsedFraction(moonSiderealLongitude);

    // 顶层父周期就是整个 120 年循环，起点取首个大运的名义起点（出生前那段也算）。
    double parentStart = birthJulianDayUT - elapsedYears * kJulianYear;
    double parentDays = 120.0 * kJulianYear;
    Planet parentLord = kLordSequence[startingLordIndex];

    for (int level = 0; level < depth; ++level) {
        const std::vector<DashaPeriod> subs = subPeriods(parentLord, parentStart, parentDays);
        const DashaPeriod* hit = nullptr;
        for (const DashaPeriod& period : subs) {
            if (targetJulianDay >= period.startJulianDay && targetJulianDay < period.endJulianDay) {
                hit = &period;
                break;
            }
        }
        if (hit == nullptr) hit = &subs.back();  // 落在 120 年周期之外时取末段，界面不留空

        DashaPeriod period = *hit;
        if (period.startJulianDay < birthJulianDayUT) {
            // 出生前就起运的部分不展示，起点截到出生时刻。
            period.startJulianDay = birthJulianDayUT;
            julianDayToGregorian(period.startJulianDay, period.startYear, period.startMonth,
                                 period.startDay);
        }
        chain.push_back(period);

        // 下一级用「未截断」的名义起点与全长。
        parentLord = hit->lord;
        parentStart = hit->startJulianDay;
        parentDays = hit->endJulianDay - hit->startJulianDay;
    }
    return chain;
}

}  // namespace jyotish
