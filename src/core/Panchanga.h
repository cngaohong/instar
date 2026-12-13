#pragma once

#include <string>

#include "core/AstroTypes.h"

namespace jyotish {

// 星历五支（Panchanga）：Tithi（月日）、Vara（曜日）、Nakshatra（月宿）、
// Yoga（日月合朔之二十七瑜伽）、Karana（半日）。
struct PanchangaValue {
    int index = 0;          // 0 起序号
    int number = 1;         // 展示用序号（1 起）
    std::string name;       // 英文名称
    std::string detail;     // 附加说明（paksha、pada 等）
    double fraction = 0.0;  // 已走过的比例 0..1
};

struct PanchangaReport {
    double sunSidereal = 0.0;
    double moonSidereal = 0.0;
    double elongation = 0.0;  // 月亮减太阳的黄经差（0..360）

    PanchangaValue tithi;
    PanchangaValue vara;
    PanchangaValue nakshatra;
    PanchangaValue yoga;
    PanchangaValue karana;

    Planet varaLord = Planet::Sun;
    Planet nakshatraLord = Planet::Ketu;
};

class Panchanga {
public:
    static constexpr int kTithiCount = 30;
    static constexpr int kYogaCount = 27;
    static constexpr int kKaranaCount = 60;

    // 日月黄经由 natalChart.planets 取得；vara 用出生地本地日期判定。
    static PanchangaReport compute(const NatalChart& chart, double timezoneHours);

    static std::string tithiName(int index);   // 0..29
    static std::string pakshaName(int index);  // Shukla / Krishna
    static std::string yogaName(int index);    // 0..26
    static std::string karanaName(int index);  // 0..59
    static std::string varaName(int index);    // 0=Sunday
    static Planet varaLordOf(int index);
};

}  // namespace jyotish
