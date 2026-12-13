#include "core/AshtakavargaCalculator.h"

#include <cmath>
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <vector>

namespace jyotish {
namespace {

// BPHS 第 66-72 章的吉点规则（Santhanam / 主流 Parashari 口径）。
// 外层数组 = 目标行星（reference），内层 8 项 = 贡献者：
//   Sun, Moon, Mars, Mercury, Jupiter, Venus, Saturn, Lagna。
// 每项字符串列出「从该贡献者本命星座起算」投放吉点(rekha/bindu)的宫位 1..12。
// 每张表的吉点总数为固定值 48/49/39/54/56/52/39，七张相加恒为 337。
const std::array<std::array<const char*, kAshtakaSize>, kAshtakaSize> kBinduRules = {{
    // 1. Sun's BAV — BPHS Ch.66，合计 48
    {{"1,2,4,7,8,9,10,11", "3,6,10,11", "1,2,4,7,8,9,10,11",
      "3,5,6,9,10,11,12", "5,6,9,11", "6,7,12",
      "1,2,4,7,8,9,10,11", "3,4,6,10,11,12"}},
    // 2. Moon's BAV — BPHS Ch.67，合计 49
    {{"3,6,7,8,10,11", "1,3,6,7,10,11", "2,3,5,6,9,10,11",
      "1,3,4,5,7,8,10,11", "1,4,7,8,10,11,12", "3,4,5,7,9,10,11",
      "3,5,6,11", "3,6,10,11"}},
    // 3. Mars's BAV — BPHS Ch.68，合计 39
    {{"3,5,6,10,11", "3,6,11", "1,2,4,7,8,10,11",
      "3,5,6,11", "6,10,11,12", "6,8,11,12",
      "1,4,7,8,9,10,11", "1,3,6,10,11"}},
    // 4. Mercury's BAV — BPHS Ch.69，合计 54
    {{"5,6,9,11,12", "2,4,6,8,10,11", "1,2,4,7,8,9,10,11",
      "1,3,5,6,9,10,11,12", "6,8,11,12", "1,2,3,4,5,8,9,11",
      "1,2,4,7,8,9,10,11", "1,2,4,6,8,10,11"}},
    // 5. Jupiter's BAV — BPHS Ch.70，合计 56
    {{"1,2,3,4,7,8,10,11", "2,5,7,9,11", "1,2,4,7,8,10,11",
      "1,2,4,5,6,9,10,11", "1,2,3,4,7,8,10,11", "2,5,6,9,10,11",
      "3,5,6,11,12", "1,2,4,5,6,7,9,10,11"}},
    // 6. Venus's BAV — BPHS Ch.71，合计 52
    {{"8,11,12", "1,2,3,4,5,8,9,11,12", "3,5,6,9,11,12",
      "3,5,6,9,11", "5,8,9,10,11", "1,2,3,4,5,8,9,10,11",
      "3,4,5,8,9,10,11", "1,2,3,4,5,8,9,11"}},
    // 7. Saturn's BAV — BPHS Ch.72，合计 39
    {{"1,2,4,7,8,10,11", "3,6,11", "3,5,6,10,11,12",
      "6,8,9,10,11,12", "5,6,11,12", "6,11,12",
      "3,5,6,11", "1,3,4,6,10,11"}},
    // 8. Lagna's BAV — 现代补充表，合计 49，不并入 SAV。
    //    注：部分版本 Lagna 自身行作 3,6,10,11,12（得 50 分）；此处采用 49 分口径。
    //    无论采用哪一版，都不影响 Sarvashtakavarga 的 337 校验。
    {{"3,4,6,10,11,12", "3,6,10,11", "1,3,6,10,11",
      "1,2,4,6,8,10,11", "1,2,4,5,6,7,9,10,11", "1,2,3,4,5,8,9,11",
      "1,3,4,6,10,11", "3,6,10,11"}}
}};

const std::array<int, kAshtakaSize> kExpectedTotals = {
    48, 49, 39, 54, 56, 52, 39, 49
};

// 贡献者顺序与 kBinduRules 内层一致，注意与 AstroTypes::Planet 枚举顺序不同。
const std::array<Planet, kAshtakaPlanets> kSourcePlanets = {
    Planet::Sun, Planet::Moon, Planet::Mars, Planet::Mercury,
    Planet::Jupiter, Planet::Venus, Planet::Saturn
};

const std::array<const char*, kAshtakaSize> kChineseNames = {
    "太阳", "月亮", "火星", "水星", "木星", "金星", "土星", "上升"
};
const std::array<const char*, kAshtakaSize> kLatinNames = {
    "Sun", "Moon", "Mars", "Mercury", "Jupiter", "Venus", "Saturn", "Lagna"
};

std::vector<int> parseHouses(const char* text) {
    std::vector<int> houses;
    std::string token;
    for (const char* p = text;; ++p) {
        if (*p == ',' || *p == '\0') {
            if (!token.empty()) {
                const int value = std::atoi(token.c_str());
                if (value >= 1 && value <= 12) houses.push_back(value);
                token.clear();
            }
            if (*p == '\0') break;
        } else {
            token.push_back(*p);
        }
    }
    return houses;
}

}  // namespace

AshtakavargaReport AshtakavargaCalculator::compute(const NatalChart& chart) {
    double ascendant = chart.ascendantSidereal;
    ascendant -= std::floor(ascendant / 360.0) * 360.0;
    if (ascendant < 0.0) ascendant += 360.0;

    AshtakavargaReport report;
    report.ascendantSign = static_cast<int>(std::floor(ascendant / 30.0)) % 12;

    // 八位贡献者各自的本命星座（0 = Aries）。
    std::array<int, kAshtakaSize> contributorSigns{};
    for (int i = 0; i < kAshtakaPlanets; ++i) {
        bool found = false;
        for (const auto& position : chart.planets) {
            if (position.planet == kSourcePlanets[i]) {
                contributorSigns[i] = ((position.sign % 12) + 12) % 12;
                found = true;
                break;
            }
        }
        if (!found) {
            throw std::runtime_error("Ashtakavarga: missing planet " +
                                     planetName(kSourcePlanets[i]));
        }
    }
    contributorSigns[7] = report.ascendantSign;

    // 逐参考点、逐贡献者把吉点投到绝对星座上。
    for (int reference = 0; reference < kAshtakaSize; ++reference) {
        for (int contributor = 0; contributor < kAshtakaSize; ++contributor) {
            const std::vector<int> houses = parseHouses(kBinduRules[reference][contributor]);
            for (int house : houses) {
                const int sign = (contributorSigns[contributor] + house - 1) % 12;
                report.prastara[reference][contributor][sign] = 1;
                report.bhinna[reference][sign] += 1;
            }
        }
    }

    for (int reference = 0; reference < kAshtakaSize; ++reference) {
        int total = 0;
        for (int sign = 0; sign < 12; ++sign) {
            total += report.bhinna[reference][sign];
        }
        report.bavTotals[reference] = total;
    }

    // SAV 只累加前 7 张行星表；Lagna 表不计入。
    for (int sign = 0; sign < 12; ++sign) {
        for (int reference = 0; reference < kAshtakaPlanets; ++reference) {
            report.sarva[sign] += report.bhinna[reference][sign];
        }
        report.sarvaTotal += report.sarva[sign];
    }

    // 生成按上升起算的整宫视图。
    for (int house = 0; house < 12; ++house) {
        const int sign = (report.ascendantSign + house) % 12;
        report.sarvaByHouse[house] = report.sarva[sign];
        for (int reference = 0; reference < kAshtakaSize; ++reference) {
            report.bhinnaByHouse[reference][house] = report.bhinna[reference][sign];
        }
    }

    // 古典自检：任何一条规则写错，下列校验都会失败，直接报错而非给出错误分数。
    for (int reference = 0; reference < kAshtakaSize; ++reference) {
        if (report.bavTotals[reference] != kExpectedTotals[reference]) {
            throw std::runtime_error("Ashtakavarga: BAV total mismatch for " +
                                     std::string(kLatinNames[reference]));
        }
        for (int sign = 0; sign < 12; ++sign) {
            if (report.bhinna[reference][sign] < 0 ||
                report.bhinna[reference][sign] > kAshtakaSize) {
                throw std::runtime_error("Ashtakavarga: bindu out of range");
            }
        }
    }
    if (report.sarvaTotal != 337) {
        throw std::runtime_error("Ashtakavarga: SAV total is not 337");
    }

    return report;
}

std::string AshtakavargaCalculator::sourceName(int index) {
    if (index < 0 || index >= kAshtakaSize) return "?";
    return kChineseNames[index];
}

std::string AshtakavargaCalculator::sourceLatinName(int index) {
    if (index < 0 || index >= kAshtakaSize) return "?";
    return kLatinNames[index];
}

int AshtakavargaCalculator::expectedTotal(int reference) {
    if (reference < 0 || reference >= kAshtakaSize) return 0;
    return kExpectedTotals[reference];
}

std::string AshtakavargaCalculator::strengthLabel(int bindus) {
    if (bindus >= 30) return "strong";
    if (bindus >= 25) return "medium";
    return "weak";
}

std::vector<int> AshtakavargaCalculator::contributors(
    const AshtakavargaReport& report, int reference, int sign) {
    std::vector<int> result;
    if (reference < 0 || reference >= kAshtakaSize || sign < 0 || sign >= 12) {
        return result;
    }
    for (int contributor = 0; contributor < kAshtakaSize; ++contributor) {
        if (report.prastara[reference][contributor][sign] != 0) {
            result.push_back(contributor);
        }
    }
    return result;
}

}  // namespace jyotish
