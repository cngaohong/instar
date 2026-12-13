#include "JaiminiCalculator.h"

#include <algorithm>
#include <cmath>

namespace jyotish {
namespace {

struct Role {
    const char* zh;
    const char* sa;
};

const Role kRoles[] = {
    {"自性 Karaka（Atmakaraka）", "Atmakaraka"},
    {"事业 Karaka（Amatyaraka）", "Amatyaraka"},
    {"子女 Karaka（Putrakaraka）", "Putrakaraka"},
    {"修行 Karaka（Naishtikaraka）", "Naishtikaraka"},
    {"婚姻 Karaka（Darakaraka）", "Darakaraka"},
    {"父亲 Karaka（Pitrukaraka）", "Pitrukaraka"},
    {"母亲 Karaka（Matrukaraka）", "Matrukaraka"},
    {"排放 Karaka（Spotikaraka）", "Spotikaraka"},
};

std::string planetLabel(Planet planet) {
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
}

std::string planetLabelEn(Planet planet) {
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

// 动宫 4/7/10、定宫 5/8/11、双宫 3/6/9（从该星座顺数）。
std::vector<int> aspectSigns(int sign) {
    std::vector<int> offsets;
    switch (sign % 3) {
        case 0: offsets = {4, 7, 10}; break;  // 动宫：白羊/巨蟹/天秤/摩羯
        case 1: offsets = {5, 8, 11}; break;  // 定宫：金牛/狮子/天蝎/水瓶
        default: offsets = {3, 6, 9}; break;  // 双宫：双子/处女/射手/双鱼
    }
    std::vector<int> result;
    for (int offset : offsets) result.push_back((sign + offset - 1) % 12);
    return result;
}

int houseOf(int fromSign, int sign) { return ((sign - fromSign) % 12 + 12) % 12 + 1; }
bool isKendra(int house) { return house == 1 || house == 4 || house == 7 || house == 10; }

}  // namespace

JaiminiReport JaiminiCalculator::compute(const NatalChart& chart) {
    JaiminiReport report;

    struct Item {
        Planet planet;
        double longitude;
        int sign;
        double degrees;
    };
    std::vector<Item> items;
    for (const auto& position : chart.planets) {
        if (position.planet == Planet::Ascendant) continue;
        // Jaimini 以恒星黄经定 karaka 顺序；罗睺计都逆行只影响运动，不改变排序规则。
        items.push_back({position.planet, position.siderealLongitude,
                         position.sign, position.degreesInSign});
    }
    std::sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
        if (std::fabs(a.longitude - b.longitude) < 1e-9) return a.planet < b.planet;
        return a.longitude > b.longitude;
    });

    const std::size_t count = std::min<std::size_t>(items.size(), 8);
    for (std::size_t i = 0; i < count; ++i) {
        const Role& role = kRoles[std::min(i, std::size_t(7))];
        report.karakas.push_back({items[i].planet, role.zh, role.sa,
                                  items[i].sign, items[i].degrees});
    }

    for (const auto& item : items) {
        report.aspects.push_back({item.planet, item.sign, aspectSigns(item.sign)});
    }

    if (items.size() >= 2) {
        const Planet atma = items[0].planet;
        const Planet amatya = items[1].planet;
        const int asc = static_cast<int>(std::floor(chart.ascendantSidereal / 30.0)) % 12;
        const int akSign = items[0].sign;
        const int amSign = items[1].sign;

        const int amFromAk = houseOf(akSign, amSign);
        if (isKendra(amFromAk)) {
            report.yogas.push_back({
                "王臣瑜伽（Raja Yoga）", "Raja Yoga",
                "事业 Karaka " + planetLabel(amatya) + "位于自性 Karaka " +
                    planetLabel(atma) + "第 " + std::to_string(amFromAk) + " 宫（角宫）",
                "Amatyakaraka " + planetLabelEn(amatya) + " is in house " +
                    std::to_string(amFromAk) + " from the Atmakaraka " +
                    planetLabelEn(atma) + " (a kendra)"});
        }
        const int akFromAsc = houseOf(asc, akSign);
        if (isKendra(akFromAsc)) {
            report.yogas.push_back({
                "自性居角（Atmakaraka in Kendra）", "Atmakaraka in Kendra",
                "自性 Karaka " + planetLabel(atma) + "居本命第 " +
                    std::to_string(akFromAsc) + " 宫，灵魂课题显化于外在生活",
                "Atmakaraka " + planetLabelEn(atma) + " is in house " +
                    std::to_string(akFromAsc) +
                    " of the natal chart; the soul's lesson shows in outer life"});
        }
        const int akFromAmatya = houseOf(amSign, akSign);
        if (akFromAmatya == 10) {
            report.yogas.push_back({
                "事业瑜伽（Karma Yoga）", "Karmakarta Yoga",
                "自性 Karaka 位于事业 Karaka 的第 10 宫，职业与自我实现相互支撑",
                "The Atmakaraka falls in the 10th house from the Amatyakaraka; "
                "career and self-realisation support each other"});
        }
    }
    return report;
}

}  // namespace jyotish
