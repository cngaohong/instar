#include <cassert>
#include <cmath>
#include <iostream>

#include "core/VedicCalculator.h"
#include "core/VimshottariDasha.h"

int main() {
    using namespace jyotish;

    BirthData data;
    data.year = 1990;
    data.month = 1;
    data.day = 1;
    data.hour = 12;
    data.minute = 0;
    data.latitude = 39.9042;
    data.longitude = 116.4074;
    data.timezoneHours = 8.0;

    VedicCalculator calculator;
    const NatalChart chart = calculator.computeNatalChart(data);

    assert(chart.julianDayUT > 2400000.0);
    assert(chart.ayanamsa > 20.0 && chart.ayanamsa < 30.0);
    assert(chart.ascendantSidereal >= 0.0 && chart.ascendantSidereal < 360.0);
    assert(chart.planets.size() == 9);

    for (const auto& position : chart.planets) {
        assert(position.siderealLongitude >= 0.0 && position.siderealLongitude < 360.0);
        assert(position.sign >= 0 && position.sign < 12);
        assert(position.degreesInSign >= 0.0 && position.degreesInSign < 30.0);
    }

    double moonSidereal = 0.0;
    for (const auto& position : chart.planets) {
        if (position.planet == Planet::Moon) moonSidereal = position.siderealLongitude;
    }
    VimshottariDasha dashaEngine;
    const auto dashas = dashaEngine.mahadasha(chart.julianDayUT, moonSidereal);
    assert(dashas.size() == 9);
    assert(dashas.front().startJulianDay <= chart.julianDayUT);
    assert(dashas.back().endJulianDay > dashas.front().startJulianDay);

    std::cout << "core_smoke passed\n";
    return 0;
}
