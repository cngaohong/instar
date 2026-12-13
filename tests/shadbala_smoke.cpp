#include <cassert>
#include <cmath>
#include <iostream>

#include "core/ShadbalaCalculator.h"

using namespace jyotish;

namespace {

NatalChart baseChart() {
    NatalChart chart;
    chart.julianDayUT = 2447892.6667;
    chart.ascendantSidereal = 348.1199;
    chart.mediumCoeliSidereal = 80.0;
    chart.ayanamsa = 23.7174;

    const double longitudes[7] = {10.0, 43.0, 165.0, 357.0, 298.0, 65.0, 20.0};
    for (int i = 0; i < 7; ++i) {
        PlanetPosition position;
        position.planet = static_cast<Planet>(i);
        position.siderealLongitude = longitudes[i];
        position.tropicalLongitude = longitudes[i] + chart.ayanamsa;
        position.sign = static_cast<int>(std::floor(longitudes[i] / 30.0)) % 12;
        position.degreesInSign = longitudes[i] - position.sign * 30.0;
        position.speed = 0.5;
        position.declination = 0.0;
        chart.planets.push_back(position);
    }
    return chart;
}

BirthData baseBirth() {
    BirthData birth;
    birth.year = 1990;
    birth.month = 1;
    birth.day = 1;
    birth.hour = 12;
    birth.minute = 0;
    birth.latitude = 39.9042;
    birth.longitude = 116.4074;
    birth.timezoneHours = 8.0;
    return birth;
}

const PlanetShadbala* findEntry(const ShadbalaReport& report, Planet planet) {
    for (const auto& entry : report.planets) {
        if (entry.planet == planet) return &entry;
    }
    return nullptr;
}

void closeTo(double actual, double expected, double tolerance, const char* label) {
    if (std::fabs(actual - expected) > tolerance) {
        std::cerr << label << ": expected " << expected << ", got " << actual << "\n";
        std::abort();
    }
}

}  // namespace

int main() {
    const NatalChart chart = baseChart();
    const ShadbalaReport report = ShadbalaCalculator::compute(chart, baseBirth());

    assert(report.planets.size() == 7);
    assert(findEntry(report, Planet::Rahu) == nullptr);
    assert(findEntry(report, Planet::Ketu) == nullptr);

    const auto* sun = findEntry(report, Planet::Sun);
    const auto* saturn = findEntry(report, Planet::Saturn);
    const auto* mercury = findEntry(report, Planet::Mercury);
    const auto* jupiter = findEntry(report, Planet::Jupiter);
    assert(sun && saturn && mercury && jupiter);

    // 太阳在擢升点 -> Uccha Bala = 60；土星在深陷点 -> 0。
    closeTo(sun->components.uccha, 60.0, 1e-6, "sun uccha");
    closeTo(saturn->components.uccha, 0.0, 1e-6, "saturn uccha");

    // 自然力为固定值。
    closeTo(sun->components.naisargika(), 60.0, 1e-4, "sun naisargika");
    closeTo(saturn->components.naisargika(), 8.5714, 1e-4, "saturn naisargika");
    const auto* mercuryCheck = findEntry(report, Planet::Mercury);
    const auto* venusCheck = findEntry(report, Planet::Venus);
    const auto* marsCheck = findEntry(report, Planet::Mars);
    const auto* jupiterCheck = findEntry(report, Planet::Jupiter);
    closeTo(mercuryCheck->components.naisargika(), 25.7143, 1e-4, "mercury naisargika");
    closeTo(venusCheck->components.naisargika(), 42.8571, 1e-4, "venus naisargika");
    closeTo(marsCheck->components.naisargika(), 17.1429, 1e-4, "mars naisargika");
    closeTo(jupiterCheck->components.naisargika(), 34.2857, 1e-4, "jupiter naisargika");

    // 分量取值域校验。
    for (const auto& entry : report.planets) {
        const auto& c = entry.components;
        assert(c.saptavargaja >= 0.0 && c.saptavargaja <= 315.0);
        assert(c.ojhayugma <= 30.0);
        assert(c.kendradi == 15.0 || c.kendradi == 30.0 || c.kendradi == 60.0);
        assert(c.drekkana == 0.0 || c.drekkana == 15.0);
        assert(c.dig() >= 0.0 && c.dig() <= 60.0);
        assert(c.ayana >= 0.0 && c.ayana <= 60.0);
        assert(c.totalRupas() > 0.0);
        assert(entry.ratio() > 0.0);
    }

    closeTo(mercury->components.nathonatha, 60.0, 1e-6, "mercury nathonatha");
    closeTo(jupiter->components.tribhaga, 60.0, 1e-6, "jupiter tribhaga");

    // 太阳在 MC(80°) 时 Dig Bala 应为 60（最强点）。
    NatalChart digChart = baseChart();
    digChart.planets[0].siderealLongitude = 80.0;
    digChart.planets[0].sign = 2;
    digChart.planets[0].degreesInSign = 20.0;
    const auto digReport = ShadbalaCalculator::compute(digChart, baseBirth());
    const auto* digSun = findEntry(digReport, Planet::Sun);
    closeTo(digSun->components.dig(), 60.0, 1e-6, "sun dig at MC");

    closeTo(ShadbalaCalculator::requiredRupas(Planet::Mercury), 7.0, 1e-9, "mercury requirement");
    closeTo(ShadbalaCalculator::requiredRupas(Planet::Saturn), 5.0, 1e-9, "saturn requirement");

    std::cout << "shadbala_smoke passed\n";
    return 0;
}
