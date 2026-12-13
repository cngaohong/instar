#pragma once

#include <vector>

#include "core/AstroTypes.h"

namespace jyotish {

// 所有力量值以 virupa（分力）计，60 virupa = 1 rupa。
struct ShadbalaComponents {
    // Sthana Bala 的五个子项
    double uccha = 0.0;
    double saptavargaja = 0.0;
    double ojhayugma = 0.0;
    double kendradi = 0.0;
    double drekkana = 0.0;

    // Kala Bala 的子项
    double nathonatha = 0.0;
    double paksha = 0.0;
    double tribhaga = 0.0;
    double abda = 0.0;
    double masa = 0.0;
    double vara = 0.0;
    double hora = 0.0;
    double ayana = 0.0;

    // 六大项
    double sthana() const { return uccha + saptavargaja + ojhayugma + kendradi + drekkana; }
    double dig() const { return digBala; }
    double kala() const {
        return nathonatha + paksha + tribhaga + abda + masa + vara + hora + ayana;
    }
    double cheshta() const { return cheshtaBala; }
    double naisargika() const { return naisargikaBala; }
    double drik() const { return drikBala; }

    double digBala = 0.0;
    double cheshtaBala = 0.0;
    double naisargikaBala = 0.0;
    double drikBala = 0.0;

    double totalVirupas() const {
        return sthana() + dig() + kala() + cheshta() + naisargika() + drik();
    }
    double totalRupas() const { return totalVirupas() / 60.0; }
};

struct PlanetShadbala {
    Planet planet = Planet::Sun;
    ShadbalaComponents components;
    double requiredRupas = 0.0;
    bool meetsRequirement() const {
        return components.totalRupas() + 1e-9 >= requiredRupas;
    }
    double ratio() const {
        return requiredRupas > 0.0 ? components.totalRupas() / requiredRupas : 0.0;
    }
};

struct ShadbalaReport {
    std::vector<PlanetShadbala> planets;
};

// 按 BPHS 第 27 章（参照 Saravali 口径）计算七曜 Shadbala。
// 罗睺、计都不参与 Shadbala。
class ShadbalaCalculator {
public:
    static ShadbalaReport compute(const NatalChart& chart, const BirthData& birth);

    static double requiredRupas(Planet planet);
};

}  // namespace jyotish
