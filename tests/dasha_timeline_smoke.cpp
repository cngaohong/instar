#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include "core/DashaTimeline.h"
#include "core/Nakshatra.h"
#include "core/VimshottariDasha.h"

using namespace jyotish;

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "dasha_timeline_smoke FAILED: " << message << "\n";
        std::abort();
    }
}

void checkNear(double actual, double expected, double tolerance, const std::string& message) {
    if (std::fabs(actual - expected) > tolerance) {
        std::cerr << "dasha_timeline_smoke FAILED: " << message << " (expected " << expected
                  << ", got " << actual << ")\n";
        std::abort();
    }
}

// 示例盘：1990-01-01 12:00 UT，月亮恒星黄经 315°（水瓶 15°）。
// 宿 = 第 24 宿 Shatabhisha（index 23），故 23 % 9 = 5 → 罗睺起始。
constexpr double kBirthJd = 2447892.6667;
constexpr double kMoonLongitude = 315.0;

// 旧引擎按 DashaPeriod 工作，这里只转换它用到的字段（主星与区间）。
DashaPeriod toPeriod(const DashaNode& node) {
    DashaPeriod period;
    period.lord = node.lord;
    period.startJulianDay = node.startJulianDay;
    period.endJulianDay = node.endJulianDay;
    return period;
}

void testNakshatraTable() {
    check(Nakshatra::kCount == 27, "27 nakshatras");
    checkNear(Nakshatra::kSpan, 13.3333333333, 1e-6, "nakshatra span should be 13d20m");

    check(Nakshatra::indexOf(0.0) == 0, "0 deg Aries is Ashwini");
    check(Nakshatra::indexOf(13.0) == 0, "13 deg Aries still Ashwini");
    check(Nakshatra::indexOf(13.5) == 1, "13.5 deg Aries is Bharani");
    check(Nakshatra::indexOf(359.9) == 26, "359.9 deg is Revati");
    check(Nakshatra::indexOf(-1.0) == 26, "negative longitude wraps to Revati");
    check(Nakshatra::indexOf(360.0 + 1.0) == 0, "361 deg wraps to Ashwini");

    check(Nakshatra::padaOf(0.0) == 1, "pada 1 at start");
    check(Nakshatra::padaOf(3.4) == 2, "pada 2 at 3d20m");
    check(Nakshatra::padaOf(6.7) == 3, "pada 3 at 6d40m");
    check(Nakshatra::padaOf(13.0) == 4, "pada 4 near nakshatra end");

    // Vimshottari 主星按九曜循环：计都、金星、太阳、月亮、火星、罗睺、木星、土星、水星。
    const Planet expected[9] = {Planet::Ketu,  Planet::Venus, Planet::Sun,
                                Planet::Moon,  Planet::Mars,  Planet::Rahu,
                                Planet::Jupiter, Planet::Saturn, Planet::Mercury};
    for (int i = 0; i < 27; ++i) {
        check(Nakshatra::lordOf(i) == expected[i % 9], "lord cycle at nakshatra " + std::to_string(i));
        check(Nakshatra::info(i).index == i, "index field at nakshatra " + std::to_string(i));
        check(std::string(Nakshatra::info(i).sanskrit).size() > 2, "sanskrit name present");
    }
}

void testTimelineAgainstVimshottari() {
    const DashaTimelineReport report =
        DashaTimeline::build(kMoonLongitude, kBirthJd, kBirthJd + 1.0, DashaTimeline::kMaxDepth);

    check(report.moonNakshatra == 23, "moon nakshatra index");
    check(report.moonPada == 3, "moon pada");
    check(report.birthLord == Planet::Rahu, "birth mahadasha lord is Rahu");

    // 出生时罗睺大运已走过 62.5%，余额 6.75 年。
    checkNear(report.balanceYears, 6.75, 1e-9, "balance of first mahadasha");
    checkNear(report.elapsedYears, 11.25, 1e-9, "elapsed years before birth");
    checkNear(report.anchorJulianDay, kBirthJd - 11.25 * DashaTimeline::kJulianYear, 1e-9,
              "anchor precedes birth");

    check(report.mahadashas.size() >= 9, "at least one full 120-year cycle");
    check(report.mahadashas.front().lord == Planet::Rahu, "cycle starts with Rahu");

    // 第 1 段必须是完整 18 年，且终点与 VimshottariDasha 的首段一致。
    checkNear(report.mahadashas.front().lengthDays(), 18.0 * DashaTimeline::kJulianYear, 1e-6,
              "first mahadasha is a full 18 years");

    VimshottariDasha engine;
    const auto legacy = engine.mahadasha(kBirthJd, kMoonLongitude);
    check(legacy.size() == 9, "legacy engine returns 9 periods");
    checkNear(report.mahadashas.front().endJulianDay, legacy.front().endJulianDay, 1e-6,
              "first mahadasha end matches legacy engine");

    check(report.mahadashas.size() % 9 == 0, "periods come in complete 120-year cycles");
    double covered = 0.0;
    for (const auto& maha : report.mahadashas) covered += maha.lengthDays();
    checkNear(covered, (report.mahadashas.size() / 9) * 120.0 * DashaTimeline::kJulianYear, 1e-6,
              "every cycle sums to 120 years");

    // 三层定位：出生后一天应落在 罗睺 / ? / ? 的小运与中运内。
    check(report.currentPath.size() == 3, "current path has three levels");
    check(report.currentPath[0].lord == Planet::Rahu, "current mahadasha");
    check(report.currentPath[0].contains(kBirthJd + 1.0), "current mahadasha contains reference");
    check(report.currentPath[1].contains(kBirthJd + 1.0), "current antardasha contains reference");
    check(report.currentPath[2].contains(kBirthJd + 1.0), "current pratyantardasha contains reference");
    check(report.currentPath[0].level == 1 && report.currentPath[1].level == 2 &&
              report.currentPath[2].level == 3,
          "level numbering");

    // 小运与旧引擎逐项一致（第 2 个大运是完整周期，必然对得上）。
    const auto legacyAntars = engine.antardasha(toPeriod(report.mahadashas[1]));
    check(legacyAntars.size() == 9, "legacy antardasha returns 9 periods");
    check(report.mahadashas[1].children.size() == 9, "nine antardashas per mahadasha");
    for (int i = 0; i < 9; ++i) {
        check(report.mahadashas[1].children[i].lord == legacyAntars[i].lord,
              "antardasha lord " + std::to_string(i));
        checkNear(report.mahadashas[1].children[i].startJulianDay, legacyAntars[i].startJulianDay,
                  1e-6, "antardasha start " + std::to_string(i));
        checkNear(report.mahadashas[1].children[i].endJulianDay, legacyAntars[i].endJulianDay, 1e-6,
                  "antardasha end " + std::to_string(i));
    }
}

void testNestingSums() {
    const DashaTimelineReport report =
        DashaTimeline::build(kMoonLongitude, kBirthJd, kBirthJd + 1.0, DashaTimeline::kMaxDepth);

    for (const auto& maha : report.mahadashas) {
        check(maha.children.size() == 9, "nine antardashas");
        double sum = 0.0;
        for (const auto& antar : maha.children) {
            sum += antar.lengthDays();
            checkNear(antar.lengthDays(), maha.lengthDays() * DashaTimeline::lordYears(antar.lord) / 120.0,
                      1e-6, "antardasha length follows lord years");
            check(antar.children.size() == 9, "nine pratyantardashas");
            double inner = 0.0;
            for (const auto& pratyantar : antar.children) inner += pratyantar.lengthDays();
            checkNear(inner, antar.lengthDays(), 1e-6, "pratyantardashas fill their antardasha");
        }
        checkNear(sum, maha.lengthDays(), 1e-6, "antardashas fill their mahadasha");
        checkNear(maha.children.front().startJulianDay, maha.startJulianDay, 1e-9,
                  "first antardasha starts with mahadasha");
        checkNear(maha.children.back().endJulianDay, maha.endJulianDay, 1e-9,
                  "last antardasha ends with mahadasha");
    }
}

void testDepthAndFarReference() {
    const DashaTimelineReport shallow =
        DashaTimeline::build(kMoonLongitude, kBirthJd, kBirthJd, 1);
    check(shallow.currentPath.size() == 1, "depth 1 yields only mahadasha");
    check(shallow.mahadashas.front().children.empty(), "depth 1 does not subdivide");

    // 参考时刻超出第一周 120 年时，时间线应自动延长并正确定位。
    const double farJd = kBirthJd + 200.0 * DashaTimeline::kJulianYear;
    const DashaTimelineReport far = DashaTimeline::build(kMoonLongitude, kBirthJd, farJd);
    check(far.mahadashas.size() > 9, "timeline extends beyond one cycle");
    check(far.mahadashas.back().endJulianDay > farJd, "timeline covers far reference");
    check(far.currentPath.size() == 3, "far reference still resolves three levels");
    check(far.currentPath[0].contains(farJd), "far mahadasha contains reference");

    // 参考时刻早于 anchor 时退到第一段，不应崩溃。
    const DashaTimelineReport early =
        DashaTimeline::build(kMoonLongitude, kBirthJd, kBirthJd - 100.0);
    check(!early.currentPath.empty(), "early reference still resolves");
    check(early.currentPath[0].lord == Planet::Rahu, "early reference falls back to first period");
}

}  // namespace

int main() {
    testNakshatraTable();
    testTimelineAgainstVimshottari();
    testNestingSums();
    testDepthAndFarReference();
    std::cout << "dasha_timeline_smoke OK (27 nakshatras, 3-level Vimshottari timeline)\n";
    return 0;
}
