#pragma once

#include <array>
#include <string>
#include <vector>

#include "core/AstroTypes.h"

namespace jyotish {

// 八个参考点（BAV 表）与八位贡献者共用同一固定顺序：
// Sun, Moon, Mars, Mercury, Jupiter, Venus, Saturn, Lagna。
// 前 7 张表出自 BPHS 第 66-72 章，相加得 Sarvashtakavarga（恒 337）。
// 第 8 张 Lagna 表是现代软件的补充视图，按古典口径不并入 SAV。
constexpr int kAshtakaSize = 8;
constexpr int kAshtakaPlanets = 7;

struct AshtakavargaReport {
    // [reference][sign]，sign 0 = Aries；单格取值 0..8。
    std::array<std::array<int, 12>, kAshtakaSize> bhinna{};

    // [reference][contributor][sign] 的 0/1 吉点阵（Prastara），
    // 用于查某格的点由哪几位贡献者给出。
    std::array<std::array<std::array<int, 12>, kAshtakaSize>, kAshtakaSize> prastara{};

    // 按从上升起算的整宫视图，house 0 = 第 1 宫。
    std::array<std::array<int, 12>, kAshtakaSize> bhinnaByHouse{};

    std::array<int, 12> sarva{};         // SAV，按星座
    std::array<int, 12> sarvaByHouse{};  // SAV，按宫位
    std::array<int, kAshtakaSize> bavTotals{};
    int sarvaTotal = 0;                 // 恒为 337
    int ascendantSign = 0;              // 0 = Aries
};

// 按 BPHS 第 66-72 章计算 Ashtakavarga。
// 关键口径：吉点从「贡献者本命所在星座」起算投放到绝对星座上；
// 七张行星表逐格相加为 SAV，Lagna 表只作参考、不计入 SAV。
class AshtakavargaCalculator {
public:
    static AshtakavargaReport compute(const NatalChart& chart);

    static std::string sourceName(int index);       // 中文名
    static std::string sourceLatinName(int index);  // 英文名（CLI 用）
    static int expectedTotal(int reference);        // 48/49/39/54/56/52/39/49
    static int sarvaThreshold() { return 28; }     // 28 分基准线
    static std::string strengthLabel(int bindus);  // 强/中/弱

    // 返回在指定参考点的指定星座上投下吉点的贡献者索引。
    static std::vector<int> contributors(const AshtakavargaReport& report,
                                         int reference, int sign);
};

}  // namespace jyotish
