#pragma once

#include <string>
#include <vector>

namespace jyotish {

// 一条地名词条：城市名、国家、行政区、经纬度、IANA 时区、人口（用于排序）。
struct PlaceEntry {
    std::string city;      // 本地/英文名
    std::string ascii;     // 纯 ASCII 拼写（检索用）
    std::string country;   // 国家或地区
    std::string admin;     // 省/市/县 层级，如「黑龙江省 齐齐哈尔 讷河」
    std::string timezone;  // IANA 时区，如 Asia/Shanghai
    double latitude = 0.0;
    double longitude = 0.0;
    int population = 0;
    // 0=全球城市（cities5000） 1=中文名条目 2=只有罗马字、需拼音检索的聚落
    int tier = 1;

    // "北京 · 中国（北京市）"
    std::string displayName() const;
    // 英文显示："Beijing · China (Beijing Shi)"，城市用 ascii/拼音，国家英译。
    std::string displayNameEnglish() const;

    // load() 生成的小写检索键：ascii \x1f city \x1f country \x1f admin。
    // 放在这里是为了避免每次检索都重新转小写（乡镇级数据有十几万条）。
    std::string key;
};

// 国家/地区中文名 → 英文名；找不到返回 nullptr。供界面非中文模式显示地点。
const char* countryNameEnglish(const std::string& country);

// 离线地名库：从 data/cities.csv 读取，支持模糊检索（含汉字转拼音）。
//
// CSV 列序：city,ascii,country,admin,timezone,latitude,longitude,population[,tier]
// 首行为表头，可含 # 开头的注释行。
class PlaceDatabase {
public:
    static PlaceDatabase& instance();

    bool load(const std::string& csvPath);
    bool loaded() const { return loaded_; }
    std::string path() const { return path_; }
    std::size_t size() const { return entries_.size(); }

    // 按名称/国家/时区做包含匹配，前缀命中的排在前面，同级按人口降序。
    // 结果按命中质量排序：完全同名 → 前缀 → 包含 → 仅国家/行政区命中。
    // 中文查询对不上汉字条目时，自动转拼音再试一次（「拉哈」→ Laha）。
    // 输入整段地址（「黑龙江省讷河市拉哈镇」）时，上级地名会用于加权。
    std::vector<const PlaceEntry*> search(const std::string& query, std::size_t limit = 20) const;

    // 完全匹配（用于确认用户选中了某个真实地名）；找不到返回 nullptr。
    const PlaceEntry* exact(const std::string& name) const;

private:
    PlaceDatabase() = default;

    std::vector<PlaceEntry> entries_;
    bool loaded_ = false;
    std::string path_;
};

}  // namespace jyotish
