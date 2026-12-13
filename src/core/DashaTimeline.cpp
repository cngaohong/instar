#include "core/DashaTimeline.h"

#include <array>
#include <cmath>

#include "core/Nakshatra.h"

namespace jyotish {

namespace {

const std::array<Planet, 9> kSequence = {
    Planet::Ketu, Planet::Venus, Planet::Sun, Planet::Moon, Planet::Mars,
    Planet::Rahu, Planet::Jupiter, Planet::Saturn, Planet::Mercury
};

const std::array<int, 9> kYears = {7, 20, 6, 10, 7, 18, 16, 19, 17};

// 把 parent 切成 9 个小运（或把一个小运切成 9 个中运），并继续向下展开。
void subdivide(DashaNode& parent, int maxDepth) {
    if (parent.level >= maxDepth) return;

    const int parentIndex = DashaTimeline::sequenceIndex(parent.lord);
    const double spanDays = parent.lengthDays();
    double cursor = parent.startJulianDay;

    parent.children.clear();
    parent.children.reserve(9);
    for (int step = 0; step < 9; ++step) {
        const int innerIndex = (parentIndex + step) % 9;
        // 子周期长度 = 父周期全长 × 子主星年数 / 120。
        const double days = spanDays * kYears[innerIndex] / 120.0;
        DashaNode child;
        child.lord = kSequence[innerIndex];
        child.startJulianDay = cursor;
        child.endJulianDay = cursor + days;
        child.level = parent.level + 1;
        cursor += days;
        parent.children.push_back(std::move(child));
    }
    // 消除浮点累加误差，让最后一个子周期严丝合缝地收在父周期终点。
    parent.children.back().endJulianDay = parent.endJulianDay;

    for (auto& child : parent.children) subdivide(child, maxDepth);
}

DashaNode makeNode(Planet lord, double startJulianDay, double days, int level) {
    DashaNode node;
    node.lord = lord;
    node.startJulianDay = startJulianDay;
    node.endJulianDay = startJulianDay + days;
    node.level = level;
    return node;
}

const DashaNode* findContaining(const std::vector<DashaNode>& nodes, double julianDay) {
    if (nodes.empty()) return nullptr;
    for (const auto& node : nodes) {
        if (node.contains(julianDay)) return &node;
    }
    // 落在覆盖范围之外时退到最近的一端，保证界面始终有高亮项。
    if (julianDay < nodes.front().startJulianDay) return &nodes.front();
    return &nodes.back();
}

}  // namespace

double DashaTimeline::lordYears(Planet lord) {
    return static_cast<double>(kYears[sequenceIndex(lord)]);
}

int DashaTimeline::sequenceIndex(Planet lord) {
    for (int i = 0; i < 9; ++i) {
        if (kSequence[i] == lord) return i;
    }
    return 0;
}

std::string DashaTimeline::shortLabel(Planet lord) {
    switch (lord) {
        case Planet::Sun: return "日";
        case Planet::Moon: return "月";
        case Planet::Mercury: return "水";
        case Planet::Venus: return "金";
        case Planet::Mars: return "火";
        case Planet::Jupiter: return "木";
        case Planet::Saturn: return "土";
        case Planet::Rahu: return "罗";
        case Planet::Ketu: return "计";
        default: return "?";
    }
}

DashaTimelineReport DashaTimeline::build(double moonSiderealLongitude,
                                         double birthJulianDayUT,
                                         double referenceJulianDay,
                                         int depth) {
    if (depth < 1) depth = 1;
    if (depth > kMaxDepth) depth = kMaxDepth;

    DashaTimelineReport report;
    report.birthJulianDay = birthJulianDayUT;
    report.referenceJulianDay = referenceJulianDay;

    const int nakshatra = Nakshatra::indexOf(moonSiderealLongitude);
    const double fraction = Nakshatra::fractionOf(moonSiderealLongitude);
    const int startingIndex = nakshatra % 9;

    const double fullYears = static_cast<double>(kYears[startingIndex]);
    const double balanceYears = fullYears * (1.0 - fraction);
    const double elapsedYears = fullYears - balanceYears;

    report.moonNakshatra = nakshatra;
    report.moonPada = Nakshatra::padaOf(moonSiderealLongitude);
    report.birthLord = kSequence[startingIndex];
    report.balanceYears = balanceYears;
    report.elapsedYears = elapsedYears;
    report.anchorJulianDay = birthJulianDayUT - elapsedYears * kJulianYear;

    // 自真实起点铺排：至少铺满一周 120 年，参考时刻若更靠后则继续延长。
    double cursor = report.anchorJulianDay;
    int lordIndex = startingIndex;
    for (int guard = 0; guard < 54; ++guard) {
        const double days = static_cast<double>(kYears[lordIndex]) * kJulianYear;
        report.mahadashas.push_back(makeNode(kSequence[lordIndex], cursor, days, 1));
        cursor += days;
        lordIndex = (lordIndex + 1) % 9;
        if (static_cast<int>(report.mahadashas.size()) >= 9 && cursor > referenceJulianDay) break;
    }

    if (depth > 1) {
        for (auto& maha : report.mahadashas) subdivide(maha, depth);
    }

    // 定位参考时刻的三层周期。
    const DashaNode* node = findContaining(report.mahadashas, referenceJulianDay);
    while (node != nullptr) {
        DashaNode snapshot = *node;
        snapshot.children.clear();
        report.currentPath.push_back(std::move(snapshot));
        if (node->children.empty()) break;
        node = findContaining(node->children, referenceJulianDay);
    }

    return report;
}

}  // namespace jyotish
