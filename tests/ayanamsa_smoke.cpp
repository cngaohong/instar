#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include "core/Ayanamsa.h"
#include "core/DateTimeUtils.h"
#include "core/VedicCalculator.h"

using namespace jyotish;

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "ayanamsa_smoke FAILED: " << message << "\n";
        std::abort();
    }
}

BirthData sampleBirth(Ayanamsa ayanamsa) {
    BirthData data;
    data.year = 1990;
    data.month = 1;
    data.day = 1;
    data.hour = 12;
    data.minute = 0;
    data.latitude = 39.9042;
    data.longitude = 116.4074;
    data.timezoneHours = 8.0;
    data.ayanamsa = ayanamsa;
    return data;
}

void testTable() {
    check(ayanamsaList().size() == 8, "eight ayanamsa choices");

    check(ayanamsaSwissId(Ayanamsa::Lahiri) == 1, "Lahiri maps to SE_SIDM_LAHIRI");
    check(ayanamsaSwissId(Ayanamsa::Raman) == 3, "Raman maps to SE_SIDM_RAMAN");
    check(ayanamsaSwissId(Ayanamsa::Krishnamurti) == 5, "KP maps to SE_SIDM_KRISHNAMURTI");
    check(ayanamsaSwissId(Ayanamsa::FaganBradley) == 0, "Fagan-Bradley maps to 0");
    check(ayanamsaSwissId(Ayanamsa::TrueChitra) == 27, "True Chitra maps to 27");
    check(ayanamsaSwissId(Ayanamsa::Yukteshwar) == 7, "Yukteshwar maps to 7");
    check(ayanamsaSwissId(Ayanamsa::JnBhasin) == 8, "J.N. Bhasin maps to 8");
    check(ayanamsaSwissId(Ayanamsa::TruePushya) == 29, "True Pushya maps to 29");

    // 每个条目的 id 必须唯一且与下标一致，避免界面下拉框与枚举错位。
    for (std::size_t i = 0; i < ayanamsaList().size(); ++i) {
        check(static_cast<std::size_t>(ayanamsaList()[i].id) == i, "table order matches enum");
        check(std::string(ayanamsaList()[i].name).size() > 3, "name filled");
        check(std::string(ayanamsaList()[i].chinese).size() > 0, "chinese name filled");
        check(std::string(ayanamsaList()[i].key).size() > 1, "key filled");
    }

    Ayanamsa parsed = Ayanamsa::TruePushya;
    check(ayanamsaFromKey("Lahiri", parsed) && parsed == Ayanamsa::Lahiri, "parse Lahiri");
    check(ayanamsaFromKey("KP", parsed) && parsed == Ayanamsa::Krishnamurti, "parse KP");
    check(ayanamsaFromKey("fagan-bradley", parsed) && parsed == Ayanamsa::FaganBradley,
          "parse fagan-bradley");
    check(ayanamsaFromKey("TrueChitra", parsed) && parsed == Ayanamsa::TrueChitra, "parse TrueChitra");
    check(ayanamsaFromKey("拉希里", parsed) && parsed == Ayanamsa::Lahiri, "parse chinese name");
    check(!ayanamsaFromKey("not-a-mode", parsed), "unknown key rejected");
}

void testValuesDiffer() {
    VedicCalculator lahiricalc(std::string(), Ayanamsa::Lahiri);
    const NatalChart lahiri = lahiricalc.computeNatalChart(sampleBirth(Ayanamsa::Lahiri));

    VedicCalculator ramanCalc(std::string(), Ayanamsa::Raman);
    const NatalChart raman = ramanCalc.computeNatalChart(sampleBirth(Ayanamsa::Raman));

    check(lahiri.ayanamsaId == Ayanamsa::Lahiri, "chart records Lahiri");
    check(raman.ayanamsaId == Ayanamsa::Raman, "chart records Raman");

    // 1990 年前后：Lahiri ≈ 23.72°，Raman ≈ 22.35°，相差约 1.3°。
    check(lahiri.ayanamsa > 23.0 && lahiri.ayanamsa < 24.5, "Lahiri value in range for 1990");
    check(raman.ayanamsa > 21.8 && raman.ayanamsa < 23.2, "Raman value in range for 1990");
    check(lahiri.ayanamsa - raman.ayanamsa > 1.0, "Lahiri ahead of Raman by about a degree");

    // 同一时刻换岁差：恒星黄经 = 回归黄经 - 岁差，故差值符号相反。
    check(std::fabs((lahiri.ascendantSidereal - raman.ascendantSidereal) +
                    (lahiri.ayanamsa - raman.ayanamsa)) < 1e-6,
          "ascendant shifts exactly with ayanamsa");
    check(lahiri.planets.size() == raman.planets.size(), "same planet count");
    check(std::fabs((lahiri.planets.front().siderealLongitude - raman.planets.front().siderealLongitude) +
                    (lahiri.ayanamsa - raman.ayanamsa)) < 1e-6,
          "planet longitude shifts exactly with ayanamsa");

    // 同一实例切换岁差后再算，结果应与新建实例一致（swe_set_sid_mode 是全局状态）。
    VedicCalculator shared(std::string(), Ayanamsa::Lahiri);
    shared.computeNatalChart(sampleBirth(Ayanamsa::Lahiri));
    const NatalChart switched = shared.computeNatalChart(sampleBirth(Ayanamsa::FaganBradley));
    VedicCalculator fresh(std::string(), Ayanamsa::FaganBradley);
    const NatalChart reference = fresh.computeNatalChart(sampleBirth(Ayanamsa::FaganBradley));
    check(std::fabs(switched.ayanamsa - reference.ayanamsa) < 1e-9, "switching ayanamsa is deterministic");
    check(std::fabs(switched.ascendantSidereal - reference.ascendantSidereal) < 1e-9,
          "switching ayanamsa updates ascendant");

    // 24 小时之隔的岁差差值与度/年增长率一致（约 50.3 角秒/年 → 每天约 0.0000357°）。
    const NatalChart nextDay = fresh.computeNatalChart([] {
        BirthData data = sampleBirth(Ayanamsa::FaganBradley);
        data.day = 2;
        return data;
    }());
    const double perDay = nextDay.ayanamsa - reference.ayanamsa;
    check(perDay > 0.0 && perDay < 0.001, "ayanamsa increases with time");
}

}  // namespace

int main() {
    testTable();
    testValuesDiffer();
    std::cout << "ayanamsa_smoke OK (8 sidereal modes wired through the ephemeris adapter)\n";
    return 0;
}
