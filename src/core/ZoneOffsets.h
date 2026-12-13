#pragma once

#include <string>
#include <vector>

namespace jyotish {

// 离线时区偏移表：IANA 时区 -> 若干「锚点年份」内每月中旬的 UTC 偏移（分钟）。
//
// GUI 走 Qt 的 QTimeZone（精确到天，含历史规则）；CLI 不便引入 Qt，
// 用这张由 zoneinfo 预生成的小表代替：取「不晚于出生年份的最近锚点」，
// 再按月份取偏移。对 1990 年中国夏令时、印度 +5:30、尼泊尔 +5:45 都能对上。
//
// data/zone_offsets.csv 格式：
//   zone,1970-1,...,1970-12,1990-1,...,2024-12
class ZoneOffsets {
public:
    static ZoneOffsets& instance();

    bool load(const std::string& csvPath);
    bool loaded() const { return loaded_; }
    std::size_t size() const { return entries_.size(); }
    const std::vector<int>& anchors() const { return anchors_; }

    // 命中时写入 UTC 偏移小时数（可为 0.5 的倍数）；
    // daylightActive 表示该月是否处于夏令时（比该年最小值多出的小时数）。
    bool offsetHours(const std::string& zone, int year, int month, double& hours,
                     bool* daylightActive = nullptr) const;

private:
    ZoneOffsets() = default;

    struct Entry {
        std::string zone;
        std::vector<int> minutes;  // 与 anchors_ × 12 对齐
    };

    const Entry* find(const std::string& zone) const;
    int anchorIndexFor(int year) const;

    std::vector<Entry> entries_;
    std::vector<int> anchors_;
    bool loaded_ = false;
};

}  // namespace jyotish
