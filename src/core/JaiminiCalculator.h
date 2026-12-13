#pragma once

#include <string>
#include <vector>

#include "core/AstroTypes.h"

namespace jyotish {

struct KarakaEntry {
    Planet planet = Planet::Sun;
    std::string role;     // 中文角色名
    std::string sanskrit; // 梵文转写
    int sign = 0;
    double degrees = 0.0;
};

struct JaiminiAspect {
    Planet planet = Planet::Sun;
    int sign = 0;
    std::vector<int> aspectedSigns;
};

struct JaiminiYoga {
    std::string name;
    std::string sanskrit;
    std::string detail;
    std::string detailEn;  // 英文说明（界面语言非中文时使用）
};

struct JaiminiReport {
    std::vector<KarakaEntry> karakas;
    std::vector<JaiminiAspect> aspects;
    std::vector<JaiminiYoga> yogas;
};

// Jaimini 常用速览：Charakaraka 排序、Rashi Drishti（星座相位）与 karaka 瑜伽。
// 不含 Chara Dasha 的逐年推运（规则复杂，留待后续版本）。
class JaiminiCalculator {
public:
    static JaiminiReport compute(const NatalChart& chart);
};

}  // namespace jyotish
