#pragma once

#include <string>
#include <vector>

#include "core/Ayanamsa.h"

namespace jyotish {

enum class Planet {
    Sun = 0,
    Moon = 1,
    Mercury = 2,
    Venus = 3,
    Mars = 4,
    Jupiter = 5,
    Saturn = 6,
    Rahu = 7,
    Ketu = 8,
    Ascendant = 9
};

struct BirthData {
    int year = 2000;
    int month = 1;
    int day = 1;
    int hour = 12;
    int minute = 0;
    double second = 0.0;
    double latitude = 0.0;
    double longitude = 0.0;
    double timezoneHours = 0.0;
    bool daylightSaving = false;
    std::string place;
    Ayanamsa ayanamsa = Ayanamsa::Lahiri;
};

struct PlanetPosition {
    Planet planet = Planet::Sun;
    double tropicalLongitude = 0.0;
    double declination = 0.0;
    double siderealLongitude = 0.0;
    int sign = 0;
    double degreesInSign = 0.0;
    double speed = 0.0;
    bool retrograde = false;
};

struct NatalChart {
    double julianDayUT = 0.0;
    double ayanamsa = 0.0;
    Ayanamsa ayanamsaId = Ayanamsa::Lahiri;
    double ascendantSidereal = 0.0;
    double mediumCoeliSidereal = 0.0;
    std::vector<PlanetPosition> planets;
};

// 分盘（Varga）结果：planets[].sign 与 ascendantSign 均为该分盘中的星座索引（0=Aries）。
// 其余字段保留本命盘原始信息，便于在界面中同时展示 D1 度数与分盘落座。
struct VargaChart {
    int division = 1;
    int ascendantSign = 0;
    std::vector<PlanetPosition> planets;
};

struct DashaPeriod {
    Planet lord = Planet::Sun;
    double startJulianDay = 0.0;
    double endJulianDay = 0.0;
    int startYear = 0;
    int startMonth = 0;
    int startDay = 0;
    int endYear = 0;
    int endMonth = 0;
    int endDay = 0;
};

std::string planetName(Planet planet);
int swissephPlanetId(Planet planet);

}  // namespace jyotish
