#include "core/SwissEphemerisAdapter.h"

#include <array>
#include <stdexcept>

#include "core/DateTimeUtils.h"
#include "swephexp.h"

namespace jyotish {

namespace {
constexpr int kCalcFlags = SEFLG_SPEED;

void checkSwissError(int returnCode, const char* errorMessage) {
    if (returnCode < 0) {
        throw std::runtime_error(errorMessage);
    }
}
}  // namespace

SwissEphemerisAdapter::SwissEphemerisAdapter(Ayanamsa ayanamsa) {
    setAyanamsa(ayanamsa);
}

void SwissEphemerisAdapter::setAyanamsa(Ayanamsa ayanamsa) const {
    ayanamsa_ = ayanamsa;
    swe_set_sid_mode(ayanamsaSwissId(ayanamsa), 0.0, 0.0);
}

void SwissEphemerisAdapter::setEphemerisPath(const std::string& path) {
    swe_set_ephe_path(path.c_str());
}

double SwissEphemerisAdapter::ayanamsa(double julianDayUT) const {
    return swe_get_ayanamsa_ut(julianDayUT);
}

PlanetPosition SwissEphemerisAdapter::planetPosition(double julianDayUT, Planet planet, double ayanamsa) const {
    char errorMessage[256] = {0};
    std::array<double, 6> values = {0.0, 0.0, 0.0, 0.0, 0.0, 0.0};

    if (planet == Planet::Ascendant) {
        throw std::runtime_error("Ascendant must be computed with house cusps");
    }

    const bool isKetu = planet == Planet::Ketu;
    const int swissephId = isKetu ? SE_TRUE_NODE : swissephPlanetId(planet);
    const int result = swe_calc_ut(julianDayUT, swissephId, kCalcFlags, values.data(), errorMessage);
    checkSwissError(result, errorMessage);
    lastCalcFlags_ = result;

    PlanetPosition position;
    position.planet = planet;
    position.tropicalLongitude = normalizeDegrees(values[0] + (isKetu ? 180.0 : 0.0));
    // Ketu 位于交点对面，赤纬符号相反。
    position.declination = isKetu ? -values[2] : values[2];
    position.siderealLongitude = normalizeDegrees(position.tropicalLongitude - ayanamsa);
    position.speed = values[3];
    position.retrograde = values[3] < 0.0;
    position.sign = static_cast<int>(signIndex(position.siderealLongitude));
    position.degreesInSign = degreesWithinSign(position.siderealLongitude);
    return position;
}

double SwissEphemerisAdapter::ascendantSidereal(double julianDayUT, double latitude, double longitude, double ayanamsa) const {
    std::array<double, 12> cusps = {0.0};
    std::array<double, 10> ascMc = {0.0};
    const int result = swe_houses(julianDayUT, latitude, longitude, 'P', cusps.data(), ascMc.data());
    checkSwissError(result, "Failed to compute house cusps");
    return normalizeDegrees(ascMc[0] - ayanamsa);
}

double SwissEphemerisAdapter::mediumCoeliSidereal(double julianDayUT, double latitude,
                                                  double longitude, double ayanamsa) const {
    std::array<double, 12> cusps = {0.0};
    std::array<double, 10> ascMc = {0.0};
    const int result = swe_houses(julianDayUT, latitude, longitude, 'P', cusps.data(), ascMc.data());
    checkSwissError(result, "Failed to compute house cusps");
    return normalizeDegrees(ascMc[1] - ayanamsa);
}

}  // namespace jyotish
