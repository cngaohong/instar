#include "core/Pinyin.h"

#include <algorithm>
#include <cctype>

namespace jyotish {

namespace {

// 解出一个 UTF-8 码位；非法字节按单字节跳过。返回消耗的字节数。
std::size_t decodeUtf8(const std::string& text, std::size_t offset, unsigned int& code) {
    const unsigned char first = static_cast<unsigned char>(text[offset]);
    if (first < 0x80) {
        code = first;
        return 1;
    }
    std::size_t length = 1;
    unsigned int value = 0;
    if ((first & 0xE0) == 0xC0) {
        length = 2;
        value = first & 0x1F;
    } else if ((first & 0xF0) == 0xE0) {
        length = 3;
        value = first & 0x0F;
    } else if ((first & 0xF8) == 0xF0) {
        length = 4;
        value = first & 0x07;
    } else {
        code = first;
        return 1;
    }
    if (offset + length > text.size()) {
        code = first;
        return 1;
    }
    for (std::size_t i = 1; i < length; ++i) {
        const unsigned char next = static_cast<unsigned char>(text[offset + i]);
        if ((next & 0xC0) != 0x80) {
            code = first;
            return 1;
        }
        value = (value << 6) | (next & 0x3F);
    }
    code = value;
    return length;
}

const char* lookup(unsigned int code) {
    const PinyinEntry* begin = pinyinTable();
    const PinyinEntry* end = begin + pinyinTableSize();
    const PinyinEntry* found = std::lower_bound(
        begin, end, code,
        [](const PinyinEntry& item, unsigned int value) { return item.code < value; });
    if (found == end || found->code != code) return nullptr;
    return found->reading;
}

bool isLevelSuffix(unsigned int code) {
    // 省、市、县、区、镇、乡、街、道、村、屯、盟、旗
    switch (code) {
        case 0x7701:  // 省
        case 0x5E02:  // 市
        case 0x53BF:  // 县
        case 0x533A:  // 区
        case 0x9547:  // 镇
        case 0x4E61:  // 乡
        case 0x8857:  // 街
        case 0x9053:  // 道
        case 0x6751:  // 村
        case 0x5C6F:  // 屯
        case 0x76DF:  // 盟
        case 0x65D7:  // 旗
            return true;
        default:
            return false;
    }
}

}  // namespace

bool hasChinese(const std::string& text) {
    for (std::size_t i = 0; i < text.size();) {
        unsigned int code = 0;
        i += decodeUtf8(text, i, code);
        if (code >= 0x3400 && code <= 0x9FFF) return true;
    }
    return false;
}

std::string toPinyin(const std::string& text) {
    std::string result;
    result.reserve(text.size() * 2);
    for (std::size_t i = 0; i < text.size();) {
        unsigned int code = 0;
        const std::size_t used = decodeUtf8(text, i, code);
        i += used;
        if (code < 0x80) {
            const unsigned char ascii = static_cast<unsigned char>(code);
            if (std::isalnum(ascii)) {
                result.push_back(static_cast<char>(std::tolower(ascii)));
            }
            continue;
        }
        const char* reading = lookup(code);
        if (reading != nullptr) result += reading;
    }
    return result;
}

PlaceQuery parsePlaceQuery(const std::string& query) {
    PlaceQuery parsed;
    parsed.hasChinese = hasChinese(query);
    parsed.fullPinyin = toPinyin(query);

    // 按行政层级后缀切段：「黑龙江省讷河市拉哈镇」→ 黑龙江 / 讷河 / 拉哈。
    std::vector<std::string> segments;
    std::string current;
    for (std::size_t i = 0; i < query.size();) {
        unsigned int code = 0;
        const std::size_t used = decodeUtf8(query, i, code);
        if (isLevelSuffix(code)) {
            if (!current.empty()) {
                segments.push_back(current);
                current.clear();
            }
            i += used;
            continue;
        }
        current.append(query, i, used);
        i += used;
    }
    if (!current.empty()) segments.push_back(current);

    if (segments.empty()) {
        parsed.name = query;
    } else {
        parsed.name = segments.back();
        parsed.adminHints.assign(segments.begin(), segments.end() - 1);
    }
    parsed.namePinyin = toPinyin(parsed.name);
    return parsed;
}

}  // namespace jyotish
