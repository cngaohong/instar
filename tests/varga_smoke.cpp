#include <cassert>
#include <cstdlib>
#include <iostream>

#include "core/VargaCalculator.h"

using namespace jyotish;

namespace {

NatalChart chartAt(double longitude) {
    NatalChart chart;
    chart.ascendantSidereal = longitude;
    PlanetPosition sun;
    sun.planet = Planet::Sun;
    sun.siderealLongitude = longitude;
    chart.planets.push_back(sun);
    return chart;
}

int signIn(int division, double longitude) {
    return VargaCalculator::compute(chartAt(longitude), division).planets.front().sign;
}

void expectSign(int division, double longitude, int expected) {
    const int actual = signIn(division, longitude);
    if (actual != expected) {
        std::cerr << "D" << division << " at " << longitude
                  << ": expected sign " << expected + 1
                  << ", got " << actual + 1 << "\n";
        std::abort();
    }
}

}  // namespace

int main() {
    for (const auto& info : VargaCalculator::supportedDivisions()) {
        assert(VargaCalculator::isSupported(info.division));
        assert(!VargaCalculator::divisionName(info.division).empty());
    }
    assert(!VargaCalculator::isSupported(5));
    assert(!VargaCalculator::isSupported(61));

    // Aries 0.2deg: 每段的第一片。
    expectSign(1, 0.2, 0);
    expectSign(2, 0.2, 4);   // Leo
    expectSign(3, 0.2, 0);   // Aries
    expectSign(4, 0.2, 0);   // Aries
    expectSign(7, 0.2, 0);   // Aries
    expectSign(9, 0.2, 0);   // Aries
    expectSign(10, 0.2, 0);  // Aries
    expectSign(12, 0.2, 0);  // Aries
    expectSign(16, 0.2, 0);  // Aries
    expectSign(20, 0.2, 0);  // Aries
    expectSign(24, 0.2, 4);  // Leo
    expectSign(27, 0.2, 0);  // Aries
    expectSign(30, 0.2, 0);  // Aries
    expectSign(40, 0.2, 0);  // Aries
    expectSign(45, 0.2, 0);  // Aries
    expectSign(60, 0.2, 0);  // Aries

    // Aries 5deg: 越过细分层边界后的落座。
    expectSign(2, 5.0, 4);   // Leo
    expectSign(3, 5.0, 0);   // Aries
    expectSign(4, 5.0, 0);   // Aries
    expectSign(7, 5.0, 1);   // Taurus
    expectSign(9, 5.0, 1);   // Taurus
    expectSign(10, 5.0, 1);  // Taurus
    expectSign(12, 5.0, 2);  // Gemini
    expectSign(16, 5.0, 2);  // Gemini
    expectSign(20, 5.0, 3);  // Cancer
    expectSign(24, 5.0, 8);  // Sagittarius
    expectSign(27, 5.0, 4);  // Leo
    expectSign(30, 5.0, 10); // Aquarius (Saturn part)
    expectSign(40, 5.0, 6);  // Libra
    expectSign(45, 5.0, 7);  // Scorpio
    expectSign(60, 5.0, 10); // Aquarius

    // Taurus (even sign) 1deg: D2/Hora 为 Cancer，D9/D10 自第九座 Capricorn 起。
    expectSign(2, 31.0, 3);   // Cancer
    expectSign(9, 31.0, 9);   // Capricorn
    expectSign(10, 31.0, 9);  // Capricorn
    expectSign(24, 31.0, 3);  // Cancer
    expectSign(27, 31.0, 3);  // Cancer
    expectSign(30, 31.0, 1);  // Taurus (Venus part)
    expectSign(45, 31.0, 5);  // Virgo (fixed -> Leo + 1)

    // Taurus 6deg: D40 自 Libra 起，k=8 -> Gemini。
    expectSign(40, 36.0, 2);
    expectSign(30, 36.0, 5);  // Virgo (Mercury part)

    // D60 标准算例：Libra 13deg47' -> Capricorn。
    expectSign(60, 6 * 30.0 + 13.0 + 47.0 / 60.0, 9);

    // D16/D20 对固定座的起算差异。
    expectSign(16, 7 * 30.0 + 1.0, 4);  // Scorpio -> Leo
    expectSign(20, 7 * 30.0 + 1.0, 8);  // Scorpio -> Sagittarius

    // 分盘上升使用同一规则。
    NatalChart natal;
    natal.ascendantSidereal = 31.0;
    const VargaChart navamsha = VargaCalculator::compute(natal, 9);
    assert(navamsha.division == 9);
    assert(navamsha.ascendantSign == 9);
    assert(navamsha.planets.empty());

    std::cout << "varga_smoke passed\n";
    return 0;
}
