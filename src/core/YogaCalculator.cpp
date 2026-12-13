#include "YogaCalculator.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace jyotish {
namespace {

int signOfLongitude(double longitude) {
    const int sign = static_cast<int>(std::floor(longitude / 30.0)) % 12;
    return (sign + 12) % 12;
}

int houseOfSign(int sign, int ascendantSign) {
    return ((sign - ascendantSign) % 12 + 12) % 12 + 1;
}

bool isKendra(int house) { return house == 1 || house == 4 || house == 7 || house == 10; }
bool isTrikona(int house) { return house == 1 || house == 5 || house == 9; }

const Planet kSignLords[12] = {
    Planet::Mars, Planet::Venus, Planet::Mercury, Planet::Moon, Planet::Sun, Planet::Mercury,
    Planet::Venus, Planet::Mars, Planet::Jupiter, Planet::Saturn, Planet::Saturn, Planet::Jupiter};

int exaltation(Planet planet) {
    switch (planet) {
        case Planet::Sun: return 0;
        case Planet::Moon: return 1;
        case Planet::Mars: return 9;
        case Planet::Mercury: return 5;
        case Planet::Jupiter: return 3;
        case Planet::Venus: return 11;
        case Planet::Saturn: return 6;
        default: return -1;
    }
}

int debilitation(Planet planet) {
    const int ex = exaltation(planet);
    return ex < 0 ? -1 : (ex + 6) % 12;
}

bool owns(Planet planet, int sign) {
    if (sign < 0 || sign > 11) return false;
    switch (planet) {
        case Planet::Sun: return sign == 4;
        case Planet::Moon: return sign == 3;
        case Planet::Mars: return sign == 0 || sign == 7;
        case Planet::Mercury: return sign == 2 || sign == 5;
        case Planet::Jupiter: return sign == 8 || sign == 11;
        case Planet::Venus: return sign == 1 || sign == 6;
        case Planet::Saturn: return sign == 9 || sign == 10;
        default: return false;
    }
}

// 整宫制相位：火星 4/7/8、木星 5/7/9、土星 3/7/10、其余 7。
std::vector<int> aspectsOf(Planet planet) {
    switch (planet) {
        case Planet::Mars: return {4, 7, 8};
        case Planet::Jupiter: return {5, 7, 9};
        case Planet::Saturn: return {3, 7, 10};
        case Planet::Rahu:
        case Planet::Ketu: return {5, 7, 9};
        default: return {7};
    }
}

std::string dignityText(Planet planet, int sign) {
    if (owns(planet, sign)) return "入庙";
    if (exaltation(planet) == sign) return "擢升";
    if (debilitation(planet) == sign) return "落陷";
    return "中性";
}

std::string dignityTextEn(Planet planet, int sign) {
    if (owns(planet, sign)) return "in its own sign";
    if (exaltation(planet) == sign) return "exalted";
    if (debilitation(planet) == sign) return "debilitated";
    return "neutral";
}

std::string planetNameEn(Planet planet) {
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
        default: return "Ascendant";
    }
}

}  // namespace

YogaReport YogaCalculator::compute(const NatalChart& chart) {
    YogaReport report;
    const int asc = signOfLongitude(chart.ascendantSidereal);

    std::map<Planet, int> signOf;
    for (const auto& position : chart.planets) {
        if (position.planet == Planet::Ascendant) continue;
        signOf[position.planet] = position.sign;
    }
    auto sign = [&](Planet planet) -> int {
        auto it = signOf.find(planet);
        return it == signOf.end() ? -1 : it->second;
    };
    auto planetName = [](Planet planet) -> std::string {
        switch (planet) {
            case Planet::Sun: return "太阳";
            case Planet::Moon: return "月亮";
            case Planet::Mercury: return "水星";
            case Planet::Venus: return "金星";
            case Planet::Mars: return "火星";
            case Planet::Jupiter: return "木星";
            case Planet::Saturn: return "土星";
            case Planet::Rahu: return "罗睺";
            case Planet::Ketu: return "计都";
            default: return "上升";
        }
    };

    // 1) Gaja Kesari：木星自月亮起位于角宫。
    const int moonSign = sign(Planet::Moon);
    const int jupiterSign = sign(Planet::Jupiter);
    if (moonSign >= 0 && jupiterSign >= 0) {
        const int house = houseOfSign(jupiterSign, moonSign);
        if (isKendra(house)) {
            report.entries.push_back({
                "大象瑜伽", "Gaja Kesari Yoga",
                "木星位于自月亮起第 " + std::to_string(house) + " 宫（角宫）",
                "木星" + dignityText(Planet::Jupiter, jupiterSign) + "，主名誉、智慧与贵人助力",
                "Jupiter in house " + std::to_string(house) + " from the Moon (a kendra)",
                "Jupiter is " + dignityTextEn(Planet::Jupiter, jupiterSign) +
                    "; gives fame, wisdom and support from benefactors"});
        }
    }

    // 2) Budha-Aditya：水星与太阳同宫。
    const int sunSign = sign(Planet::Sun);
    const int mercurySign = sign(Planet::Mercury);
    if (sunSign >= 0 && sunSign == mercurySign) {
        report.entries.push_back({
            "水日瑜伽", "Budha-Aditya Yoga",
            "太阳与水星同落第 " + std::to_string(houseOfSign(sunSign, asc)) + " 宫",
            "主聪明、辩才与商业判断；距离越近越显著",
            "Sun and Mercury together in house " +
                std::to_string(houseOfSign(sunSign, asc)),
            "Gives intelligence, eloquence and business judgement; "
            "stronger when the two are closer"});
    }

    // 3) Pancha Mahapurusha：五大行星入庙/擢升且居角宫（自上升或月亮起）。
    struct Mahapurusha { Planet planet; const char* chinese; const char* sanskrit; };
    const Mahapurusha kings[] = {
        {Planet::Mars, "罗叉瑜伽", "Ruchaka Yoga"},
        {Planet::Mercury, "帕德拉瑜伽", "Bhadra Yoga"},
        {Planet::Jupiter, "天鹅瑜伽", "Hamsa Yoga"},
        {Planet::Venus, "玛拉维亚瑜伽", "Malavya Yoga"},
        {Planet::Saturn, "沙沙瑜伽", "Shasha Yoga"},
    };
    for (const auto& king : kings) {
        const int s = sign(king.planet);
        if (s < 0) continue;
        const bool strong = owns(king.planet, s) || exaltation(king.planet) == s;
        const int hLagna = houseOfSign(s, asc);
        const int hMoon = moonSign >= 0 ? houseOfSign(s, moonSign) : 0;
        if (strong && (isKendra(hLagna) || isKendra(hMoon))) {
            report.entries.push_back({
                king.chinese, king.sanskrit,
                std::string(planetName(king.planet)) + "在" + dignityText(king.planet, s) +
                    "，居自上升第 " + std::to_string(hLagna) + " 宫",
                "赋予该行星代表的品格、地位与持久成果",
                planetNameEn(king.planet) + " is " + dignityTextEn(king.planet, s) +
                    ", in house " + std::to_string(hLagna) + " from the Ascendant",
                "Bestows the character, rank and lasting results this planet stands for"});
        }
    }

    // 4) Raja Yoga：角宫主与三合宫主互置角/三合，或落在对方宫位。
    for (int kendraHouse : {1, 4, 7, 10}) {
        const Planet kLord = kSignLords[(asc + kendraHouse - 1) % 12];
        for (int trikonaHouse : {5, 9}) {
            const Planet tLord = kSignLords[(asc + trikonaHouse - 1) % 12];
            if (kLord == tLord) continue;
            const int ks = sign(kLord), ts = sign(tLord);
            if (ks < 0 || ts < 0) continue;
            const int kFromAsc = houseOfSign(ks, asc);
            const int tFromAsc = houseOfSign(ts, asc);
            const bool kInTrikona = isTrikona(kFromAsc);
            const bool tInKendra = isKendra(tFromAsc);
            const bool exchange =
                houseOfSign(ks, ts) == 1 && houseOfSign(ts, ks) == 1;
            if (kInTrikona || tInKendra || exchange) {
                const char* relationCn = exchange ? "互换" : (kInTrikona ? "角主入三合" : "三合主入角");
                const char* relationEn = exchange ? "in mutual exchange"
                                                  : (kInTrikona ? "the kendra lord placed in a trikona"
                                                                : "the trikona lord placed in a kendra");
                report.entries.push_back({
                    "王瑜伽", "Raja Yoga",
                    std::string(planetName(kLord)) + "（第" + std::to_string(kendraHouse) +
                        "宫主）与" + planetName(tLord) + "（第" +
                        std::to_string(trikonaHouse) + "宫主）形成" + relationCn,
                    "主职位、权力与资源调度能力",
                    planetNameEn(kLord) + " (lord of house " + std::to_string(kendraHouse) +
                        ") and " + planetNameEn(tLord) + " (lord of house " +
                        std::to_string(trikonaHouse) + ") are " + relationEn,
                    "Gives position, authority and command of resources"});
            }
        }
    }

    // 5) Dhana Yoga：第二与第十一宫主互相关系（同宫、对角或互换）。
    const Planet p2 = kSignLords[(asc + 1) % 12];
    const Planet p11 = kSignLords[(asc + 10) % 12];
    if (p2 != p11) {
        const int s2 = sign(p2), s11 = sign(p11);
        if (s2 >= 0 && s11 >= 0) {
            const int h2 = houseOfSign(s2, asc), h11 = houseOfSign(s11, asc);
            const bool relation = s2 == s11 || h2 == 11 || h11 == 2 ||
                                  houseOfSign(s2, s11) == houseOfSign(asc, s11) ||
                                  houseOfSign(s11, s2) == houseOfSign(asc, s2);
            if (relation) {
                report.entries.push_back({
                    "财富瑜伽", "Dhana Yoga",
                    std::string("第2宫主") + planetName(p2) + "与第11宫主" + planetName(p11) +
                        "建立联系",
                    "主收入渠道稳定、积累能力增强",
                    "Lord of the 2nd (" + planetNameEn(p2) + ") and lord of the 11th (" +
                        planetNameEn(p11) + ") are connected",
                    "Stabilizes income streams and strengthens accumulation"});
            }
        }
    }

    // 6) Neecha Bhanga：落陷行星的宫主星落角宫，构成解除。
    for (const auto& item : signOf) {
        const Planet planet = item.first;
        const int s = item.second;
        if (debilitation(planet) != s) continue;
        const Planet dispositor = kSignLords[s];
        const int ds = sign(dispositor);
        if (ds >= 0 && isKendra(houseOfSign(ds, asc))) {
            report.entries.push_back({
                "落陷解除瑜伽", "Neecha Bhanga Yoga",
                planetName(planet) + "落陷于第" + std::to_string(houseOfSign(s, asc)) +
                    "宫，其宫主" + planetName(dispositor) + "居角宫",
                "削弱落陷的不利，仍以本命整体力量为准",
                planetNameEn(planet) + " is debilitated in house " +
                    std::to_string(houseOfSign(s, asc)) + "; its dispositor " +
                    planetNameEn(dispositor) + " is in a kendra",
                "Mitigates the debilitation; the final reading still follows the "
                "overall strength of the chart"});
        }
    }

    // 7) Sannyasi Yoga：四颗及以上行星（含罗睺计都）聚于一宫。
    std::map<int, int> occupancy;
    for (const auto& item : signOf) ++occupancy[item.second];
    for (const auto& item : occupancy) {
        if (item.second < 4) continue;
        report.entries.push_back({
            "苦行瑜伽", "Sannyasi Yoga",
            "第" + std::to_string(houseOfSign(item.first, asc)) + "宫聚集 " +
                std::to_string(item.second) + " 颗行星",
            "主专注、牺牲与精神力量；也要看该宫吉凶",
            std::to_string(item.second) + " planets gathered in house " +
                std::to_string(houseOfSign(item.first, asc)),
            "Gives focus, sacrifice and spiritual strength; also weigh how "
            "favourable that house is"});
        break;
    }

    std::sort(report.entries.begin(), report.entries.end(),
              [](const YogaEntry& a, const YogaEntry& b) { return a.name < b.name; });
    return report;
}

}  // namespace jyotish
