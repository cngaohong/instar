#pragma once

#include <cstddef>
#include <vector>

#include "core/AstroTypes.h"

namespace jyotish {

class VimshottariDasha {
public:
    std::vector<DashaPeriod> mahadasha(double birthJulianDayUT, double moonSiderealLongitude) const;
    std::vector<DashaPeriod> antardasha(const DashaPeriod& mahadashaPeriod) const;

    // 五级大运链：大运 Mahadasha → 中运 Antardasha → 小运 Pratyantardasha
    //             → 微运 Sookshma → 瞬运 Prana。
    // 每一级都是父周期的等比细分（长度 = 父周期 × 子主星年数 / 120），
    // 所以任意时刻都能取到完整的五层。第一级（出生所在的大运）起点截到出生时刻。
    std::vector<DashaPeriod> chainAt(double targetJulianDay, double birthJulianDayUT,
                                     double moonSiderealLongitude, int depth = 5) const;

    static constexpr std::size_t cycleLengthYears = 120;
};

}  // namespace jyotish
