#include "core/AstroTypes.h"

namespace jyotish {

std::string planetName(Planet planet) {
    switch (planet) {
        case Planet::Sun: return "Sun";
        case Planet::Moon: return "Moon";
        case Planet::Mercury: return "Mercury";
        case Planet::Venus: return "Venus";
        case Planet::Mars: return "Mars";
        case Planet::Jupiter: return "Jupiter";
        case Planet::Saturn: return "Saturn";
        case Planet::Rahu: return "Rahu";
        case Planet::Ketu: return "Ketu";
        case Planet::Ascendant: return "Ascendant";
    }
    return "Unknown";
}

int swissephPlanetId(Planet planet) {
    switch (planet) {
        case Planet::Sun: return 0;
        case Planet::Moon: return 1;
        case Planet::Mercury: return 2;
        case Planet::Venus: return 3;
        case Planet::Mars: return 4;
        case Planet::Jupiter: return 5;
        case Planet::Saturn: return 6;
        case Planet::Rahu: return 11;
        case Planet::Ketu: return 10;
        default: return -1;
    }
}

}  // namespace jyotish
