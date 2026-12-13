#include "core/ZoneOffsets.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace jyotish {

namespace {

std::vector<std::string> splitComma(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    std::istringstream stream(line);
    while (std::getline(stream, current, ',')) fields.push_back(current);
    return fields;
}

// 表头 "1990-7" -> 1990
int headerYear(const std::string& header) {
    const std::size_t dash = header.find('-');
    if (dash == std::string::npos) return 0;
    return std::atoi(header.substr(0, dash).c_str());
}

}  // namespace

ZoneOffsets& ZoneOffsets::instance() {
    static ZoneOffsets table;
    return table;
}

bool ZoneOffsets::load(const std::string& csvPath) {
    std::ifstream stream(csvPath, std::ios::binary);
    if (!stream) return false;

    std::vector<int> anchors;
    std::vector<Entry> entries;
    std::string line;
    bool firstLine = true;
    bool headerSeen = false;

    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (firstLine) {
            firstLine = false;
            if (line.size() >= 3 && static_cast<unsigned char>(line[0]) == 0xEF &&
                static_cast<unsigned char>(line[1]) == 0xBB &&
                static_cast<unsigned char>(line[2]) == 0xBF) {
                line.erase(0, 3);
            }
        }
        if (line.empty() || line[0] == '#') continue;

        const std::vector<std::string> fields = splitComma(line);
        if (!headerSeen) {
            headerSeen = true;
            if (fields.size() > 1 && fields[0] == "zone") {
                for (std::size_t i = 1; i < fields.size(); ++i) {
                    const int year = headerYear(fields[i]);
                    if (year > 0 && (anchors.empty() || anchors.back() != year)) {
                        anchors.push_back(year);
                    }
                }
                continue;
            }
        }
        if (fields.size() < 2) continue;

        Entry entry;
        entry.zone = fields[0];
        entry.minutes.reserve(fields.size() - 1);
        for (std::size_t i = 1; i < fields.size(); ++i) {
            entry.minutes.push_back(std::atoi(fields[i].c_str()));
        }
        entries.push_back(std::move(entry));
    }

    if (anchors.empty() || entries.empty()) return false;
    if (!std::is_sorted(anchors.begin(), anchors.end())) {
        std::sort(anchors.begin(), anchors.end());
    }
    anchors_ = std::move(anchors);
    entries_ = std::move(entries);
    loaded_ = true;
    return true;
}

const ZoneOffsets::Entry* ZoneOffsets::find(const std::string& zone) const {
    for (const auto& entry : entries_) {
        if (entry.zone == zone) return &entry;
    }
    return nullptr;
}

int ZoneOffsets::anchorIndexFor(int year) const {
    if (anchors_.empty()) return -1;
    int index = 0;
    for (std::size_t i = 0; i < anchors_.size(); ++i) {
        if (anchors_[i] <= year) index = static_cast<int>(i);
    }
    return index;
}

bool ZoneOffsets::offsetHours(const std::string& zone, int year, int month, double& hours,
                              bool* daylightActive) const {
    const Entry* entry = find(zone);
    if (entry == nullptr || anchors_.empty()) return false;

    const int anchor = anchorIndexFor(year);
    if (anchor < 0) return false;
    const int column = anchor * 12 + std::min(std::max(month, 1), 12) - 1;
    if (column < 0 || static_cast<std::size_t>(column) >= entry->minutes.size()) return false;

    const int minutes = entry->minutes[static_cast<std::size_t>(column)];
    hours = minutes / 60.0;

    if (daylightActive != nullptr) {
        // 与该锚点年内的最小值（标准时）比较，多出来的部分即为夏令时。
        const std::size_t base = static_cast<std::size_t>(anchor) * 12;
        int low = minutes;
        for (std::size_t i = base; i < base + 12 && i < entry->minutes.size(); ++i) {
            low = std::min(low, entry->minutes[i]);
        }
        *daylightActive = minutes > low;
    }
    return true;
}

}  // namespace jyotish
