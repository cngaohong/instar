#pragma once

#include <string>
#include <vector>

#include "core/AstroTypes.h"

namespace jyotish {

// Vimshottari 大运树的一个节点。
// level 1 = 大运（Mahadasha）、2 = 小运（Antardasha）、3 = 中运（Pratyantardasha）。
struct DashaNode {
    Planet lord = Planet::Sun;
    double startJulianDay = 0.0;
    double endJulianDay = 0.0;
    int level = 1;
    std::vector<DashaNode> children;

    double lengthDays() const { return endJulianDay - startJulianDay; }
    bool contains(double julianDay) const {
        return julianDay >= startJulianDay && julianDay < endJulianDay;
    }
};

struct DashaTimelineReport {
    double birthJulianDay = 0.0;
    // 出生所在大运的真实起点：早于出生（出生时已走过一部分）。
    double anchorJulianDay = 0.0;
    double referenceJulianDay = 0.0;

    int moonNakshatra = 0;   // 0..26
    int moonPada = 1;        // 1..4
    Planet birthLord = Planet::Sun;
    double balanceYears = 0.0;  // 出生时该大运的余额（年）
    double elapsedYears = 0.0;  // 出生前已走过的年数

    std::vector<DashaNode> mahadashas;   // 自 anchor 起的完整周期（至少 120 年）
    std::vector<DashaNode> currentPath;  // 参考时刻的三层节点，[0] = 大运
};

// Vimshottari 大运时间线：一次铺出大运/小运/中运三层，并定位任意时刻所处的周期。
//
// 与 VimshottariDasha 的关系：
//  - VimshottariDasha::mahadasha() 返回的「第 1 个大运」起点记为出生时刻（只含余额），
//    这里改用真实起点 anchor = 出生 - 已过年数，因此第 1 段长度为整 7/20/… 年。
//  - 两者第 1 段的结束时刻完全一致；小运、中运亦由同一分率推出。
class DashaTimeline {
public:
    static constexpr int kMaxDepth = 3;
    static constexpr double kJulianYear = 365.24225;

    static DashaTimelineReport build(double moonSiderealLongitude,
                                     double birthJulianDayUT,
                                     double referenceJulianDay,
                                     int depth = kMaxDepth);

    // 按「计都、金星、太阳、月亮、火星、罗睺、木星、土星、水星」的年数取值。
    static double lordYears(Planet lord);
    static int sequenceIndex(Planet lord);

    // 单字中文名（日/月/水/金/火/木/土/罗/计）。
    static std::string shortLabel(Planet lord);
};

}  // namespace jyotish
