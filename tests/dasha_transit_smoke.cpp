#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

#include "core/AshtakavargaCalculator.h"
#include "core/DashaTransitAnalysis.h"
#include "core/DateTimeUtils.h"
#include "core/VimshottariDasha.h"

using namespace jyotish;

namespace {

// 与 ashtakavarga_smoke 相同的示例盘：1990-01-01 12:00，Chennai。
// Lagna = Pisces(11)，Moon = Aquarius(10)。
NatalChart sampleChart() {
    NatalChart chart;
    chart.julianDayUT = 2447892.6667;
    chart.ayanamsa = 23.7174;
    chart.ascendantSidereal = 11 * 30.0 + 15.0;
    chart.mediumCoeliSidereal = 80.0;

    const std::vector<std::pair<Planet, int>> signs = {
        {Planet::Sun, 8}, {Planet::Moon, 10}, {Planet::Mars, 7},
        {Planet::Mercury, 9}, {Planet::Venus, 9}, {Planet::Jupiter, 2},
        {Planet::Saturn, 8}, {Planet::Rahu, 9}, {Planet::Ketu, 3}
    };
    for (const auto& item : signs) {
        PlanetPosition position;
        position.planet = item.first;
        position.sign = item.second;
        position.siderealLongitude = item.second * 30.0 + 15.0;
        position.tropicalLongitude = position.siderealLongitude + chart.ayanamsa;
        position.degreesInSign = 15.0;
        position.speed = 1.0;
        chart.planets.push_back(position);
    }
    return chart;
}

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "dasha_transit_smoke FAILED: " << message << "\n";
        std::abort();
    }
}

void checkNear(double actual, double expected, double tolerance, const std::string& message) {
    if (std::fabs(actual - expected) > tolerance) {
        std::cerr << "dasha_transit_smoke FAILED: " << message
                  << " (expected " << expected << ", got " << actual << ")\n";
        std::abort();
    }
}

std::vector<PlanetPosition> transits(const std::vector<std::pair<Planet, int>>& signs) {
    std::vector<PlanetPosition> result;
    for (const auto& item : signs) {
        PlanetPosition position;
        position.planet = item.first;
        position.sign = item.second;
        position.siderealLongitude = item.second * 30.0 + 15.0;
        position.degreesInSign = 15.0;
        result.push_back(position);
    }
    return result;
}

const TransitJudgement* findTransit(const DashaTransitReport& report, Planet planet) {
    for (const auto& entry : report.transits) {
        if (entry.planet == planet) return &entry;
    }
    return nullptr;
}

// 月亮在 Aquarius(10)：
//   house 3 -> sign 0, house 5 -> sign 2, house 8 -> sign 5,
//   house 9 -> sign 6, house 11 -> sign 8, house 1 -> sign 10。
std::vector<std::pair<Planet, int>> vedhaFixture(int vedhaSign) {
    return {
        {Planet::Sun, 0},      // 第 3 宫，吉；Vedha 宫 = 第 9 宫（sign 6）
        {Planet::Moon, 10},    // 第 1 宫
        {Planet::Mars, 2},     // 第 5 宫，对火星非吉宫
        {Planet::Mercury, 5},  // 第 8 宫，吉；Vedha 宫 = 第 1 宫（月亮，属豁免对）
        {Planet::Jupiter, vedhaSign},
        {Planet::Venus, 3},    // 第 6 宫，对金星非吉宫
        {Planet::Saturn, 7},   // 第 10 宫，对土星非吉宫
        {Planet::Rahu, 8},     // 第 11 宫，吉
        {Planet::Ketu, 4}      // 第 7 宫，对计都非吉宫
    };
}

double referenceJulianDay() {
    BirthData data;
    data.year = 2026;
    data.month = 12;
    data.day = 11;
    data.hour = 12;
    data.minute = 0;
    data.timezoneHours = 0.0;
    return localToJulianDayUT(data);
}

}  // namespace

int main() {
    // ---- 1) Gochara 吉宫表 ----
    {
        const std::vector<int> sun = DashaTransitAnalyzer::favorableHouses(Planet::Sun);
        check(sun == std::vector<int>({3, 6, 10, 11}), "Sun gochara houses");
        const std::vector<int> moon = DashaTransitAnalyzer::favorableHouses(Planet::Moon);
        check(moon == std::vector<int>({1, 3, 6, 7, 10, 11}), "Moon gochara houses");
        const std::vector<int> venus = DashaTransitAnalyzer::favorableHouses(Planet::Venus);
        check(venus == std::vector<int>({1, 2, 3, 4, 5, 8, 9, 11, 12}), "Venus gochara houses");
        const std::vector<int> saturn = DashaTransitAnalyzer::favorableHouses(Planet::Saturn);
        check(saturn == std::vector<int>({3, 6, 11}), "Saturn gochara houses");
        check(DashaTransitAnalyzer::favorableHouses(Planet::Venus).size() == 9,
              "Venus has nine good houses");
    }

    // ---- 2) Vedha 妨碍宫配对 ----
    {
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Sun, 3) == 9, "Sun 3 -> 9");
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Sun, 11) == 5, "Sun 11 -> 5");
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Sun, 4) == 0, "Sun 4 has no vedha");
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Moon, 7) == 2, "Moon 7 -> 2");
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Mars, 11) == 5, "Mars 11 -> 5");
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Saturn, 6) == 9, "Saturn 6 -> 9");
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Mercury, 10) == 8, "Mercury 10 -> 8");
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Jupiter, 9) == 10, "Jupiter 9 -> 10");
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Venus, 12) == 3, "Venus 12 -> 3");
        check(DashaTransitAnalyzer::vedhaHouse(Planet::Venus, 11) == 6, "Venus 11 -> 6");
    }

    // ---- 3) 两项古典例外 ----
    {
        check(DashaTransitAnalyzer::vedhaExempt(Planet::Sun, Planet::Saturn), "Sun/Saturn exempt");
        check(DashaTransitAnalyzer::vedhaExempt(Planet::Saturn, Planet::Sun), "Saturn/Sun exempt");
        check(DashaTransitAnalyzer::vedhaExempt(Planet::Moon, Planet::Mercury), "Moon/Mercury exempt");
        check(DashaTransitAnalyzer::vedhaExempt(Planet::Mercury, Planet::Moon), "Mercury/Moon exempt");
        check(!DashaTransitAnalyzer::vedhaExempt(Planet::Sun, Planet::Jupiter), "Sun/Jupiter not exempt");
        check(!DashaTransitAnalyzer::vedhaExempt(Planet::Saturn, Planet::Mercury), "Saturn/Mercury not exempt");
    }

    // ---- 4) Kakshya 顺序与边界：土、木、火、日、金、水、月、上升 ----
    {
        check(DashaTransitAnalyzer::kakshyaLordAt(0.0) == 6, "kakshya 0 = Saturn");
        check(DashaTransitAnalyzer::kakshyaLordAt(3.70) == 6, "kakshya 3.70 = Saturn");
        check(DashaTransitAnalyzer::kakshyaLordAt(3.80) == 4, "kakshya 3.80 = Jupiter");
        check(DashaTransitAnalyzer::kakshyaLordAt(7.60) == 2, "kakshya 7.60 = Mars");
        check(DashaTransitAnalyzer::kakshyaLordAt(11.30) == 0, "kakshya 11.30 = Sun");
        check(DashaTransitAnalyzer::kakshyaLordAt(15.10) == 5, "kakshya 15.10 = Venus");
        check(DashaTransitAnalyzer::kakshyaLordAt(18.80) == 3, "kakshya 18.80 = Mercury");
        check(DashaTransitAnalyzer::kakshyaLordAt(22.60) == 1, "kakshya 22.60 = Moon");
        check(DashaTransitAnalyzer::kakshyaLordAt(26.30) == 7, "kakshya 26.30 = Lagna");
        check(DashaTransitAnalyzer::kakshyaLordAt(29.99) == 7, "kakshya 29.99 = Lagna");
    }

    // ---- 5) BAV 表索引 ----
    {
        check(DashaTransitAnalyzer::bavIndex(Planet::Sun) == 0, "Sun bav index");
        check(DashaTransitAnalyzer::bavIndex(Planet::Venus) == 5, "Venus bav index");
        check(DashaTransitAnalyzer::bavIndex(Planet::Saturn) == 6, "Saturn bav index");
        check(DashaTransitAnalyzer::bavIndex(Planet::Ascendant) == 7, "Lagna bav index");
        check(DashaTransitAnalyzer::bavIndex(Planet::Rahu) == -1, "Rahu has no bav table");
        check(DashaTransitAnalyzer::bavIndex(Planet::Ketu) == -1, "Ketu has no bav table");
    }

    const NatalChart chart = sampleChart();
    const AshtakavargaReport av = AshtakavargaCalculator::compute(chart);
    const double refJd = referenceJulianDay();

    // ---- 6) 大运主星落宫点数与 Ashtakavarga 表一致 ----
    {
        const DashaTransitReport report =
            DashaTransitAnalyzer::analyze(chart, transits(vedhaFixture(6)), refJd);

        check(report.transits.size() == 9, "nine transit entries");
        check(report.mahadashaTimeline.size() == 9, "nine mahadasha entries");
        check(report.antardashaTimeline.size() == 9, "nine antardasha entries");

        // 参考日期必须落在当前大运与小运区间内。
        check(refJd >= report.mahadasha.startJulianDay && refJd < report.mahadasha.endJulianDay,
              "reference inside mahadasha");
        check(refJd >= report.antardasha.startJulianDay && refJd < report.antardasha.endJulianDay,
              "reference inside antardasha");
        check(report.antardasha.startJulianDay >= report.mahadasha.startJulianDay - 1e-6,
              "antardasha inside mahadasha");

        // 大运主星力量 = 该主星自身 BAV 在其本命星座的点数 + 本命所在宫 SAV。
        for (const auto& outlook : report.mahadashaTimeline) {
            const Planet lord = outlook.period.lord;
            const int natalSign = [&]() {
                for (const auto& position : chart.planets) {
                    if (position.planet == lord) return position.sign;
                }
                return -1;
            }();
            check(natalSign >= 0, "dasha lord present in natal chart");
            check(outlook.strength.sign == natalSign, "lord sign");
            check(outlook.strength.house == (natalSign - av.ascendantSign + 12) % 12 + 1,
                  "lord house from ascendant");

            const int index = DashaTransitAnalyzer::bavIndex(lord);
            const double savNorm = std::min(1.0, outlook.strength.houseSav / 30.0);
            double bavNorm = savNorm;
            if (index >= 0) {
                check(outlook.strength.ownSignBindus == av.bhinna[index][natalSign],
                      "lord own-sign BAV bindus");
                bavNorm = std::min(1.0, outlook.strength.ownSignBindus / 5.0);
            } else {
                // 罗睺/计都没有 BAV 表，按所在宫 SAV 评估。
                check(outlook.strength.ownSignBindus == -1, "node has no BAV bindus");
            }
            check(outlook.strength.houseSav == av.sarvaByHouse[outlook.strength.house - 1],
                  "lord house SAV");

            checkNear(outlook.strength.score, 100.0 * (0.6 * bavNorm + 0.4 * savNorm), 1e-6,
                      "lord score composition");
            check(outlook.strength.score >= 0.0 && outlook.strength.score <= 100.0,
                  "lord score range");
        }

        // 大运首尾相接。
        for (std::size_t i = 1; i < report.mahadashaTimeline.size(); ++i) {
            checkNear(report.mahadashaTimeline[i - 1].period.endJulianDay,
                      report.mahadashaTimeline[i].period.startJulianDay, 1e-6,
                      "mahadasha continuity");
        }

        // 九个小运首尾相接，且末个小运的终点等于大运终点。
        for (std::size_t i = 1; i < report.antardashaTimeline.size(); ++i) {
            checkNear(report.antardashaTimeline[i - 1].period.endJulianDay,
                      report.antardashaTimeline[i].period.startJulianDay, 1e-6,
                      "antardasha continuity");
        }
        checkNear(report.antardashaTimeline.back().period.endJulianDay,
                  report.mahadasha.endJulianDay, 1e-6,
                  "last antardasha ends with the mahadasha");

        // 评分与判定标签。
        for (const auto& entry : report.transits) {
            check(entry.score >= 0.0 && entry.score <= 100.0, "transit score range");
            check(entry.verdict == "吉" || entry.verdict == "平" || entry.verdict == "凶",
                  "transit verdict label");
        }
        check(report.score >= 0.0 && report.score <= 100.0, "overall score range");
    }

    // ---- 7) Gochara + Vedha 实例（月亮在 Aquarius） ----
    {
        // 太阳在第 3 宫（白羊）为吉；木星落在第 9 宫（天秤）= Vedha 宫，应被妨碍。
        const DashaTransitReport blocked =
            DashaTransitAnalyzer::analyze(chart, transits(vedhaFixture(6)), refJd);
        const TransitJudgement* sun = findTransit(blocked, Planet::Sun);
        check(sun != nullptr, "Sun transit present");
        check(sun->houseFromMoon == 3, "Sun 3rd from Moon");
        check(sun->gocharaFavorable, "Sun in 3rd is favourable");
        check(sun->vedhaHouse == 9, "Sun vedha house is 9");
        check(sun->vedhaActive, "Sun vedha active");
        check(sun->vedhaBy == Planet::Jupiter, "vedha caused by Jupiter");

        // 月亮在第 1 宫、水星在第 8 宫（吉），第 8 宫的 Vedha 宫是第 1 宫，
        // 但月亮与水星互不作 Vedha。
        const TransitJudgement* mercury = findTransit(blocked, Planet::Mercury);
        check(mercury != nullptr, "Mercury transit present");
        check(mercury->houseFromMoon == 8, "Mercury 8th from Moon");
        check(mercury->gocharaFavorable, "Mercury in 8th is favourable");
        check(mercury->vedhaHouse == 1, "Mercury vedha house is 1");
        check(!mercury->vedhaActive, "Moon does not obstruct Mercury");

        // 换成土星落在天秤：太阳与土星互不作 Vedha。
        std::vector<std::pair<Planet, int>> saturnAtVedha = vedhaFixture(6);
        for (auto& item : saturnAtVedha) {
            if (item.first == Planet::Jupiter) item.second = 3;   // 木星移走
            if (item.first == Planet::Saturn) item.second = 6;    // 土星占第 9 宫
        }
        const DashaTransitReport sunSaturn =
            DashaTransitAnalyzer::analyze(chart, transits(saturnAtVedha), refJd);
        const TransitJudgement* sun2 = findTransit(sunSaturn, Planet::Sun);
        check(sun2->vedhaHouse == 9, "Sun vedha house still 9");
        check(!sun2->vedhaActive, "Saturn does not obstruct Sun");

        // 第 9 宫空出后，太阳的吉宫不再被妨碍。
        std::vector<std::pair<Planet, int>> emptyVedha = vedhaFixture(6);
        for (auto& item : emptyVedha) {
            if (item.first == Planet::Jupiter) item.second = 3;
        }
        const DashaTransitReport clear =
            DashaTransitAnalyzer::analyze(chart, transits(emptyVedha), refJd);
        const TransitJudgement* sun3 = findTransit(clear, Planet::Sun);
        check(!sun3->vedhaActive, "no vedha when the 9th is empty");
        check(sun3->score > sun->score, "unobstructed transit scores higher");

        // 顺行的吉运（未被妨碍）应高于被妨碍者。
        check(sun3->verdict == "吉", "unobstructed Sun transit is auspicious");
    }

    // ---- 8) Kakshya 逐格变化会影响行运评分 ----
    {
        std::vector<PlanetPosition> a = transits(vedhaFixture(6));
        std::vector<PlanetPosition> b = transits(vedhaFixture(6));
        for (auto& position : a) {
            if (position.planet == Planet::Jupiter) {
                position.siderealLongitude = 3 * 30.0 + 1.0;  // 土 Kakshya
                position.sign = 3;
            }
        }
        for (auto& position : b) {
            if (position.planet == Planet::Jupiter) {
                position.siderealLongitude = 3 * 30.0 + 29.0;  // 上升 Kakshya
                position.sign = 3;
            }
        }
        const DashaTransitReport ra = DashaTransitAnalyzer::analyze(chart, a, refJd);
        const DashaTransitReport rb = DashaTransitAnalyzer::analyze(chart, b, refJd);
        const TransitJudgement* ja = findTransit(ra, Planet::Jupiter);
        const TransitJudgement* jb = findTransit(rb, Planet::Jupiter);
        check(ja->kakshyaIndex == 0, "Jupiter in first kakshya");
        check(jb->kakshyaIndex == 7, "Jupiter in last kakshya");
        check(ja->kakshyaLord == 6, "first kakshya lord Saturn");
        check(jb->kakshyaLord == 7, "last kakshya lord Lagna");
        check(ja->houseFromLagna == jb->houseFromLagna, "same sign, same house");
    }

    // ---- 9) 出生所在的首个大运是「余额」：小运须从真实起点（出生前）铺排 ----
    {
        BirthData nearBirth;
        nearBirth.year = 1990;
        nearBirth.month = 6;
        nearBirth.day = 1;
        nearBirth.hour = 12;
        nearBirth.timezoneHours = 0.0;
        const double jd = localToJulianDayUT(nearBirth);

        const DashaTransitReport report =
            DashaTransitAnalyzer::analyze(chart, transits(vedhaFixture(6)), jd);
        check(jd >= report.mahadasha.startJulianDay && jd < report.mahadasha.endJulianDay,
              "near-birth inside mahadasha");
        check(jd >= report.antardasha.startJulianDay && jd < report.antardasha.endJulianDay,
              "near-birth inside antardasha");
        check(report.antardashaTimeline.front().period.startJulianDay <
                  report.mahadasha.startJulianDay,
              "first antardasha starts before birth for the balance mahadasha");
        checkNear(report.antardashaTimeline.back().period.endJulianDay,
                  report.mahadasha.endJulianDay, 1e-6,
                  "balance mahadasha antardashas end with the mahadasha");
    }


    // ---- 10) 五级大运链：任意时刻都能取到五层，且层层嵌套、首层与旧引擎一致 ----
    {
        const double moonLongitude = 11 * 30.0 + 15.0;  // 水瓶 15°
        const double birth = chart.julianDayUT;
        const double target = birth + 365.24225 * 37.4;
        VimshottariDasha vimshottari;
        const std::vector<DashaPeriod> chain = vimshottari.chainAt(target, birth, moonLongitude, 5);
        check(chain.size() == 5, "five-level dasha chain returned");
        for (std::size_t level = 0; level < chain.size(); ++level) {
            check(target >= chain[level].startJulianDay && target < chain[level].endJulianDay,
                  "target inside every dasha level");
            if (level == 0) continue;
            check(chain[level].startJulianDay >= chain[level - 1].startJulianDay &&
                      chain[level].endJulianDay <= chain[level - 1].endJulianDay + 1e-6,
                  "each dasha level nested in its parent");
        }
        // 首层必须与 mahadasha() 的对应周期完全一致。
        const std::vector<DashaPeriod> mahas = vimshottari.mahadasha(birth, moonLongitude);
        bool matched = false;
        for (const DashaPeriod& maha : mahas) {
            if (target < maha.startJulianDay || target >= maha.endJulianDay) continue;
            matched = maha.lord == chain.front().lord;
            checkNear(maha.endJulianDay, chain.front().endJulianDay, 1e-6,
                      "chain root matches mahadasha engine");
            break;
        }
        check(matched, "chain root lord matches mahadasha engine");
    }

    // ---- 11) 参考日早于出生时刻（当天中午查「此刻出生」的盘）不能报错 ----
    // 启动默认出生时刻取当下，运势页的参考点取当天正午，下午打开就会早几小时；
    // 这种「还没出生」的参考日应落在出生所在的那段大运里。
    {
        const double birth = chart.julianDayUT;      // 1990-01-01 12:00 UT
        const double earlier = birth - 8.0 / 24.0;   // 同一天 04:00 UT
        const DashaTransitReport report =
            DashaTransitAnalyzer::analyze(chart, transits(vedhaFixture(6)), earlier);
        check(report.mahadasha.lord == chart.planets[1].planet ||
                  report.mahadasha.startJulianDay <= birth,
              "pre-birth reference falls inside the balance mahadasha");
        check(report.mahadasha.startJulianDay <= birth &&
                  earlier < report.mahadasha.endJulianDay,
              "pre-birth reference is covered by the first mahadasha");
        // 与「参考日 = 出生时刻」的结果一致：都落在出生所在的那段大运里。
        const DashaTransitReport atBirth =
            DashaTransitAnalyzer::analyze(chart, transits(vedhaFixture(6)), birth);
        check(report.mahadasha.lord == atBirth.mahadasha.lord,
              "pre-birth reference uses the birth mahadasha lord");
        checkNear(report.mahadasha.startJulianDay, atBirth.mahadasha.startJulianDay, 1e-9,
                  "pre-birth reference keeps the same mahadasha start");
    }

    std::cout << "dasha_transit_smoke passed\n";
    return 0;
}
