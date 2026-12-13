#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace jyotish {

// 拼音表条目：Unicode 码位 → 无声调小写拼音。表由 geo/gen_pinyin.py 生成。
struct PinyinEntry {
    unsigned int code;
    const char* reading;
};

const PinyinEntry* pinyinTable();
std::size_t pinyinTableSize();

// 文本里是否含汉字（UTF-8）。
bool hasChinese(const std::string& text);

// 汉字转拼音：音节直接相连，保留 ASCII 字母数字，丢弃空格与标点。
// 「拉哈镇」→ "lahazhen"；"Laha" → "laha"。
std::string toPinyin(const std::string& text);

// 地名输入解析结果。
struct PlaceQuery {
    std::string name;                // 主体地名（去掉省/市/县/镇等后缀）
    std::string namePinyin;          // 主体地名的拼音
    std::string fullPinyin;          // 整个输入的拼音
    std::vector<std::string> adminHints;  // 上级地名提示（省、市、县…）
    bool hasChinese = false;
};

// 把「黑龙江省讷河市拉哈镇」拆成 名称=拉哈、提示=[黑龙江, 讷河]。
// 没有层级分隔符时整个输入就是名称。
PlaceQuery parsePlaceQuery(const std::string& query);

}  // namespace jyotish
