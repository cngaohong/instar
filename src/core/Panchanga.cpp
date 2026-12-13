#include "core/Panchanga.h"

#include <cmath>

#include "core/DateTimeUtils.h"
#include "core/Nakshatra.h"

namespace jyotish {

namespace {

// 15 个月相名（Shukla 与 Krishna 共用前 14 个，第 15 个分别是满月与新月）。
const char* kPakshaTithi[14] = {
    "Pratipada", "Dwitiya",  "Tritiya",    "Chaturthi", "Panchami",
    "Shashthi",  "Saptami",  "Ashtami",    "Navami",    "Dashami",
    "Ekadashi",  "Dwadashi", "Trayodashi", "Chaturdashi"};

const char* kYogaNames[27] = {
    "Vishkambha", "Priti",     "Ayushman",  "Saubhagya", "Shobhana",  "Atiganda",
    "Sukarma",    "Dhriti",    "Shula",     "Ganda",     "Vriddhi",   "Dhruva",
    "Vyaghata",   "Harshana",  "Vajra",     "Siddhi",    "Vyatipata", "Variyana",
    "Parigha",    "Shiva",     "Siddha",    "Sadhya",    "Shubha",    "Shukla",
    "Brahma",     "Indra",     "Vaidhriti"};

// 七个可动半日循环，用于 Karana 的 1..56 号。
const char* kMovableKarana[7] = {"Bava",   "Balava", "Kaulava", "Taitila",
                                 "Gara",   "Vanija", "Vishti"};

const char* kVaraNames[7] = {"Ravivara", "Somavara",  "Mangalavara", "Budhavara",
                             "Guruvara", "Shukravara", "Shanivara"};
}  // namespace

std::string Panchanga::pakshaName(int index) {
    return index < 15 ? "Shukla" : "Krishna";
}

std::string Panchanga::tithiName(int index) {
    const int clamped = ((index % kTithiCount) + kTithiCount) % kTithiCount;
    if (clamped == 14) return "Purnima";
    if (clamped == 29) return "Amavasya";
    return kPakshaTithi[clamped % 15];
}

std::string Panchanga::yogaName(int index) {
    const int clamped = ((index % kYogaCount) + kYogaCount) % kYogaCount;
    return kYogaNames[clamped];
}

std::string Panchanga::karanaName(int index) {
    const int clamped = ((index % kKaranaCount) + kKaranaCount) % kKaranaCount;
    if (clamped == 0) return "Kimstughna";
    if (clamped == 57) return "Shakuni";
    if (clamped == 58) return "Chatushpada";
    if (clamped == 59) return "Naga";
    return kMovableKarana[(clamped - 1) % 7];
}

std::string Panchanga::varaName(int index) {
    const int clamped = ((index % 7) + 7) % 7;
    return kVaraNames[clamped];
}

Planet Panchanga::varaLordOf(int index) {
    // 周日 → 太阳，周一 → 月亮，依「日、月、火、水、木、金、土」排列。
    static const Planet kLords[7] = {Planet::Sun,  Planet::Moon, Planet::Mars,
                                     Planet::Mercury, Planet::Jupiter, Planet::Venus,
                                     Planet::Saturn};
    const int clamped = ((index % 7) + 7) % 7;
    return kLords[clamped];
}

PanchangaReport Panchanga::compute(const NatalChart& chart, double timezoneHours) {
    PanchangaReport report;
    for (const auto& position : chart.planets) {
        if (position.planet == Planet::Sun) report.sunSidereal = position.siderealLongitude;
        if (position.planet == Planet::Moon) report.moonSidereal = position.siderealLongitude;
    }

    const double elongation = normalizeDegrees(report.moonSidereal - report.sunSidereal);
    report.elongation = elongation;

    // Tithi：每 12° 一支，月亮超前太阳 12° 为一支。
    const double tithiRaw = elongation / 12.0;
    report.tithi.index = static_cast<int>(std::floor(tithiRaw)) % kTithiCount;
    report.tithi.number = report.tithi.index + 1;
    report.tithi.name = tithiName(report.tithi.index);
    report.tithi.detail = pakshaName(report.tithi.index);
    report.tithi.fraction = tithiRaw - std::floor(tithiRaw);

    // Vara：按出生地本地日期判定（JD 0.5 起为午夜，+1.5 后取整可得星期）。
    const double localJd = chart.julianDayUT + timezoneHours / 24.0;
    const int weekday = static_cast<int>(std::floor(localJd + 1.5)) % 7;
    report.vara.index = ((weekday % 7) + 7) % 7;
    report.vara.number = report.vara.index + 1;
    report.vara.name = varaName(report.vara.index);
    report.varaLord = varaLordOf(report.vara.index);
    report.vara.fraction = localJd - std::floor(localJd);

    // Nakshatra：月亮所在宿 + pada。
    const int nakshatra = Nakshatra::indexOf(report.moonSidereal);
    report.nakshatra.index = nakshatra;
    report.nakshatra.number = nakshatra + 1;
    report.nakshatra.name = Nakshatra::info(nakshatra).sanskrit;
    report.nakshatra.fraction = Nakshatra::fractionOf(report.moonSidereal);
    report.nakshatra.detail = "pada " + std::to_string(Nakshatra::padaOf(report.moonSidereal));
    report.nakshatraLord = Nakshatra::lordOf(nakshatra);

    // Yoga：日月黄经之和，每 13°20' 一支（恒星制）。
    const double yogaRaw = normalizeDegrees(report.sunSidereal + report.moonSidereal) /
                           (360.0 / kYogaCount);
    report.yoga.index = static_cast<int>(std::floor(yogaRaw)) % kYogaCount;
    report.yoga.number = report.yoga.index + 1;
    report.yoga.name = yogaName(report.yoga.index);
    report.yoga.fraction = yogaRaw - std::floor(yogaRaw);

    // Karana：每 6° 一个半日，一个朔望月共 60 个。
    const double karanaRaw = elongation / 6.0;
    report.karana.index = static_cast<int>(std::floor(karanaRaw)) % kKaranaCount;
    report.karana.number = report.karana.index + 1;
    report.karana.name = karanaName(report.karana.index);
    report.karana.fraction = karanaRaw - std::floor(karanaRaw);

    return report;
}

}  // namespace jyotish
