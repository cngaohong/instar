#include "core/ShadbalaCalculator.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "core/DateTimeUtils.h"
#include "core/VargaCalculator.h"
#include "swephexp.h"

namespace jyotish {
namespace {

constexpr double kPi = 3.14159265358979323846;

double shortestArc(double first, double second) {
    const double diff = std::fabs(normalizeDegrees(first) - normalizeDegrees(second));
    return std::min(diff, 360.0 - diff);
}

int clampInt(int value, int low, int high) { return std::clamp(value, low, high); }

bool isLuminaryOrPlanet(Planet planet) {
    return static_cast<int>(planet) >= 0 && static_cast<int>(planet) <= 6;
}

Planet signLord(int sign) {
    static const Planet lords[12] = {
        Planet::Mars, Planet::Venus, Planet::Mercury, Planet::Moon,
        Planet::Sun, Planet::Mercury, Planet::Venus, Planet::Mars,
        Planet::Jupiter, Planet::Saturn, Planet::Saturn, Planet::Jupiter
    };
    return lords[clampInt(sign, 0, 11)];
}

int moolatrikonaSign(Planet planet) {
    switch (planet) {
        case Planet::Sun: return 4;      // Leo
        case Planet::Moon: return 1;     // Taurus
        case Planet::Mars: return 0;     // Aries
        case Planet::Mercury: return 5;  // Virgo
        case Planet::Jupiter: return 8;  // Sagittarius
        case Planet::Venus: return 6;    // Libra
        case Planet::Saturn: return 9;   // Capricorn
        default: return -1;
    }
}

// 恒星黄经：擢升点 / 深陷点。
std::pair<double, double> exaltationPoints(Planet planet) {
    switch (planet) {
        case Planet::Sun: return {10.0, 190.0};
        case Planet::Moon: return {43.0, 283.0};
        case Planet::Mars: return {298.0, 118.0};
        case Planet::Mercury: return {165.0, 345.0};
        case Planet::Jupiter: return {65.0, 245.0};
        case Planet::Venus: return {357.0, 177.0};
        case Planet::Saturn: return {200.0, 20.0};
        default: return {0.0, 0.0};
    }
}

double meanDailyMotion(Planet planet) {
    switch (planet) {
        case Planet::Sun: return 0.9856;
        case Planet::Moon: return 13.1764;
        case Planet::Mars: return 0.5240;
        case Planet::Mercury: return 1.1760;
        case Planet::Jupiter: return 0.0831;
        case Planet::Venus: return 1.1760;
        case Planet::Saturn: return 0.0339;
        default: return 1.0;
    }
}

bool naturalFriend(Planet planet, Planet other) {
    switch (planet) {
        case Planet::Sun: return other == Planet::Moon || other == Planet::Mars || other == Planet::Jupiter;
        case Planet::Moon: return other == Planet::Sun || other == Planet::Mercury;
        case Planet::Mars: return other == Planet::Sun || other == Planet::Moon || other == Planet::Jupiter;
        case Planet::Mercury: return other == Planet::Sun || other == Planet::Venus;
        case Planet::Jupiter: return other == Planet::Sun || other == Planet::Moon || other == Planet::Mars;
        case Planet::Venus: return other == Planet::Mercury || other == Planet::Saturn;
        case Planet::Saturn: return other == Planet::Mercury || other == Planet::Venus;
        default: return false;
    }
}

bool naturalEnemy(Planet planet, Planet other) {
    switch (planet) {
        case Planet::Sun: return other == Planet::Venus || other == Planet::Saturn;
        case Planet::Moon: return false;
        case Planet::Mars: return other == Planet::Mercury;
        case Planet::Mercury: return other == Planet::Moon;
        case Planet::Jupiter: return other == Planet::Mercury || other == Planet::Venus;
        case Planet::Venus: return other == Planet::Sun || other == Planet::Moon;
        case Planet::Saturn: return other == Planet::Sun || other == Planet::Moon || other == Planet::Mars;
        default: return false;
    }
}

// Saptavargaja 的关系评分：根本三分 / 本宫 / 大友 / 友 / 中 / 敌 / 大敌。
double relationshipScore(Planet planet, int sign, bool allowFractionalMoolatrikona = false,
                         double degreeInSign = 0.0) {
    const Planet lord = signLord(sign);
    if (sign == moolatrikonaSign(planet)) {
        if (!allowFractionalMoolatrikona || degreeInSign < 10.0) return 45.0;
        return 30.0;
    }
    if (planet == lord) return 30.0;

    const bool friendForward = naturalFriend(planet, lord);
    const bool friendBackward = naturalFriend(lord, planet);
    const bool enemyForward = naturalEnemy(planet, lord);
    const bool enemyBackward = naturalEnemy(lord, planet);

    if (friendForward && friendBackward) return 20.0;
    if (friendForward) return 15.0;
    if (enemyForward && enemyBackward) return 2.0;
    if (enemyForward) return 4.0;
    if (enemyBackward) return 4.0;
    return 10.0;
}

int weekdayIndex(double julianDay) {
    return (static_cast<int>(std::floor(julianDay + 0.5)) + 1) % 7;  // 0 = Sunday
}

Planet weekdayLord(int index) {
    static const Planet lords[7] = {
        Planet::Sun, Planet::Moon, Planet::Mars, Planet::Mercury,
        Planet::Jupiter, Planet::Venus, Planet::Saturn
    };
    return lords[clampInt(index, 0, 6)];
}

// Chaldean 行星时次序，从星期主开始循环。
Planet horaLord(Planet dayLord, int hourIndex) {
    static const Planet sequence[7] = {
        Planet::Sun, Planet::Venus, Planet::Mercury, Planet::Moon,
        Planet::Saturn, Planet::Jupiter, Planet::Mars
    };
    int start = 0;
    for (int i = 0; i < 7; ++i) {
        if (sequence[i] == dayLord) { start = i; break; }
    }
    return sequence[(start + hourIndex) % 7];
}

bool isFemalePlanet(Planet planet) {
    return planet == Planet::Moon || planet == Planet::Venus;
}

bool isBeneficForDrik(Planet planet, bool moonWaxing, bool mercuryWithMalefic) {
    switch (planet) {
        case Planet::Jupiter:
        case Planet::Venus:
            return true;
        case Planet::Sun:
        case Planet::Mars:
        case Planet::Saturn:
            return false;
        case Planet::Moon:
            return moonWaxing;
        case Planet::Mercury:
            return !mercuryWithMalefic;
        default:
            return false;
    }
}

const PlanetPosition* findPosition(const NatalChart& chart, Planet planet) {
    for (const auto& position : chart.planets) {
        if (position.planet == planet) return &position;
    }
    return nullptr;
}

double positionLongitude(const NatalChart& chart, Planet planet, double fallback) {
    const PlanetPosition* position = findPosition(chart, planet);
    return position ? position->siderealLongitude : fallback;
}

}  // namespace

double ShadbalaCalculator::requiredRupas(Planet planet) {
    switch (planet) {
        case Planet::Sun: return 6.5;
        case Planet::Moon: return 6.0;
        case Planet::Mars: return 5.0;
        case Planet::Mercury: return 7.0;
        case Planet::Jupiter: return 6.5;
        case Planet::Venus: return 5.5;
        case Planet::Saturn: return 5.0;
        default: return 0.0;
    }
}

ShadbalaReport ShadbalaCalculator::compute(const NatalChart& chart, const BirthData& birth) {
    ShadbalaReport report;

    const double sunLongitude = positionLongitude(chart, Planet::Sun, 0.0);
    const double moonLongitude = positionLongitude(chart, Planet::Moon, 0.0);

    // 地方平太阳时（忽略均时差），用于昼夜与行星时。
    double localSolarHours = birth.hour + birth.minute / 60.0
                             + (birth.longitude - birth.timezoneHours * 15.0) / 15.0;
    localSolarHours = std::fmod(localSolarHours, 24.0);
    if (localSolarHours < 0.0) localSolarHours += 24.0;

    const PlanetPosition* sunPosition = findPosition(chart, Planet::Sun);
    const double sunDeclination = sunPosition ? sunPosition->declination : 0.0;
    const double latitudeRad = birth.latitude * kPi / 180.0;
    const double declinationRad = sunDeclination * kPi / 180.0;
    double cosHourAngle = -std::tan(latitudeRad) * std::tan(declinationRad);
    cosHourAngle = std::clamp(cosHourAngle, -1.0, 1.0);
    const double halfDayHours = std::acos(cosHourAngle) * 12.0 / kPi;
    const double sunrise = 12.0 - halfDayHours;
    const double sunset = 12.0 + halfDayHours;
    const bool isDaytime = localSolarHours >= sunrise && localSolarHours < sunset;
    const double dayFactor = 0.5 + 0.5 * std::cos(kPi * (12.0 - localSolarHours) / 12.0);

    const int ascendantSign = static_cast<int>(std::floor(chart.ascendantSidereal / 30.0)) % 12;
    const double moonSunDiff = normalizeDegrees(moonLongitude - sunLongitude);
    const bool moonWaxing = moonSunDiff < 180.0;
    const double pakshaBase = shortestArc(moonLongitude, sunLongitude) / 3.0;

    const int weekday = weekdayIndex(chart.julianDayUT);
    const Planet varaLord = weekdayLord(weekday);
    BirthData calendar = birth;
    calendar.hour = 12;
    calendar.minute = 0;
    calendar.second = 0.0;
    calendar.month = 1;
    calendar.day = 1;
    const Planet abdaLord = weekdayLord(weekdayIndex(localToJulianDayUT(calendar)));
    calendar.month = birth.month;
    const Planet masaLord = weekdayLord(weekdayIndex(localToJulianDayUT(calendar)));

    double houseTribhagaLord = 0.0;
    if (isDaytime && sunset > sunrise) {
        const int segment = clampInt(static_cast<int>((localSolarHours - sunrise) /
                                                     ((sunset - sunrise) / 3.0)), 0, 2);
        static const Planet dayLords[3] = {Planet::Mercury, Planet::Sun, Planet::Saturn};
        houseTribhagaLord = static_cast<double>(static_cast<int>(dayLords[segment]));
    } else {
        const double nightLength = 24.0 - (sunset - sunrise);
        double intoNight = localSolarHours - sunset;
        if (intoNight < 0.0) intoNight += 24.0;
        const int segment = nightLength > 0.0
                                ? clampInt(static_cast<int>(intoNight / (nightLength / 3.0)), 0, 2)
                                : 0;
        static const Planet nightLords[3] = {Planet::Moon, Planet::Venus, Planet::Mars};
        houseTribhagaLord = static_cast<double>(static_cast<int>(nightLords[segment]));
    }

    const int horaIndex = static_cast<int>((localSolarHours - sunrise + 24.0));
    const Planet horaLordPlanet = horaLord(varaLord, horaIndex % 24);

    // 先算相位（Dṛk Bala）：需要所有行星的明亮/凶吉属性。
    std::array<double, 7> drikByPlanet = {0.0};
    for (const auto& caster : chart.planets) {
        if (!isLuminaryOrPlanet(caster.planet)) continue;
        const int casterIndex = static_cast<int>(caster.planet);

        bool mercuryWithMalefic = false;
        if (caster.planet == Planet::Mercury) {
            for (const auto& other : chart.planets) {
                if (other.planet == Planet::Mercury) continue;
                const bool maleficOther = other.planet == Planet::Sun || other.planet == Planet::Mars ||
                                          other.planet == Planet::Saturn || other.planet == Planet::Rahu ||
                                          other.planet == Planet::Ketu;
                if (maleficOther && shortestArc(caster.siderealLongitude, other.siderealLongitude) <= 10.0) {
                    mercuryWithMalefic = true;
                    break;
                }
            }
        }
        const bool casterBenefic = isBeneficForDrik(caster.planet, moonWaxing, mercuryWithMalefic);

        std::vector<double> aspectOffsets = {180.0};
        if (caster.planet == Planet::Mars) {
            aspectOffsets.push_back(90.0);
            aspectOffsets.push_back(210.0);
        } else if (caster.planet == Planet::Jupiter) {
            aspectOffsets.push_back(120.0);
            aspectOffsets.push_back(240.0);
        } else if (caster.planet == Planet::Saturn) {
            aspectOffsets.push_back(60.0);
            aspectOffsets.push_back(270.0);
        }

        for (const auto& target : chart.planets) {
            if (!isLuminaryOrPlanet(target.planet) || target.planet == caster.planet) continue;
            for (double offset : aspectOffsets) {
                const double diff = shortestArc(target.siderealLongitude,
                                                caster.siderealLongitude + offset);
                if (diff > 30.0) continue;
                const double strength = 60.0 * (1.0 - diff / 30.0);
                const double sign = casterBenefic ? 1.0 : -1.0;
                drikByPlanet[static_cast<int>(target.planet)] += sign * strength * 0.25;
            }
        }
        (void)casterIndex;
    }

    for (const auto& position : chart.planets) {
        if (!isLuminaryOrPlanet(position.planet)) continue;
        const Planet planet = position.planet;
        const int index = static_cast<int>(planet);

        PlanetShadbala entry;
        entry.planet = planet;
        entry.requiredRupas = requiredRupas(planet);
        ShadbalaComponents& c = entry.components;

        // ----- Sthana Bala -----
        c.uccha = shortestArc(position.siderealLongitude, exaltationPoints(planet).second) / 3.0;

        static const std::array<int, 7> kSaptavargaDivisions = {1, 2, 3, 7, 9, 12, 30};
        for (int division : kSaptavargaDivisions) {
            const VargaChart varga = VargaCalculator::compute(chart, division);
            for (const auto& vargaPosition : varga.planets) {
                if (vargaPosition.planet != planet) continue;
                c.saptavargaja += relationshipScore(planet, vargaPosition.sign,
                                                    division == 1, vargaPosition.degreesInSign);
            }
        }

        const VargaChart navamsha = VargaCalculator::compute(chart, 9);
        int navamshaSign = position.sign;
        for (const auto& vargaPosition : navamsha.planets) {
            if (vargaPosition.planet == planet) { navamshaSign = vargaPosition.sign; break; }
        }
        const bool oddRashi = position.sign % 2 == 0;
        const bool oddNavamsha = navamshaSign % 2 == 0;
        if (isFemalePlanet(planet)) {
            if (!oddRashi) c.ojhayugma += 15.0;
            if (!oddNavamsha) c.ojhayugma += 15.0;
        } else {
            if (oddRashi) c.ojhayugma += 15.0;
            if (oddNavamsha) c.ojhayugma += 15.0;
        }

        const int house = (position.sign - ascendantSign + 12) % 12 + 1;
        if (house == 1 || house == 4 || house == 7 || house == 10) {
            c.kendradi = 60.0;
        } else if (house == 2 || house == 5 || house == 8 || house == 11) {
            c.kendradi = 30.0;
        } else {
            c.kendradi = 15.0;
        }

        const int decan = clampInt(static_cast<int>(position.degreesInSign / 10.0), 0, 2);
        if ((planet == Planet::Sun || planet == Planet::Mars || planet == Planet::Jupiter) && decan == 0) {
            c.drekkana = 15.0;
        } else if (isFemalePlanet(planet) && decan == 1) {
            c.drekkana = 15.0;
        } else if ((planet == Planet::Mercury || planet == Planet::Saturn) && decan == 2) {
            c.drekkana = 15.0;
        }

        // ----- Dig Bala -----
        double weakestCusp = chart.ascendantSidereal;                 // Saturn
        if (planet == Planet::Sun || planet == Planet::Mars) {
            weakestCusp = normalizeDegrees(chart.mediumCoeliSidereal + 180.0);
        } else if (planet == Planet::Mercury || planet == Planet::Jupiter) {
            weakestCusp = normalizeDegrees(chart.ascendantSidereal + 180.0);
        } else if (planet == Planet::Moon || planet == Planet::Venus) {
            weakestCusp = chart.mediumCoeliSidereal;
        }
        c.digBala = shortestArc(position.siderealLongitude, weakestCusp) / 3.0;

        // ----- Kala Bala -----
        if (planet == Planet::Mercury) {
            c.nathonatha = 60.0;
        } else if (planet == Planet::Sun || planet == Planet::Jupiter || planet == Planet::Venus) {
            c.nathonatha = 60.0 * dayFactor;
        } else {
            c.nathonatha = 60.0 * (1.0 - dayFactor);
        }

        const bool pakshaBenefic = planet == Planet::Moon || planet == Planet::Mercury ||
                                   planet == Planet::Jupiter || planet == Planet::Venus;
        if (planet == Planet::Moon && !moonWaxing) {
            c.paksha = 60.0 - pakshaBase;
        } else if (pakshaBenefic) {
            c.paksha = pakshaBase;
        } else {
            c.paksha = 60.0 - pakshaBase;
        }

        if (planet == Planet::Jupiter ||
            static_cast<double>(static_cast<int>(planet)) == houseTribhagaLord) {
            c.tribhaga = 60.0;
        }

        if (planet == abdaLord) c.abda = 15.0;
        if (planet == masaLord) c.masa = 30.0;
        if (planet == varaLord) c.vara = 45.0;
        if (planet == horaLordPlanet) c.hora = 60.0;

        const double tropical = position.tropicalLongitude;
        const double northSouthMagnitude = std::fabs(std::sin(tropical * kPi / 180.0));
        bool ayanaPositive = false;
        if (planet == Planet::Mercury) {
            ayanaPositive = true;
        } else if (planet == Planet::Moon || planet == Planet::Saturn) {
            ayanaPositive = tropical >= 180.0;
        } else {
            ayanaPositive = tropical < 180.0;
        }
        c.ayana = std::clamp(30.0 * (1.0 + (ayanaPositive ? northSouthMagnitude : -northSouthMagnitude)),
                             0.0, 60.0);

        // ----- Cheshta Bala -----
        if (planet == Planet::Sun) {
            c.cheshtaBala = c.ayana;
        } else if (planet == Planet::Moon) {
            c.cheshtaBala = c.paksha;
        } else {
            const double speedRatio = std::fabs(position.speed) / meanDailyMotion(planet);
            if (position.speed < 0.0) {
                c.cheshtaBala = 60.0;
            } else if (speedRatio < 0.1) {
                c.cheshtaBala = 15.0;
            } else if (speedRatio < 0.5) {
                c.cheshtaBala = 15.0;
            } else if (speedRatio < 1.0) {
                c.cheshtaBala = 30.0;
            } else if (speedRatio < 1.5) {
                c.cheshtaBala = 7.5;
            } else {
                c.cheshtaBala = 45.0;
            }
        }

        // ----- Naisargika Bala & Drik Bala -----
        // 索引按 Planet 枚举顺序：Sun, Moon, Mercury, Venus, Mars, Jupiter, Saturn。
        static const std::array<double, 7> kNaturalStrength = {
            60.0, 51.4286, 25.7143, 42.8571, 17.1429, 34.2857, 8.5714
        };
        c.naisargikaBala = kNaturalStrength[index];
        c.drikBala = drikByPlanet[index];

        report.planets.push_back(entry);
    }

    return report;
}

}  // namespace jyotish
