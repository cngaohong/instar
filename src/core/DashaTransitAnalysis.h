#pragma once

#include <string>
#include <vector>

#include "core/AstroTypes.h"
#include "core/AshtakavargaCalculator.h"

namespace jyotish {

// 大运主星在本命盘中的力量：落宫 + 自身 BAV 在该星座的点数 + 所在宫的 SAV。
struct DashaLordStrength {
    Planet lord = Planet::Sun;
    int sign = 0;            // 本命星座 0..11
    int house = 1;           // 从上升起算的宫位 1..12
    int ownSignBindus = -1;  // 主星自身 BAV 在其本命星座的点数 0..8；-1 = 无 BAV 表（罗睺/计都）
    int houseSav = 0;        // 主星本命所在宫的 SAV 分数
    double score = 0.0;      // 0..100
    std::string label;       // 强 / 中 / 弱 / 无
};

// 一个大运周期 + 该周期主星的力量。
struct DashaOutlook {
    DashaPeriod period;
    DashaLordStrength strength;
};

// 单颗行运行星的判读结果。
struct TransitJudgement {
    Planet planet = Planet::Sun;
    double siderealLongitude = 0.0;
    int sign = 0;
    int houseFromMoon = 1;   // 自本命月亮起算（Gochara 基准）
    int houseFromLagna = 1;  // 自上升起算
    bool gocharaFavorable = false;
    bool vedhaActive = false;   // 吉宫被 Vedha 妨碍
    int vedhaHouse = 0;         // 妨碍宫位（0 = 无）
    Planet vedhaBy = Planet::Ascendant;  // 造成妨碍的行星
    int ownBavBindus = -1;      // 行运行星自身 BAV 在行运星座的点数；-1 = 无表
    int signSav = 0;            // 行运星座的 SAV
    int kakshyaIndex = -1;      // 0..7，3°45' 一格
    int kakshyaLord = -1;       // Kakshya 主星（Ashtakavarga 贡献者索引）
    bool kakshyaFavorable = false;
    double score = 0.0;         // 0..100
    std::string verdict;        // 吉 / 平 / 凶
};

struct DashaTransitReport {
    double referenceJulianDay = 0.0;
    int year = 0;
    int month = 0;
    int day = 0;

    DashaPeriod mahadasha;
    DashaPeriod antardasha;
    DashaLordStrength mahaStrength;
    DashaLordStrength antarStrength;

    std::vector<DashaOutlook> mahadashaTimeline;   // 自当前大运起的 9 个大运
    std::vector<DashaOutlook> antardashaTimeline;  // 当前大运内的 9 个小运
    std::vector<TransitJudgement> transits;        // 九曜行运

    TransitJudgement mahaLordTransit;  // 大运主星当前行运
    double transitAverage = 0.0;
    double score = 0.0;  // 综合 0..100
    std::string verdict;
};

// 大运主星落宫点数与行运吉凶的联合判读。
//
// 口径说明：
//  - 大运力量 = 主星自身 BAV 在其本命星座的点数（0-8，5 分视为满值）
//                + 主星本命所在宫的 SAV（28 为基准）。
//  - 行运吉凶 = Gochara 自本命月亮起算的吉宫（Phaladipika 26）
//                + Vedha 妨碍（含日土、月水互不妨碍两项例外）
//                + 行运行星自身 BAV 在行运星座的点数
//                + 行运星座 SAV
//                + Kakshya 细分（每 3°45' 一格，8 格循环）。
//  - 罗睺、计都没有 BAV 表，改以所在/所行星座的 SAV 评估。
class DashaTransitAnalyzer {
public:
    static DashaTransitReport analyze(const NatalChart& natal,
                                      const std::vector<PlanetPosition>& transitPositions,
                                      double referenceJulianDay);

    // 自本命月亮起算的吉宫（Gochara）。
    static std::vector<int> favorableHouses(Planet planet);

    // 吉宫 house 对应的 Vedha 妨碍宫；返回 0 表示该宫不是吉宫。
    static int vedhaHouse(Planet planet, int houseFromMoon);

    // 日—土、月—水互不作 Vedha。
    static bool vedhaExempt(Planet a, Planet b);

    // 行星 → Ashtakavarga 表索引（0..6），罗睺/计都返回 -1，上升返回 7。
    static int bavIndex(Planet planet);

    // Kakshya 主星顺序：土、木、火、日、金、水、月、上升。
    static int kakshyaLordAt(double degreesInSign);

    static std::string verdictLabel(double score);  // 吉 / 平 / 凶
    static std::string strengthLabel(double score); // 强 / 中 / 弱
    static std::string planetLabel(Planet planet);  // 中文行星名
};

}  // namespace jyotish
