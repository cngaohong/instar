#pragma once

#include <string>

#include "core/AstroTypes.h"

namespace jyotish {

class SwissEphemerisAdapter {
public:
    explicit SwissEphemerisAdapter(Ayanamsa ayanamsa = Ayanamsa::Lahiri);

    void setEphemerisPath(const std::string& path);

    // 切换岁差（sidereal mode）。会影响后续所有恒星黄经计算。
    void setAyanamsa(Ayanamsa ayanamsa) const;
    Ayanamsa ayanamsaMode() const { return ayanamsa_; }

    // 最近一次行星计算返回的 Swiss Ephemeris 标志，用于判断是否真正使用了 .se1 星历。
    int lastCalcFlags() const { return lastCalcFlags_; }
    double ayanamsa(double julianDayUT) const;
    PlanetPosition planetPosition(double julianDayUT, Planet planet, double ayanamsa) const;
    double ascendantSidereal(double julianDayUT, double latitude, double longitude, double ayanamsa) const;
    double mediumCoeliSidereal(double julianDayUT, double latitude, double longitude, double ayanamsa) const;

private:
    mutable Ayanamsa ayanamsa_ = Ayanamsa::Lahiri;
    mutable int lastCalcFlags_ = 0;
};

}  // namespace jyotish
