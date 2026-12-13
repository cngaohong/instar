#pragma once

#include <string>
#include <vector>

namespace jyotish {

// 常用岁差（Ayanamsa）。底层直接映射到 Swiss Ephemeris 的 sidereal mode。
enum class Ayanamsa {
    Lahiri = 0,        // Chitrapaksha，印度官方标准
    Raman,             // B.V. Raman
    Krishnamurti,      // KP（Krishnamurti Paddhati）
    FaganBradley,      // 西方恒星占星常用
    TrueChitra,        // 真 Chitra（以实际星位定向）
    Yukteshwar,        // Sri Yukteswar
    JnBhasin,          // J.N. Bhasin
    TruePushya         // 真 Pushya
};

struct AyanamsaInfo {
    Ayanamsa id;
    const char* name;     // 英文名
    const char* chinese;  // 中文名
    const char* key;      // 命令行/配置文件键
    int swissId;          // SE_SIDM_*
};

const std::vector<AyanamsaInfo>& ayanamsaList();
const AyanamsaInfo& ayanamsaInfo(Ayanamsa ayanamsa);
const char* ayanamsaName(Ayanamsa ayanamsa);
int ayanamsaSwissId(Ayanamsa ayanamsa);

// 解析 "lahiri" / "raman" / "kp" / "fagan" / "truechitra" / "yukteshwar" /
// "jnbhasin" / "truepushya"（大小写与空格不敏感）。支持中文名。
bool ayanamsaFromKey(const std::string& key, Ayanamsa& out);

}  // namespace jyotish
