#include "core/VedicCalculator.h"

#include <algorithm>

#include "core/DateTimeUtils.h"
#include "swephexp.h"

namespace jyotish {

namespace {
const std::vector<Planet> kNatalPlanets = {
    Planet::Sun, Planet::Moon, Planet::Mercury, Planet::Venus,
    Planet::Mars, Planet::Jupiter, Planet::Saturn, Planet::Rahu, Planet::Ketu
};
}

VedicCalculator::VedicCalculator(const std::string& ephemerisPath, Ayanamsa ayanamsa)
    : ephemeris_(ayanamsa) {
    if (!ephemerisPath.empty()) {
        ephemeris_.setEphemerisPath(ephemerisPath);
    }
}

NatalChart VedicCalculator::computeNatalChart(const BirthData& data) const {
    ephemeris_.setAyanamsa(data.ayanamsa);
    const double julianDayUT = localToJulianDayUT(data);
    const double ayanamsa = ephemeris_.ayanamsa(julianDayUT);

    NatalChart chart;
    chart.julianDayUT = julianDayUT;
    chart.ayanamsa = ayanamsa;
    chart.ayanamsaId = data.ayanamsa;
    chart.ascendantSidereal = ephemeris_.ascendantSidereal(julianDayUT, data.latitude, data.longitude, ayanamsa);
    chart.mediumCoeliSidereal = ephemeris_.mediumCoeliSidereal(julianDayUT, data.latitude, data.longitude, ayanamsa);

    chart.planets.reserve(kNatalPlanets.size());
    for (Planet planet : kNatalPlanets) {
        chart.planets.push_back(ephemeris_.planetPosition(julianDayUT, planet, ayanamsa));
    }
    return chart;
}

bool VedicCalculator::usingHighPrecisionEphemeris() const {
    const int flags = ephemeris_.lastCalcFlags();
    return (flags & SEFLG_MOSEPH) == 0;
}

std::vector<PlanetPosition> VedicCalculator::computeTransitPositions(double julianDayUT) const {
    const double ayanamsa = ephemeris_.ayanamsa(julianDayUT);
    std::vector<PlanetPosition> positions;
    positions.reserve(kNatalPlanets.size());
    for (Planet planet : kNatalPlanets) {
        positions.push_back(ephemeris_.planetPosition(julianDayUT, planet, ayanamsa));
    }
    return positions;
}

}  // namespace jyotish
