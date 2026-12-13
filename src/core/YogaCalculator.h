#pragma once

#include <string>
#include <vector>

#include "core/AstroTypes.h"

namespace jyotish {

struct YogaEntry {
    std::string name;        // 中文名（界面按语言改写）
    std::string sanskrit;    // 梵文转写
    std::string composition; // 构成条件（中文）
    std::string verdict;     // 力量 / 说明（中文）
    std::string compositionEn;  // 构成条件（英文，界面语言非中文时使用）
    std::string verdictEn;      // 力量 / 说明（英文，界面语言非中文时使用）
};

struct YogaReport {
    std::vector<YogaEntry> entries;
};

// Parashari 常见 YOGA 的简化判读：只使用 D1 的星座落点、宫主与庙旺关系，
// 不做 Shadbala 阈值与分盘交叉验证，适合作为学习用速览。
class YogaCalculator {
public:
    static YogaReport compute(const NatalChart& chart);
};

}  // namespace jyotish
