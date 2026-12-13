#include "core/VargaCalculator.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>

namespace jyotish {
namespace {

constexpr double kEpsilon = 1e-9;

int normalizeSign(double longitude) {
    double value = std::fmod(longitude, 360.0);
    if (value < 0.0) value += 360.0;
    int sign = static_cast<int>(std::floor(value / 30.0));
    return std::clamp(sign, 0, 11);
}

double degreeWithinSign(double longitude) {
    double value = std::fmod(longitude, 360.0);
    if (value < 0.0) value += 360.0;
    const int sign = normalizeSign(value);
    const double degree = value - sign * 30.0;
    return std::clamp(degree, 0.0, 29.999999999);
}

// 奇数星座：Aries(0)、Gemini(2)、Leo(4)、Libra(6)、Sagittarius(8)、Aquarius(10)。
bool isOddSign(int sign) { return sign % 2 == 0; }

// 0 = movable（动），1 = fixed（定），2 = dual（双）。
int modality(int sign) { return sign % 3; }

// 元素起算座：火→Aries(0)，土→Cancer(3)，风→Libra(6)，水→Capricorn(9)。
int elementStartSign(int sign) { return (sign % 4) * 3; }

int sliceIndex(double degree, int parts) {
    int index = static_cast<int>(std::floor((degree + kEpsilon) * parts / 30.0));
    return std::clamp(index, 0, parts - 1);
}

int trimshamshaSign(int sign, double degree) {
    const double d = degree + kEpsilon;
    if (isOddSign(sign)) {
        if (d < 5.0) return 0;    // Mars   -> Aries
        if (d < 10.0) return 10;  // Saturn -> Aquarius
        if (d < 18.0) return 8;   // Jupiter-> Sagittarius
        if (d < 25.0) return 2;   // Mercury-> Gemini
        return 6;                 // Venus  -> Libra
    }
    if (d < 5.0) return 1;        // Venus  -> Taurus
    if (d < 12.0) return 5;       // Mercury-> Virgo
    if (d < 20.0) return 11;      // Jupiter-> Pisces
    if (d < 25.0) return 9;       // Saturn -> Capricorn
    return 7;                     // Mars   -> Scorpio
}

int vargaSign(double longitude, int division) {
    const int sign = normalizeSign(longitude);
    const double degree = degreeWithinSign(longitude);

    if (division == 1) return sign;

    int start = sign;
    int parts = division;

    switch (division) {
        case 2: {
            // Hora：奇座前半 Sun(Leo)、后半 Moon(Cancer)；偶座相反。
            const int k = sliceIndex(degree, 2);
            return isOddSign(sign) ? (k == 0 ? 4 : 3) : (k == 0 ? 3 : 4);
        }
        case 3: {
            const std::array<int, 3> offsets = {0, 4, 8};  // 本座、第五、第九
            return (sign + offsets[sliceIndex(degree, 3)]) % 12;
        }
        case 4: {
            const std::array<int, 4> offsets = {0, 3, 6, 9};  // 本座及三个 Kendra
            return (sign + offsets[sliceIndex(degree, 4)]) % 12;
        }
        case 7:
            start = isOddSign(sign) ? sign : sign + 6;  // 偶座自第七座起
            break;
        case 9:
            // 动座自本座、定座自第九、双元座自第五起。
            start = modality(sign) == 0 ? sign : (modality(sign) == 1 ? sign + 8 : sign + 4);
            break;
        case 10:
            start = isOddSign(sign) ? sign : sign + 8;  // 偶座自第九座起
            break;
        case 12:
            start = sign;
            break;
        case 16:
            start = modality(sign) == 0 ? 0 : (modality(sign) == 1 ? 4 : 8);
            break;
        case 20:
            start = modality(sign) == 0 ? 0 : (modality(sign) == 1 ? 8 : 4);
            break;
        case 24:
            start = isOddSign(sign) ? 4 : 3;  // 奇座自 Leo、偶座自 Cancer
            break;
        case 27:
            start = elementStartSign(sign);
            break;
        case 30:
            return trimshamshaSign(sign, degree);
        case 40:
            start = isOddSign(sign) ? 0 : 6;  // 奇座自 Aries、偶座自 Libra
            break;
        case 45:
            start = modality(sign) == 0 ? 0 : (modality(sign) == 1 ? 4 : 8);
            break;
        case 60:
            start = sign;  // 度数加倍后按 12 取余，等价于自本座顺数 k 段
            break;
        default:
            break;
    }

    return (start + sliceIndex(degree, parts)) % 12;
}

}  // namespace

std::vector<VargaCalculator::DivisionInfo> VargaCalculator::supportedDivisions() {
    return {
        {1,  "Rashi",            "本命盘"},
        {2,  "Hora",             "财富"},
        {3,  "Drekkana",         "兄弟姐妹与勇气"},
        {4,  "Chaturthamsa",     "住宅与不动产"},
        {7,  "Saptamsa",         "子女"},
        {9,  "Navamsha",         "婚姻与星曜力量"},
        {10, "Dashamsha",        "事业与地位"},
        {12, "Dvadashamsha",     "父母"},
        {16, "Shodashamsha",     "车马与安乐"},
        {20, "Vimshamsha",       "信仰与修行"},
        {24, "Chaturvimshamsha", "教育与悟性"},
        {27, "Saptavimshamsha",  "体力与强弱"},
        {30, "Trimsamsha",       "灾厄与考验"},
        {40, "Khavedamsha",      "总体吉凶"},
        {45, "Akshavedamsha",    "综合品性"},
        {60, "Shashtiamsha",     "一切事项"}
    };
}

bool VargaCalculator::isSupported(int division) {
    const auto divisions = supportedDivisions();
    return std::any_of(divisions.begin(), divisions.end(),
                       [division](const DivisionInfo& info) { return info.division == division; });
}

std::string VargaCalculator::divisionName(int division) {
    for (const auto& info : supportedDivisions()) {
        if (info.division == division) return info.sanskritName;
    }
    return "Unknown";
}

VargaChart VargaCalculator::compute(const NatalChart& natal, int division) {
    if (!isSupported(division)) {
        throw std::invalid_argument("Unsupported division: " + std::to_string(division));
    }

    VargaChart result;
    result.division = division;
    result.ascendantSign = vargaSign(natal.ascendantSidereal, division);
    result.planets.reserve(natal.planets.size());
    for (auto position : natal.planets) {
        position.sign = vargaSign(position.siderealLongitude, division);
        result.planets.push_back(position);
    }
    return result;
}

}  // namespace jyotish
