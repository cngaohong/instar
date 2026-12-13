#pragma once

#include <string>
#include <vector>

#include "core/AstroTypes.h"
#include "core/SwissEphemerisAdapter.h"

namespace jyotish {

class VedicCalculator {
public:
    explicit VedicCalculator(const std::string& ephemerisPath = std::string(),
                             Ayanamsa ayanamsa = Ayanamsa::Lahiri);

    // 以 BirthData.ayanamsa 为准计算；传入的数据会覆盖构造时的岁差设置。
    NatalChart computeNatalChart(const BirthData& data) const;
    std::vector<PlanetPosition> computeTransitPositions(double julianDayUT) const;

    // 最近一次行星计算是否使用 Swiss Ephemeris 的 .se1 数据（而非内置 Moshier）。
    bool usingHighPrecisionEphemeris() const;

    Ayanamsa ayanamsaMode() const { return ephemeris_.ayanamsaMode(); }

private:
    SwissEphemerisAdapter ephemeris_;
};

}  // namespace jyotish
