#include "core/PlaceDatabase.h"

#include "core/Pinyin.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace jyotish {

namespace {

std::string lowerCopy(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

// 支持双引号包裹与转义引号的 CSV 行拆分。
std::vector<std::string> splitCsvLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool inQuotes = false;
    for (std::size_t i = 0; i < line.size(); ++i) {
        const char c = line[i];
        if (inQuotes) {
            if (c == '"') {
                if (i + 1 < line.size() && line[i + 1] == '"') {
                    current.push_back('"');
                    ++i;
                } else {
                    inQuotes = false;
                }
            } else {
                current.push_back(c);
            }
        } else if (c == '"') {
            inQuotes = true;
        } else if (c == ',') {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    fields.push_back(current);
    return fields;
}

bool startsWith(const std::string& text, std::size_t offset, const std::string& needle) {
    if (needle.empty() || offset >= text.size()) return false;
    if (text.size() - offset < needle.size()) return false;
    return text.compare(offset, needle.size(), needle) == 0;
}

// 命中质量：0 完全同名、1 前缀、2 地名包含、3 仅国家/行政区命中、-1 没命中。
// entry.key 布局：ascii \x1f city \x1f country \x1f admin（均为小写）。
int matchScore(const PlaceEntry& entry, const std::string& needle) {
    if (needle.empty()) return -1;
    const std::string& key = entry.key;
    const std::size_t cityOffset = entry.ascii.size() + 1;
    const std::size_t placeOffset = cityOffset + entry.city.size() + 1;

    const bool nameExact =
        (needle.size() == entry.ascii.size() && key.compare(0, needle.size(), needle) == 0) ||
        (needle.size() == entry.city.size() &&
         key.compare(cityOffset, needle.size(), needle) == 0);
    if (nameExact) return 0;
    if (startsWith(key, 0, needle) || startsWith(key, cityOffset, needle)) return 1;
    const std::size_t position = key.find(needle);
    if (position == std::string::npos) return -1;
    // 命中国家/行政区（而不是地名本身）时排到最后。
    return position < placeOffset ? 2 : 3;
}

// 输入的上级地名（省/市/县）是否都出现在条目的行政区与地名里。
bool matchesAdminHints(const PlaceEntry& entry, const std::vector<std::string>& hints) {
    if (hints.empty()) return false;
    const std::string admin = lowerCopy(entry.admin);
    const std::string city = lowerCopy(entry.city);
    for (const std::string& hint : hints) {
        const std::string needle = lowerCopy(hint);
        if (needle.empty()) continue;
        if (admin.find(needle) == std::string::npos && city.find(needle) == std::string::npos) {
            return false;
        }
    }
    return true;
}

}  // namespace

std::string PlaceEntry::displayName() const {
    std::string name = city;
    if (!country.empty()) name += " · " + country;
    if (!admin.empty()) name += "（" + admin + "）";
    return name;
}

// 常见国家/地区中文名 → 英文名（地名库 country 列）。
const char* countryNameEnglish(const std::string& country) {
    static const struct { const char* zh; const char* en; } kCountries[] = {
        {"中国", "China"}, {"美国", "United States"}, {"印度", "India"},
        {"巴西", "Brazil"}, {"德国", "Germany"}, {"俄罗斯", "Russia"},
        {"意大利", "Italy"}, {"法国", "France"}, {"英国", "United Kingdom"},
        {"墨西哥", "Mexico"}, {"日本", "Japan"}, {"澳大利亚", "Australia"},
        {"西班牙", "Spain"}, {"菲律宾", "Philippines"}, {"加拿大", "Canada"},
        {"乌克兰", "Ukraine"}, {"伊朗", "Iran"}, {"土耳其", "Turkey"},
        {"科特迪瓦", "Cote d'Ivoire"}, {"罗马尼亚", "Romania"},
        {"印度尼西亚", "Indonesia"}, {"越南", "Vietnam"}, {"泰国", "Thailand"},
        {"韩国", "South Korea"}, {"朝鲜", "North Korea"}, {"蒙古", "Mongolia"},
        {"巴基斯坦", "Pakistan"}, {"孟加拉国", "Bangladesh"}, {"尼泊尔", "Nepal"},
        {"斯里兰卡", "Sri Lanka"}, {"缅甸", "Myanmar"}, {"马来西亚", "Malaysia"},
        {"新加坡", "Singapore"}, {"新西兰", "New Zealand"}, {"南非", "South Africa"},
        {"埃及", "Egypt"}, {"尼日利亚", "Nigeria"}, {"肯尼亚", "Kenya"},
        {"阿根廷", "Argentina"}, {"智利", "Chile"}, {"哥伦比亚", "Colombia"},
        {"秘鲁", "Peru"}, {"委内瑞拉", "Venezuela"}, {"荷兰", "Netherlands"},
        {"比利时", "Belgium"}, {"瑞士", "Switzerland"}, {"奥地利", "Austria"},
        {"瑞典", "Sweden"}, {"挪威", "Norway"}, {"丹麦", "Denmark"},
        {"芬兰", "Finland"}, {"波兰", "Poland"}, {"葡萄牙", "Portugal"},
        {"希腊", "Greece"}, {"捷克", "Czechia"}, {"匈牙利", "Hungary"},
        {"爱尔兰", "Ireland"}, {"以色列", "Israel"}, {"沙特阿拉伯", "Saudi Arabia"},
        {"阿联酋", "United Arab Emirates"}, {"卡塔尔", "Qatar"}, {"伊拉克", "Iraq"},
        {"叙利亚", "Syria"}, {"约旦", "Jordan"}, {"黎巴嫩", "Lebanon"},
        {"哈萨克斯坦", "Kazakhstan"}, {"乌兹别克斯坦", "Uzbekistan"},
        {"格鲁吉亚", "Georgia"}, {"亚美尼亚", "Armenia"}, {"阿塞拜疆", "Azerbaijan"},
        {"中国香港", "Hong Kong, China"}, {"中国澳门", "Macao, China"},
        {"中国台湾", "Taiwan, China"},
    };
    for (const auto& item : kCountries) {
        if (country == item.zh) return item.en;
    }
    return nullptr;
}

// 拼音首字母大写：lahazhen → Lahazhen。
static std::string capitalizePinyin(std::string text) {
    if (!text.empty() && text[0] >= 'a' && text[0] <= 'z') text[0] -= ('a' - 'A');
    return text;
}

std::string PlaceEntry::displayNameEnglish() const {
    std::string name = capitalizePinyin(ascii.empty() ? toPinyin(city) : ascii);
    if (!country.empty()) {
        const char* en = countryNameEnglish(country);
        name += " · " + (en ? std::string(en) : capitalizePinyin(toPinyin(country)));
    }
    if (!admin.empty()) name += " (" + capitalizePinyin(toPinyin(admin)) + ")";
    return name;
}

PlaceDatabase& PlaceDatabase::instance() {
    static PlaceDatabase database;
    return database;
}

bool PlaceDatabase::load(const std::string& csvPath) {
    std::ifstream stream(csvPath, std::ios::binary);
    if (!stream) return false;

    std::vector<PlaceEntry> loaded;
    std::string line;
    bool firstContentLine = true;
    bool firstLine = true;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (firstLine) {
            firstLine = false;
            // 去掉 Excel / 记事本写入的 UTF-8 BOM。
            if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        if (line.empty() || line[0] == '#') continue;

        const std::vector<std::string> fields = splitCsvLine(line);
        if (firstContentLine) {
            firstContentLine = false;
            // 表头以非数字判定，避免把数据行当表头吞掉。
            if (!fields.empty() && fields[0].size() > 0 &&
                !std::isdigit(static_cast<unsigned char>(fields[0][0])) &&
                lowerCopy(fields[0]) == "city") {
                continue;
            }
        }
        if (fields.size() < 8) continue;

        PlaceEntry entry;
        entry.city = fields[0];
        entry.ascii = fields[1].empty() ? fields[0] : fields[1];
        entry.country = fields[2];
        entry.admin = fields[3];
        entry.timezone = fields[4];
        entry.latitude = std::atof(fields[5].c_str());
        entry.longitude = std::atof(fields[6].c_str());
        entry.population = std::atoi(fields[7].c_str());
        if (fields.size() >= 9) entry.tier = std::atoi(fields[8].c_str());
        entry.key = lowerCopy(entry.ascii) + '\x1f' + lowerCopy(entry.city) + '\x1f' +
                    lowerCopy(entry.country) + '\x1f' + lowerCopy(entry.admin);
        loaded.push_back(std::move(entry));
    }

    if (loaded.empty()) return false;
    entries_ = std::move(loaded);
    loaded_ = true;
    path_ = csvPath;
    return true;
}

std::vector<const PlaceEntry*> PlaceDatabase::search(const std::string& query,
                                                     std::size_t limit) const {
    std::vector<const PlaceEntry*> result;
    const std::string needle = lowerCopy(query);
    if (needle.empty()) {
        // 空查询返回人口最多的一批，方便下拉框初始填充。
        std::vector<const PlaceEntry*> all;
        all.reserve(entries_.size());
        for (const auto& entry : entries_) all.push_back(&entry);
        const std::size_t keep = std::min(limit, all.size());
        std::partial_sort(all.begin(), all.begin() + keep, all.end(),
                          [](const PlaceEntry* a, const PlaceEntry* b) {
                              return a->population > b->population;
                          });
        all.resize(keep);
        return all;
    }

    const PlaceQuery parsed = parsePlaceQuery(query);
    const std::string nameNeedle = lowerCopy(parsed.name);

    struct Scored {
        std::size_t index;
        int score;
        int tier;
        int population;
        bool pinyinOnly;
    };
    std::vector<Scored> scored;
    scored.reserve(256);

    // 排序分：字面命中 0/2/4/6（完全同名/前缀/包含/仅行政区），拼音命中各加 1。
    // 这样「拼音完全同名」排在「字面前缀」之前——用户打「拉哈」要的是拉哈镇，
    // 而不是「拉哈布拉」这种只是以这两个字开头的地方。
    const bool usePinyin = parsed.hasChinese && !parsed.namePinyin.empty();
    for (std::size_t index = 0; index < entries_.size(); ++index) {
        const PlaceEntry& entry = entries_[index];
        int best = -1;
        int bestLiteral = -1;
        auto relax = [&](const std::string& text, bool pinyin, int& target) {
            if (text.empty()) return;
            const int score = matchScore(entry, text);
            if (score < 0) return;
            const int adjusted = score * 2 + (pinyin ? 1 : 0);
            if (target < 0 || adjusted < target) target = adjusted;
        };
        relax(needle, false, bestLiteral);
        if (nameNeedle != needle) relax(nameNeedle, false, bestLiteral);
        best = bestLiteral;
        if (usePinyin) relax(parsed.namePinyin, true, best);
        if (best < 0) continue;

        // 上级地名吻合（「黑龙江省讷河市…」）时提一档。
        if (best > 0 && matchesAdminHints(entry, parsed.adminHints)) --best;
        scored.push_back({index, best, entry.tier, entry.population, bestLiteral < 0});
    }

    // 字面已经命中完全同名的地方时，拼音捎带出来的同名村落只会是噪声。
    // 注意只认「完全同名」：像「拉哈布拉」这种字面包含并不该压掉拼音命中的拉哈镇。
    bool literalStrong = false;
    for (const Scored& item : scored) {
        if (!item.pinyinOnly && item.score == 0) {
            literalStrong = true;
            break;
        }
    }
    if (literalStrong) {
        scored.erase(std::remove_if(scored.begin(), scored.end(),
                                    [](const Scored& item) { return item.pinyinOnly; }),
                     scored.end());
    }

    const std::size_t keep = std::min(limit, scored.size());
    std::partial_sort(scored.begin(), scored.begin() + keep, scored.end(),
                      [](const Scored& a, const Scored& b) {
                          if (a.score != b.score) return a.score < b.score;
                          // 同分时只有罗马字写法的聚落排在有中文名的条目之后。
                          const bool weakA = a.tier >= 2;
                          const bool weakB = b.tier >= 2;
                          if (weakA != weakB) return !weakA;
                          return a.population > b.population;
                      });
    scored.resize(keep);
    result.reserve(scored.size());
    for (const Scored& item : scored) result.push_back(&entries_[item.index]);
    return result;
}

const PlaceEntry* PlaceDatabase::exact(const std::string& name) const {
    const std::string needle = lowerCopy(name);
    for (const auto& entry : entries_) {
        if (lowerCopy(entry.city) == needle || lowerCopy(entry.ascii) == needle ||
            lowerCopy(entry.displayName()) == needle) {
            return &entry;
        }
    }
    return nullptr;
}

}  // namespace jyotish
