#pragma once

#include <string>

#include "core/AstroTypes.h"

namespace jyotish {

// 二十七宿（Nakshatra）静态资料。
// 每宿跨 13°20'，第 1 宿 Ashwini 自白羊 0° 起算。
struct NakshatraInfo {
    int index = 0;               // 0..26
    const char* sanskrit = "";   // 梵名转写
    const char* chinese = "";    // 中文宿名（并注二十八宿对应）
    Planet lord = Planet::Ketu;  // Vimshottari 主星
};

class Nakshatra {
public:
    static constexpr int kCount = 27;
    static constexpr double kSpan = 360.0 / 27.0;  // 13°20'

    static const NakshatraInfo& info(int index);

    // 黄经（恒星制）→ 宿序号 0..26。
    static int indexOf(double siderealLongitude);

    // 黄经 → pada 1..4（每 pada 3°20'）。
    static int padaOf(double siderealLongitude);

    // 宿内已走过的比例 0..1。
    static double fractionOf(double siderealLongitude);

    // "12 阿奴罗陀 Anuradha"
    static std::string label(int index);

    // 该宿的 Vimshottari 主星。
    static Planet lordOf(int index);
};

}  // namespace jyotish
