#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include "core/DataPath.h"
#include "core/PlaceDatabase.h"
#include "core/ZoneOffsets.h"

using namespace jyotish;

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "place_smoke FAILED: " << message << "\n";
        std::abort();
    }
}

void checkNear(double actual, double expected, double tolerance, const std::string& message) {
    if (std::fabs(actual - expected) > tolerance) {
        std::cerr << "place_smoke FAILED: " << message << " (expected " << expected
                  << ", got " << actual << ")\n";
        std::abort();
    }
}

const PlaceEntry* first(const std::vector<const PlaceEntry*>& results, const std::string& city) {
    for (const auto* entry : results) {
        if (entry->city == city) return entry;
    }
    return results.empty() ? nullptr : results.front();
}

}  // namespace

int main(int argc, char** argv) {
    const std::string dataDir = defaultDataDirectory(argc > 0 ? argv[0] : "");
    check(!dataDir.empty(), "data directory with cities.csv found next to the executable");

    PlaceDatabase& database = PlaceDatabase::instance();
    check(database.load(dataDir + "/cities.csv"), "cities.csv loads");
    check(database.size() >= 400, "at least 400 places loaded");
    std::cout << "loaded " << database.size() << " places from " << database.path() << "\n";

    // 数据完整性
    std::size_t chinaCount = 0;
    for (const auto& entry : database.search("", 100000)) {
        check(!entry->timezone.empty(), "every place has a timezone: " + entry->city);
        check(entry->latitude >= -90.0 && entry->latitude <= 90.0,
              "latitude in range: " + entry->city);
        check(entry->longitude >= -180.0 && entry->longitude <= 180.0,
              "longitude in range: " + entry->city);
        check(entry->city.find(',') == std::string::npos, "city name without comma: " + entry->city);
        if (entry->country == "中国") ++chinaCount;
    }
    check(chinaCount >= 80, "China is well covered");

    // 英文名检索
    const auto beijing = database.search("Beijing", 5);
    check(!beijing.empty(), "Beijing found");
    check(beijing.front()->city == "北京", "Beijing resolves to 北京");
    checkNear(beijing.front()->latitude, 39.9075, 0.01, "Beijing latitude");
    checkNear(beijing.front()->longitude, 116.3972, 0.01, "Beijing longitude");
    check(beijing.front()->timezone == "Asia/Shanghai", "Beijing timezone");

    // 中文名检索
    const auto beijingCn = database.search("北京", 5);
    check(!beijingCn.empty() && beijingCn.front()->city == "北京", "Chinese name searches too");

    // 坐标准确性：旧库手工录入的南宁经度偏了 3 分钟（约 5.5 公里）。
    const auto nanning = database.search("南宁", 5);
    check(!nanning.empty() && nanning.front()->city == "南宁", "Nanning found");
    checkNear(nanning.front()->latitude, 22.8167, 0.01, "Nanning latitude");
    checkNear(nanning.front()->longitude, 108.3167, 0.01, "Nanning longitude");

    // 乡镇级检索：讷河市拉哈镇（GeoNames 只有罗马字 Laha，靠拼音命中）。
    const auto laha = database.search("拉哈", 5);
    check(!laha.empty(), "Laha found through pinyin");
    check(laha.front()->city == "Laha", "Laha keeps its romanised name");
    check(laha.front()->admin.find("讷河") != std::string::npos, "Laha sits in Nehe");
    checkNear(laha.front()->latitude, 48.20, 0.05, "Laha latitude");
    checkNear(laha.front()->longitude, 124.583, 0.05, "Laha longitude");

    // 输入整段地址也能定位到乡镇。
    const auto address = database.search("黑龙江省讷河市拉哈镇", 5);
    check(!address.empty() && address.front()->city == "Laha", "full address resolves");

    // 拼音输入同样可用。
    const auto lahaPinyin = database.search("laha", 5);
    check(!lahaPinyin.empty() && lahaPinyin.front()->city == "Laha", "pinyin input resolves");

    // 县城与乡镇都在库里。
    const auto nehe = database.search("讷河", 5);
    check(!nehe.empty() && nehe.front()->city == "讷河", "Nehe county found");
    check(nehe.front()->admin.find("齐齐哈尔") != std::string::npos, "Nehe under Qiqihar");

    // 前缀优先：输入 "Bei" 应该先给出北京这类以 Bei 开头的城市
    const auto prefix = database.search("Bei", 5);
    check(!prefix.empty(), "prefix search works");
    check(prefix.front()->city == "北京", "prefix match ranks first");

    const auto tokyo = database.search("Tokyo", 5);
    check(!tokyo.empty() && tokyo.front()->timezone == "Asia/Tokyo", "Tokyo timezone");

    const auto newYork = database.search("New York", 5);
    check(!newYork.empty(), "New York found");
    check(newYork.front()->timezone == "America/New_York", "New York timezone");
    check(newYork.front()->country == "美国", "New York country");

    const auto sydney = database.search("Sydney", 5);
    check(!sydney.empty() && sydney.front()->timezone == "Australia/Sydney", "Sydney timezone");

    const auto london = database.search("London", 5);
    check(!london.empty() && london.front()->timezone == "Europe/London", "London timezone");

    const auto vladivostok = database.search("Vladivostok", 5);
    check(!vladivostok.empty() && vladivostok.front()->timezone == "Asia/Vladivostok",
          "multi-zone country keeps the right zone");

    // 国家检索：输入国家名可列出该国城市
    const auto china = database.search("中国", 10);
    check(!china.empty(), "country name search works");
    bool anyChinese = false;
    for (const auto* entry : china) {
        if (entry->country == "中国") anyChinese = true;
    }
    check(anyChinese, "country search returns matching cities");

    // 空查询按人口排序，前几名应是超大城市
    const auto top = database.search("", 5);
    check(top.size() == 5, "empty query returns the requested number of rows");
    check(top.front()->population >= top.back()->population, "empty query sorted by population");

    // 精确匹配与未命中
    check(database.exact("北京") != nullptr, "exact match by Chinese name");
    check(database.exact("Beijing") != nullptr, "exact match by ASCII name");
    check(database.exact("Qzxvnotaplace") == nullptr, "unknown place has no exact match");
    check(database.search("zzzzzz").empty(), "nonsense query returns nothing");

    // 展示名
    const PlaceEntry* beijingEntry = database.exact("北京");
    check(beijingEntry != nullptr, "beijing entry");
    check(beijingEntry->displayName().find("中国") != std::string::npos, "display name contains country");

    std::cout << "place_smoke OK (" << database.size() << " places, " << chinaCount
              << " in China, timezone strings intact)\n";

    // 时区偏移表：地名 -> IANA -> 出生年的 UTC 偏移（含夏令时）。
    ZoneOffsets& offsets = ZoneOffsets::instance();
    check(offsets.load(dataDir + "/zone_offsets.csv"), "zone_offsets.csv loads");
    check(offsets.size() == 200, "200 timezones in the offset table");

    double hours = 0.0;
    bool daylight = false;
    check(offsets.offsetHours("Asia/Kolkata", 1990, 1, hours, &daylight), "Kolkata known");
    checkNear(hours, 5.5, 1e-9, "India keeps the half-hour offset");
    check(!daylight, "India has no daylight saving");

    check(offsets.offsetHours("Asia/Shanghai", 1990, 1, hours, &daylight), "Shanghai known");
    checkNear(hours, 8.0, 1e-9, "Shanghai standard time");
    check(!daylight, "Shanghai January is standard time");
    check(offsets.offsetHours("Asia/Shanghai", 1990, 7, hours, &daylight), "Shanghai July known");
    checkNear(hours, 9.0, 1e-9, "China 1990 summer time was UTC+9");
    check(daylight, "China 1990 summer time flagged");

    check(offsets.offsetHours("America/New_York", 2024, 7, hours, &daylight), "New York known");
    checkNear(hours, -4.0, 1e-9, "New York July is EDT");
    check(daylight, "New York July flagged as daylight time");

    check(offsets.offsetHours("Asia/Kathmandu", 2024, 6, hours, nullptr), "Kathmandu known");
    checkNear(hours, 5.75, 1e-9, "Nepal is UTC+5:45");

    check(!offsets.offsetHours("Mars/Olympus", 2024, 6, hours, nullptr), "unknown zone rejected");

    std::cout << "zone_offsets OK (" << offsets.size() << " zones, anchors "
              << offsets.anchors().size() << ")\n";
    return 0;
}
