#pragma once

#include <string>

#include "core/AstroTypes.h"

namespace jyotish {

// 一张可存取的星盘：出生数据 + 盘名 + 显示用资料。
struct ChartRecord {
    BirthData data;
    std::string name;        // 盘名（JHD 无姓名字段，取文件名）
    std::string placeLabel;  // 显示用："北京 · 中国（北京市）"
    std::string country;     // 原始国家名（可能为英文）
    std::string timezoneId;  // 可选，IANA 时区
};

enum class ChartFormat { Unknown, Jhd, ParasharaXml, JyotishStudio };

// 与 Parashara's Light 9 / Jagannatha Hora 互通的星盘文件读写。
//
//   JHD           18 行定位置文本，PL 现代版与 Jagannatha Hora 的通用交换格式。
//                 注意：时区与经度按「东经为负」书写，时间是 HH.MM（分不是十进制小时）。
//   PL XML        Parashara's Light 7+ 的存档（GeoVision/GeoVisionCharts/*.xml），
//                 BirthDate 为 UTC 儒略日，经度/时区同为东经为负。
//   .jys          本程序自己的 key=value 文本存档，无信息损失、可读可改。
class ChartFile {
public:
    static constexpr const char* kNativeExtension = "jys";

    static ChartFormat detect(const std::string& content, const std::string& path);
    static const char* formatName(ChartFormat format);

    // 读取任意受支持的文件（自动判别格式）。
    static bool load(const std::string& path, ChartRecord& out, std::string& error);

    static bool parse(const std::string& content, ChartFormat format, ChartRecord& out,
                      std::string& error);

    // 自身格式（key=value）序列化与写盘；扩展名 .jys。
    static std::string serialize(const ChartRecord& record);
    static bool save(const std::string& path, const ChartRecord& record, std::string& error);

    // 导出为 JHD，可直接被 Jagannatha Hora / Parashara's Light 打开。
    static std::string toJhd(const ChartRecord& record);
    static bool saveJhd(const std::string& path, const ChartRecord& record, std::string& error);
};

}  // namespace jyotish
