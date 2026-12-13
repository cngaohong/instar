#include "core/Ayanamsa.h"

#include <algorithm>
#include <cctype>

namespace jyotish {

namespace {

const std::vector<AyanamsaInfo> kTable = {
    {Ayanamsa::Lahiri, "Lahiri (Chitrapaksha)", "拉希里（Chitrapaksha）", "lahiri", 1},
    {Ayanamsa::Raman, "B.V. Raman", "拉曼（Raman）", "raman", 3},
    {Ayanamsa::Krishnamurti, "Krishnamurti (KP)", "克里希那穆提（KP）", "kp", 5},
    {Ayanamsa::FaganBradley, "Fagan-Bradley", "费根-布拉德利", "fagan", 0},
    {Ayanamsa::TrueChitra, "True Chitra", "真 Chitra", "truechitra", 27},
    {Ayanamsa::Yukteshwar, "Sri Yukteswar", "尤克泰斯瓦", "yukteshwar", 7},
    {Ayanamsa::JnBhasin, "J.N. Bhasin", "巴辛（J.N. Bhasin）", "jnbhasin", 8},
    {Ayanamsa::TruePushya, "True Pushya", "真 Pushya", "truepushya", 29},
};

std::string lower(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

std::string compact(const std::string& text) {
    std::string result;
    for (char c : text) {
        if (std::isalnum(static_cast<unsigned char>(c))) {
            result.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(c))));
        }
    }
    return result;
}

}  // namespace

const std::vector<AyanamsaInfo>& ayanamsaList() { return kTable; }

const AyanamsaInfo& ayanamsaInfo(Ayanamsa ayanamsa) {
    for (const auto& item : kTable) {
        if (item.id == ayanamsa) return item;
    }
    return kTable.front();
}

const char* ayanamsaName(Ayanamsa ayanamsa) { return ayanamsaInfo(ayanamsa).name; }

int ayanamsaSwissId(Ayanamsa ayanamsa) { return ayanamsaInfo(ayanamsa).swissId; }

bool ayanamsaFromKey(const std::string& key, Ayanamsa& out) {
    if (key.empty()) return false;
    const std::string needle = compact(key);
    // 中文键在 compact() 后会被清空，因此先跳过纯 ASCII 分支的早退。
    if (!needle.empty()) {
        for (const auto& item : kTable) {
            if (compact(item.key) == needle || compact(item.name) == needle) {
                out = item.id;
                return true;
            }
        }
        // 常见别名
        if (needle == "chitrapaksha" || needle == "chitra") {
            out = Ayanamsa::Lahiri;
            return true;
        }
        if (needle == "krishnamurti" || needle == "krishnamurtipaddhati") {
            out = Ayanamsa::Krishnamurti;
            return true;
        }
        if (needle == "faganbradley" || needle == "fagan") {
            out = Ayanamsa::FaganBradley;
            return true;
        }
        if (needle == "yukteswar") {
            out = Ayanamsa::Yukteshwar;
            return true;
        }
    }
    // 中文名匹配（"拉希里" 可命中 "拉希里（Chitrapaksha）"）
    for (const auto& item : kTable) {
        const std::string chinese = item.chinese;
        if (chinese.find(key) != std::string::npos) {
            out = item.id;
            return true;
        }
    }
    return false;
}

}  // namespace jyotish
