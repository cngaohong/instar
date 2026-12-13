#include "core/DashaTransitAnalysis.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

#include "core/DateTimeUtils.h"
#include "core/VimshottariDasha.h"

namespace jyotish {
namespace {

constexpr double kJulianYear = 365.24225;
constexpr double kKakshyaSpan = 30.0 / 8.0;  // 3°45'

double clamp01(double value) {
    if (value < 0.0) return 0.0;
    if (value > 1.0) return 1.0;
    return value;
}

int normalizeSign(int sign) { return ((sign % 12) + 12) % 12; }

int signOfPlanet(const NatalChart& chart, Planet planet) {
    for (const auto& position : chart.planets) {
        if (position.planet == planet) return normalizeSign(position.sign);
    }
    return -1;
}

bool contains(const std::vector<int>& values, int value) {
    return std::find(values.begin(), values.end(), value) != values.end();
}

// Kakshya 主星顺序（Ashtakavarga 贡献者索引）：
// 土(6)、木(4)、火(2)、日(0)、金(5)、水(3)、月(1)、上升(7)。
const std::array<int, 8> kKakshyaOrder = {6, 4, 2, 0, 5, 3, 1, 7};

DashaPeriod makePeriod(Planet lord, double startJulianDay, double years) {
    DashaPeriod period;
    period.lord = lord;
    period.startJulianDay = startJulianDay;
    period.endJulianDay = startJulianDay + years * kJulianYear;
    julianDayToGregorian(period.startJulianDay, period.startYear, period.startMonth, period.startDay);
    julianDayToGregorian(period.endJulianDay, period.endYear, period.endMonth, period.endDay);
    return period;
}

// 生成覆盖参考日期、且从该处起至少还有 8 个后续大运的序列。
// VimshottariDasha::mahadasha 只给出出生后的 9 个周期（共 120 年），
// 超出时按 120 年循环继续外推；早于出生的参考日按出生时刻处理（见下）。
std::vector<DashaPeriod> mahadashaSeries(double birthJulianDay,
                                         double moonSidereal,
                                         double referenceJulianDay,
                                         std::size_t& currentIndex) {
    VimshottariDasha engine;

    // 参考日早于出生时刻时按出生那一刻算。启动默认出生时刻取「此刻」，
    // 而运势页只到日期、参考点取当天正午，下午打开就会早几个小时；
    // 这类「还没出生」的参考日应落在出生所在的那段大运里，而不是直接报错。
    if (referenceJulianDay < birthJulianDay) referenceJulianDay = birthJulianDay;

    std::vector<DashaPeriod> series = engine.mahadasha(birthJulianDay, moonSidereal);

    std::array<double, 9> fullYears{};
    double knownSum = 0.0;
    for (int i = 1; i < 9; ++i) {
        fullYears[i] = (series[i].endJulianDay - series[i].startJulianDay) / kJulianYear;
        knownSum += fullYears[i];
    }
    fullYears[0] = 120.0 - knownSum;

    std::size_t nextCycleIndex = 0;
    for (int guard = 0; guard < 1000; ++guard) {
        int found = -1;
        for (std::size_t i = 0; i < series.size(); ++i) {
            if (referenceJulianDay >= series[i].startJulianDay &&
                referenceJulianDay < series[i].endJulianDay) {
                found = static_cast<int>(i);
                break;
            }
        }
        if (found >= 0 && series.size() - static_cast<std::size_t>(found) >= 9) {
            currentIndex = static_cast<std::size_t>(found);
            return series;
        }

        const int idx = nextCycleIndex % 9;
        const DashaPeriod next = makePeriod(series[idx].lord, series.back().endJulianDay, fullYears[idx]);
        series.push_back(next);
        ++nextCycleIndex;
    }
    throw std::runtime_error("Dasha: unable to locate the reference period");
}

DashaLordStrength buildStrength(const NatalChart& natal,
                                const AshtakavargaReport& av,
                                Planet lord) {
    DashaLordStrength strength;
    strength.lord = lord;

    const int sign = signOfPlanet(natal, lord);
    if (sign < 0) {
        strength.label = "无";
        return strength;
    }

    strength.sign = sign;
    strength.house = (sign - av.ascendantSign + 12) % 12 + 1;
    strength.houseSav = av.sarvaByHouse[strength.house - 1];

    const int index = DashaTransitAnalyzer::bavIndex(lord);
    strength.ownSignBindus = (index >= 0) ? av.bhinna[index][sign] : -1;

    const double savNorm = clamp01(strength.houseSav / 30.0);
    const double bavNorm =
        (strength.ownSignBindus >= 0) ? clamp01(strength.ownSignBindus / 5.0) : savNorm;
    strength.score = 100.0 * (0.6 * bavNorm + 0.4 * savNorm);
    strength.label = DashaTransitAnalyzer::strengthLabel(strength.score);
    return strength;
}

}  // namespace

int DashaTransitAnalyzer::bavIndex(Planet planet) {
    switch (planet) {
        case Planet::Sun: return 0;
        case Planet::Moon: return 1;
        case Planet::Mars: return 2;
        case Planet::Mercury: return 3;
        case Planet::Jupiter: return 4;
        case Planet::Venus: return 5;
        case Planet::Saturn: return 6;
        case Planet::Ascendant: return 7;
        default: return -1;  // Rahu / Ketu 没有 BAV 表
    }
}

std::vector<int> DashaTransitAnalyzer::favorableHouses(Planet planet) {
    switch (planet) {
        case Planet::Sun: return {3, 6, 10, 11};
        case Planet::Moon: return {1, 3, 6, 7, 10, 11};
        case Planet::Mars: return {3, 6, 11};
        case Planet::Mercury: return {2, 4, 6, 8, 10, 11};
        case Planet::Jupiter: return {2, 5, 7, 9, 11};
        case Planet::Venus: return {1, 2, 3, 4, 5, 8, 9, 11, 12};
        case Planet::Saturn: return {3, 6, 11};
        case Planet::Rahu:
        case Planet::Ketu: return {3, 6, 11};
        default: return {};
    }
}

int DashaTransitAnalyzer::vedhaHouse(Planet planet, int houseFromMoon) {
    switch (planet) {
        case Planet::Sun:
            if (houseFromMoon == 3) return 9;
            if (houseFromMoon == 6) return 12;
            if (houseFromMoon == 10) return 4;
            if (houseFromMoon == 11) return 5;
            break;
        case Planet::Moon:
            if (houseFromMoon == 1) return 5;
            if (houseFromMoon == 3) return 9;
            if (houseFromMoon == 6) return 12;
            if (houseFromMoon == 7) return 2;
            if (houseFromMoon == 10) return 4;
            if (houseFromMoon == 11) return 8;
            break;
        case Planet::Mercury:
            if (houseFromMoon == 2) return 5;
            if (houseFromMoon == 4) return 3;
            if (houseFromMoon == 6) return 9;
            if (houseFromMoon == 8) return 1;
            if (houseFromMoon == 10) return 8;
            if (houseFromMoon == 11) return 12;
            break;
        case Planet::Jupiter:
            if (houseFromMoon == 2) return 12;
            if (houseFromMoon == 5) return 4;
            if (houseFromMoon == 7) return 3;
            if (houseFromMoon == 9) return 10;
            if (houseFromMoon == 11) return 8;
            break;
        case Planet::Venus:
            if (houseFromMoon == 1) return 8;
            if (houseFromMoon == 2) return 7;
            if (houseFromMoon == 3) return 1;
            if (houseFromMoon == 4) return 10;
            if (houseFromMoon == 5) return 9;
            if (houseFromMoon == 8) return 5;
            if (houseFromMoon == 9) return 11;
            if (houseFromMoon == 11) return 6;
            if (houseFromMoon == 12) return 3;
            break;
        case Planet::Mars:
        case Planet::Saturn:
        case Planet::Rahu:
        case Planet::Ketu:
            if (houseFromMoon == 3) return 12;
            if (houseFromMoon == 6) return 9;
            if (houseFromMoon == 11) return 5;
            break;
        default:
            break;
    }
    return 0;
}

bool DashaTransitAnalyzer::vedhaExempt(Planet a, Planet b) {
    const bool sunSaturn = (a == Planet::Sun && b == Planet::Saturn) ||
                           (a == Planet::Saturn && b == Planet::Sun);
    const bool moonMercury = (a == Planet::Moon && b == Planet::Mercury) ||
                             (a == Planet::Mercury && b == Planet::Moon);
    return sunSaturn || moonMercury;
}

int DashaTransitAnalyzer::kakshyaLordAt(double degreesInSign) {
    int index = static_cast<int>(degreesInSign / kKakshyaSpan);
    if (index < 0) index = 0;
    if (index > 7) index = 7;
    return kKakshyaOrder[index];
}

std::string DashaTransitAnalyzer::verdictLabel(double score) {
    if (score >= 65.0) return "吉";
    if (score >= 40.0) return "平";
    return "凶";
}

std::string DashaTransitAnalyzer::strengthLabel(double score) {
    if (score >= 70.0) return "强";
    if (score >= 45.0) return "中";
    return "弱";
}

std::string DashaTransitAnalyzer::planetLabel(Planet planet) {
    switch (planet) {
        case Planet::Sun: return "太阳";
        case Planet::Moon: return "月亮";
        case Planet::Mars: return "火星";
        case Planet::Mercury: return "水星";
        case Planet::Jupiter: return "木星";
        case Planet::Venus: return "金星";
        case Planet::Saturn: return "土星";
        case Planet::Rahu: return "罗睺";
        case Planet::Ketu: return "计都";
        case Planet::Ascendant: return "上升";
    }
    return "未知";
}

DashaTransitReport DashaTransitAnalyzer::analyze(
    const NatalChart& natal,
    const std::vector<PlanetPosition>& transitPositions,
    double referenceJulianDay) {
    if (natal.planets.empty()) {
        throw std::runtime_error("DashaTransit: natal chart is empty");
    }

    const AshtakavargaReport av = AshtakavargaCalculator::compute(natal);

    DashaTransitReport report;
    report.referenceJulianDay = referenceJulianDay;
    julianDayToGregorian(referenceJulianDay, report.year, report.month, report.day);

    // ---- 大运 / 小运 ----
    double moonSidereal = natal.ascendantSidereal;
    for (const auto& position : natal.planets) {
        if (position.planet == Planet::Moon) {
            moonSidereal = position.siderealLongitude;
            break;
        }
    }

    std::size_t currentIndex = 0;
    const std::vector<DashaPeriod> series =
        mahadashaSeries(natal.julianDayUT, moonSidereal, referenceJulianDay, currentIndex);

    report.mahadasha = series[currentIndex];
    report.mahaStrength = buildStrength(natal, av, report.mahadasha.lord);

    VimshottariDasha engine;
    const std::vector<DashaPeriod> antars = engine.antardasha(report.mahadasha);
    report.antardasha = antars.front();
    for (const auto& period : antars) {
        if (referenceJulianDay >= period.startJulianDay &&
            referenceJulianDay < period.endJulianDay) {
            report.antardasha = period;
            break;
        }
    }
    report.antarStrength = buildStrength(natal, av, report.antardasha.lord);

    for (std::size_t step = 0; step < 9; ++step) {
        const DashaPeriod& period = series[currentIndex + step];
        DashaOutlook outlook;
        outlook.period = period;
        outlook.strength = buildStrength(natal, av, period.lord);
        report.mahadashaTimeline.push_back(outlook);
    }
    for (const auto& period : antars) {
        DashaOutlook outlook;
        outlook.period = period;
        outlook.strength = buildStrength(natal, av, period.lord);
        report.antardashaTimeline.push_back(outlook);
    }

    // ---- 行运 ----
    const int moonSign = signOfPlanet(natal, Planet::Moon);
    if (moonSign < 0) {
        throw std::runtime_error("DashaTransit: natal Moon is missing");
    }

    struct Raw {
        Planet planet;
        double longitude;
        int sign;
        int houseFromMoon;
        int houseFromLagna;
    };
    std::vector<Raw> raws;
    raws.reserve(transitPositions.size());
    for (const auto& position : transitPositions) {
        if (position.planet == Planet::Ascendant) continue;
        const double longitude = normalizeDegrees(position.siderealLongitude);
        const int sign = static_cast<int>(longitude / 30.0) % 12;
        Raw raw;
        raw.planet = position.planet;
        raw.longitude = longitude;
        raw.sign = sign;
        raw.houseFromMoon = (sign - moonSign + 12) % 12 + 1;
        raw.houseFromLagna = (sign - av.ascendantSign + 12) % 12 + 1;
        raws.push_back(raw);
    }

    double scoreSum = 0.0;
    for (const auto& raw : raws) {
        TransitJudgement entry;
        entry.planet = raw.planet;
        entry.siderealLongitude = raw.longitude;
        entry.sign = raw.sign;
        entry.houseFromMoon = raw.houseFromMoon;
        entry.houseFromLagna = raw.houseFromLagna;
        entry.signSav = av.sarva[raw.sign];

        const int bav = bavIndex(raw.planet);
        entry.ownBavBindus = (bav >= 0) ? av.bhinna[bav][raw.sign] : -1;

        entry.gocharaFavorable = contains(favorableHouses(raw.planet), raw.houseFromMoon);
        if (entry.gocharaFavorable) {
            entry.vedhaHouse = vedhaHouse(raw.planet, raw.houseFromMoon);
            if (entry.vedhaHouse > 0) {
                for (const auto& other : raws) {
                    if (other.planet == raw.planet) continue;
                    if (other.houseFromMoon != entry.vedhaHouse) continue;
                    // 日—土、月—水互不作 Vedha。
                    if (vedhaExempt(raw.planet, other.planet)) continue;
                    entry.vedhaActive = true;
                    entry.vedhaBy = other.planet;
                    break;
                }
            }
        }

        if (bav >= 0) {
            entry.kakshyaIndex =
                std::min(7, static_cast<int>((raw.longitude - raw.sign * 30.0) / kKakshyaSpan));
            entry.kakshyaLord = kakshyaLordAt(raw.longitude - raw.sign * 30.0);
            entry.kakshyaFavorable = av.prastara[bav][entry.kakshyaLord][raw.sign] != 0;
        }

        double score = 0.0;
        if (entry.gocharaFavorable) score += entry.vedhaActive ? 15.0 : 45.0;
        const double savNorm = clamp01(entry.signSav / 28.0);
        const double bavNorm =
            (entry.ownBavBindus >= 0) ? clamp01(entry.ownBavBindus / 5.0) : savNorm;
        score += 30.0 * bavNorm;
        score += 15.0 * savNorm;
        if (entry.kakshyaFavorable) score += 10.0;

        entry.score = score;
        entry.verdict = verdictLabel(score);
        scoreSum += score;

        if (raw.planet == report.mahadasha.lord) {
            report.mahaLordTransit = entry;
        }
        report.transits.push_back(entry);
    }

    if (!raws.empty()) {
        report.transitAverage = scoreSum / static_cast<double>(raws.size());
    }
    report.score = 0.40 * report.mahaStrength.score +
                   0.20 * report.antarStrength.score +
                   0.40 * report.transitAverage;
    report.verdict = verdictLabel(report.score);

    return report;
}

}  // namespace jyotish
