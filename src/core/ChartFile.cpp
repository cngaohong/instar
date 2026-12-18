#include "core/ChartFile.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <vector>

#include "core/Ayanamsa.h"
#include "core/DateTimeUtils.h"
#include "core/PlaceDatabase.h"

namespace jyotish {

namespace {

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(begin, end - begin);
}

std::string lowerCopy(const std::string& text) {
    std::string result = text;
    std::transform(result.begin(), result.end(), result.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

std::vector<std::string> splitLines(const std::string& content) {
    std::vector<std::string> lines;
    std::string current;
    for (const char c : content) {
        if (c == '\r') continue;
        if (c == '\n') {
            lines.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }
    lines.push_back(current);
    return lines;
}

// 把 "84.55" 这类「度.分」写法换成十进制度；分 >= 60 时改按十进制分处理。
double degMinToDecimal(double value) {
    const double sign = value < 0 ? -1.0 : 1.0;
    const double magnitude = std::fabs(value);
    const double degrees = std::floor(magnitude);
    double minutes = (magnitude - degrees) * 100.0;
    if (minutes >= 60.0) minutes = (magnitude - degrees) * 60.0;
    return sign * (degrees + minutes / 60.0);
}

// "10.30" 表示 10:30（分不是十进制小时）；"10.75" 这种分超过 59 的按十进制小时。
void splitHourMinute(double value, int& hour, int& minute) {
    const bool negative = value < 0;
    const double magnitude = std::fabs(value);
    double whole = std::floor(magnitude);
    double minutes = (magnitude - whole) * 100.0;
    if (minutes >= 60.0) minutes = (magnitude - whole) * 60.0;
    int totalMinutes = static_cast<int>(std::lround(whole * 60.0 + minutes));
    if (negative) totalMinutes = -totalMinutes;
    hour = totalMinutes / 60;
    minute = totalMinutes % 60;
    if (minute < 0) minute = -minute;
}

// 十进制小时 → 度.分写法（JHD 要求）。
double decimalToDegMin(double value) {
    const double sign = value < 0 ? -1.0 : 1.0;
    const double magnitude = std::fabs(value);
    const double degrees = std::floor(magnitude);
    const double minutes = (magnitude - degrees) * 60.0;
    return sign * (degrees + minutes / 100.0);
}

bool readFile(const std::string& path, std::string& content, std::string& error) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        error = "无法打开文件：" + path;
        return false;
    }
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    content = buffer.str();
    if (content.size() >= 3 && static_cast<unsigned char>(content[0]) == 0xEF &&
        static_cast<unsigned char>(content[1]) == 0xBB &&
        static_cast<unsigned char>(content[2]) == 0xBF) {
        content.erase(0, 3);
    }
    return true;
}

std::string baseName(const std::string& path) {
    const std::size_t slash = path.find_last_of("/\\");
    std::string name = slash == std::string::npos ? path : path.substr(slash + 1);
    const std::size_t dot = name.find_last_of('.');
    if (dot != std::string::npos && dot > 0) name = name.substr(0, dot);
    return name;
}

// 英文国家名 → 地名库里的中文国家名（用于按国家推断经度符号）。
std::string chineseCountryAlias(const std::string& country) {
    const std::string key = lowerCopy(trim(country));
    static const struct {
        const char* alias;
        const char* chinese;
    } kAliases[] = {
        {"india", "印度"},          {"china", "中国"},        {"japan", "日本"},
        {"usa", "美国"},            {"united states", "美国"}, {"us", "美国"},
        {"uk", "英国"},             {"united kingdom", "英国"}, {"england", "英国"},
        {"australia", "澳大利亚"},  {"canada", "加拿大"},     {"brazil", "巴西"},
        {"russia", "俄罗斯"},       {"germany", "德国"},      {"france", "法国"},
        {"italy", "意大利"},        {"spain", "西班牙"},      {"netherlands", "荷兰"},
        {"pakistan", "巴基斯坦"},   {"bangladesh", "孟加拉国"}, {"nepal", "尼泊尔"},
        {"sri lanka", "斯里兰卡"},  {"singapore", "新加坡"},  {"malaysia", "马来西亚"},
        {"indonesia", "印度尼西亚"}, {"thailand", "泰国"},    {"vietnam", "越南"},
        {"south korea", "韩国"},    {"korea", "韩国"},        {"argentina", "阿根廷"},
        {"mexico", "墨西哥"},       {"south africa", "南非"}, {"egypt", "埃及"},
    };
    for (const auto& item : kAliases) {
        if (key == item.alias) return item.chinese;
    }
    return {};
}

// 时区偏移有两种写法：HH.MM（5.30 表示 5 小时 30 分）与十进制小时（5.5 = 5:30）。
// 真实时区几乎都是 15 分钟的整数倍，所以两种读法各取最近刻度，误差小的胜出。
double parseOffsetHours(double raw) {
    const bool negative = raw < 0;
    const double magnitude = std::fabs(raw);
    const double whole = std::floor(magnitude);
    const double asHourMinute = whole + ((magnitude - whole) * 100.0) / 60.0;
    const double asDecimalHours = magnitude;

    auto roundingError = [](double hours) {
        const double quarters = hours * 4.0;
        return std::fabs(quarters - std::round(quarters));
    };
    double hours = asDecimalHours;
    if (roundingError(asHourMinute) < roundingError(asDecimalHours)) hours = asHourMinute;
    return negative ? -hours : hours;
}

// JHD / PL XML 的经度与时区符号各版本不一：旧版「东经为负」，新版「东经为正」。
// 判定依据：地名能否在地名库里对上（对得上就取更接近的那个），否则按国家，
// 最后兜底「东经为负」。
void resolveLocation(double eastNegativeLongitude, double eastNegativeTimezone,
                     const std::string& location, const std::string& country, double& longitude,
                     double& timezoneHours) {
    const double lonA = eastNegativeLongitude;   // 东经为负的读法
    const double tzA = eastNegativeTimezone;
    const double lonB = -eastNegativeLongitude;  // 东经为正的读法
    const double tzB = -eastNegativeTimezone;

    const PlaceDatabase& database = PlaceDatabase::instance();
    const PlaceEntry* city = nullptr;
    if (database.loaded() && !location.empty()) {
        city = database.exact(location);
        if (city == nullptr) {
            const auto hits = database.search(location, 1);
            if (!hits.empty()) city = hits.front();
        }
    }
    auto distanceTo = [](const PlaceEntry* entry, double lon) {
        return std::fabs(entry->longitude - lon);
    };
    if (city != nullptr) {
        const bool useA = distanceTo(city, lonA) <= distanceTo(city, lonB);
        longitude = useA ? lonA : lonB;
        timezoneHours = useA ? tzA : tzB;
        return;
    }

    const std::string chineseCountry = chineseCountryAlias(country);
    if (database.loaded() && !chineseCountry.empty()) {
        const auto cities = database.search(chineseCountry, 600);
        double bestA = 1e9;
        double bestB = 1e9;
        for (const auto* entry : cities) {
            if (entry->country != chineseCountry) continue;
            bestA = std::min(bestA, distanceTo(entry, lonA));
            bestB = std::min(bestB, distanceTo(entry, lonB));
        }
        if (bestA < 1e8 || bestB < 1e8) {
            const bool useA = bestA <= bestB;
            longitude = useA ? lonA : lonB;
            timezoneHours = useA ? tzA : tzB;
            return;
        }
    }

    longitude = lonA;  // 经典 JHD 约定
    timezoneHours = tzA;
}

bool parseJhd(const std::string& content, ChartRecord& out, std::string& error) {
    std::vector<std::string> lines = splitLines(content);
    while (!lines.empty() && trim(lines.back()).empty()) lines.pop_back();
    if (lines.size() < 14) {
        error = "JHD 至少需要 14 行（日期、时间、时区、经纬度、地名、国家）";
        return false;
    }

    auto toNumber = [&](std::size_t index, const char* label, double& value) {
        const std::string text = trim(lines[index]);
        if (text.empty()) {
            error = std::string("JHD 第 ") + std::to_string(index + 1) + " 行（" + label + "）为空";
            return false;
        }
        char* end = nullptr;
        value = std::strtod(text.c_str(), &end);
        if (end == text.c_str()) {
            error = std::string("JHD 第 ") + std::to_string(index + 1) + " 行（" + label +
                    "）不是数字：" + text;
            return false;
        }
        return true;
    };

    double month = 0, day = 0, year = 0, timeValue = 0, timezoneRaw = 0, longitudeRaw = 0,
           latitudeRaw = 0;
    if (!toNumber(0, "月", month) || !toNumber(1, "日", day) || !toNumber(2, "年", year) ||
        !toNumber(3, "出生时间", timeValue) || !toNumber(4, "时区", timezoneRaw) ||
        !toNumber(5, "经度", longitudeRaw) || !toNumber(6, "纬度", latitudeRaw)) {
        return false;
    }

    const std::string location = trim(lines[12]);
    const std::string country = trim(lines[13]);

    double longitude = 0.0;
    double timezoneHours = 0.0;
    resolveLocation(-degMinToDecimal(longitudeRaw), -parseOffsetHours(timezoneRaw), location,
                    country, longitude, timezoneHours);

    int hour = 0;
    int minute = 0;
    splitHourMinute(timeValue, hour, minute);

    out = ChartRecord{};
    out.data.year = static_cast<int>(std::lround(year));
    out.data.month = static_cast<int>(std::lround(month));
    out.data.day = static_cast<int>(std::lround(day));
    if (hour < 0) hour += 24;  // 极少数文件把 24:xx 写成 0:xx 之前的值
    out.data.hour = hour;
    out.data.minute = minute;
    out.data.second = 0.0;
    out.data.latitude = degMinToDecimal(latitudeRaw);
    out.data.longitude = longitude;
    out.data.timezoneHours = timezoneHours;
    out.data.place = location;
    out.country = country;
    out.placeLabel = location;
    if (!country.empty()) out.placeLabel += location.empty() ? country : " · " + country;
    out.data.ayanamsa = Ayanamsa::Lahiri;  // JHD 不保存岁差

    // 地名能对上时顺手补上 IANA 时区，便于界面显示与夏令时提示。
    const PlaceDatabase& database = PlaceDatabase::instance();
    if (database.loaded() && !location.empty()) {
        const PlaceEntry* entry = database.exact(location);
        if (entry == nullptr) {
            const auto hits = database.search(location, 1);
            if (!hits.empty()) entry = hits.front();
        }
        if (entry != nullptr) {
            out.timezoneId = entry->timezone;
            out.placeLabel = entry->displayName();
        }
    }
    return true;
}

std::string extractTag(const std::string& content, const std::string& tag) {
    const std::string open = "<" + tag + ">";
    const std::string close = "</" + tag + ">";
    const std::size_t begin = content.find(open);
    if (begin == std::string::npos) return {};
    const std::size_t end = content.find(close, begin + open.size());
    if (end == std::string::npos) return {};
    return trim(content.substr(begin + open.size(), end - begin - open.size()));
}

bool parseParasharaXml(const std::string& content, ChartRecord& out, std::string& error) {
    const std::string birthDate = extractTag(content, "BirthDate");
    if (birthDate.empty()) {
        error = "未找到 <BirthDate>（Parashara's Light 7+ 的 XML 存档）";
        return false;
    }
    const double jdUtc = std::atof(birthDate.c_str());
    const double longitudeRaw = std::atof(extractTag(content, "Longitude").c_str());
    const double latitudeRaw = std::atof(extractTag(content, "Latitude").c_str());
    const double timezoneRaw = std::atof(extractTag(content, "TimeZone").c_str());
    const double dst = std::atof(extractTag(content, "DST").c_str());
    const std::string city = extractTag(content, "City");
    const std::string country = extractTag(content, "Country");
    const std::string first = extractTag(content, "FirstName");
    const std::string last = extractTag(content, "LastName");

    double longitude = 0.0;
    double timezoneHours = 0.0;
    // PL XML 的经纬度是十进制度（-73.866667），时区是带符号小时。
    resolveLocation(-longitudeRaw, -parseOffsetHours(timezoneRaw), city, country, longitude,
                    timezoneHours);
    timezoneHours += dst;

    const double localJd = jdUtc + timezoneHours / 24.0;
    int year = 0, month = 0, day = 0, hour = 0, minute = 0;
    double second = 0.0;
    julianDayToDateTime(localJd, year, month, day, hour, minute, second);

    out = ChartRecord{};
    out.data.year = year;
    out.data.month = month;
    out.data.day = day;
    out.data.hour = hour;
    out.data.minute = minute;
    out.data.second = second;
    out.data.latitude = latitudeRaw;
    out.data.longitude = longitude;
    out.data.timezoneHours = timezoneHours;
    out.data.place = city;
    out.country = country;
    out.name = trim(first + " " + last);
    out.placeLabel = city;
    if (!country.empty()) out.placeLabel += city.empty() ? country : " · " + country;
    out.data.ayanamsa = Ayanamsa::Lahiri;
    return true;
}

bool parseKeyValue(const std::string& content, ChartRecord& out, std::string& error) {
    out = ChartRecord{};
    out.data.ayanamsa = Ayanamsa::Lahiri;
    bool any = false;
    std::istringstream stream(content);
    std::string line;
    while (std::getline(stream, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const std::string text = trim(line);
        if (text.empty() || text[0] == '#') continue;
        const std::size_t equals = text.find('=');
        if (equals == std::string::npos) continue;
        const std::string key = trim(text.substr(0, equals));
        const std::string value = trim(text.substr(equals + 1));
        if (key == "name") out.name = value;
        if (key == "place") out.data.place = value;
        if (key == "placeLabel") out.placeLabel = value;
        if (key == "country") out.country = value;
        if (key == "timezone") out.timezoneId = value;
        if (key == "date") {
            if (value.size() >= 10) {
                out.data.year = std::atoi(value.substr(0, 4).c_str());
                out.data.month = std::atoi(value.substr(5, 2).c_str());
                out.data.day = std::atoi(value.substr(8, 2).c_str());
            }
        }
        if (key == "time") {
            if (value.size() >= 5) {
                out.data.hour = std::atoi(value.substr(0, 2).c_str());
                out.data.minute = std::atoi(value.substr(3, 2).c_str());
                out.data.second = value.size() >= 8 ? std::atof(value.substr(6, 2).c_str()) : 0.0;
            }
        }
        if (key == "latitude") out.data.latitude = std::atof(value.c_str());
        if (key == "longitude") out.data.longitude = std::atof(value.c_str());
        if (key == "tzOffset") out.data.timezoneHours = std::atof(value.c_str());
        // 夏令时标记（0/1）。旧存档没有该字段，保持默认 false 以向后兼容。
        if (key == "daylightSaving") {
            out.data.daylightSaving = (std::atoi(value.c_str()) != 0 || value == "true");
        }
        if (key == "ayanamsa") {
            Ayanamsa parsed = Ayanamsa::Lahiri;
            if (ayanamsaFromKey(value, parsed)) out.data.ayanamsa = parsed;
        }
        any = true;
    }
    if (!any) {
        error = "空存档或格式无法识别";
        return false;
    }
    if (out.placeLabel.empty()) {
        out.placeLabel = out.data.place;
        if (!out.country.empty()) {
            out.placeLabel += out.data.place.empty() ? out.country : " · " + out.country;
        }
    }
    return true;
}

std::string formatNumber(double value, int decimals) {
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
    return std::string(buffer);
}

}  // namespace

ChartFormat ChartFile::detect(const std::string& content, const std::string& path) {
    const std::size_t firstNonSpace = content.find_first_not_of(" \t\r\n");
    const char first = firstNonSpace == std::string::npos ? '\0' : content[firstNonSpace];
    const std::string lowerPath = lowerCopy(path);
    const bool nativeExtension =
        lowerPath.size() > 4 && lowerPath.substr(lowerPath.size() - 4) == ".jys";

    if (first == '<') return ChartFormat::ParasharaXml;
    if (first == '#' || content.find("ayanamsa=") != std::string::npos) {
        return ChartFormat::JyotishStudio;
    }
    if (nativeExtension) return ChartFormat::JyotishStudio;

    std::vector<std::string> lines = splitLines(content);
    int numeric = 0;
    for (const auto& line : lines) {
        if (numeric >= 3) break;
        const std::string text = trim(line);
        if (text.empty()) break;
        char* end = nullptr;
        std::strtod(text.c_str(), &end);
        if (end == text.c_str() || *end != '\0') break;
        ++numeric;
    }
    if (numeric >= 3) return ChartFormat::Jhd;
    return ChartFormat::Unknown;
}

const char* ChartFile::formatName(ChartFormat format) {
    switch (format) {
        case ChartFormat::Jhd: return "JHD（Parashara's Light / Jagannatha Hora）";
        case ChartFormat::ParasharaXml: return "Parashara's Light XML";
        case ChartFormat::JyotishStudio: return "Jyotish Studio 存档";
        default: return "未知格式";
    }
}

bool ChartFile::parse(const std::string& content, ChartFormat format, ChartRecord& out,
                      std::string& error) {
    switch (format) {
        case ChartFormat::Jhd: return parseJhd(content, out, error);
        case ChartFormat::ParasharaXml: return parseParasharaXml(content, out, error);
        case ChartFormat::JyotishStudio: return parseKeyValue(content, out, error);
        default:
            error = "无法识别的文件格式（支持 .jhd / .xml / .jys）";
            return false;
    }
}

bool ChartFile::load(const std::string& path, ChartRecord& out, std::string& error) {
    std::string content;
    if (!readFile(path, content, error)) return false;
    const ChartFormat format = detect(content, path);
    if (format == ChartFormat::Unknown) {
        error = "无法识别的文件格式（支持 Parashara's Light 的 .xml、"
                "Jagannatha Hora / Parashara's Light 的 .jhd、以及 .jys）";
        return false;
    }
    if (!parse(content, format, out, error)) return false;
    if (out.name.empty()) out.name = baseName(path);
    if (out.data.year < 1 || out.data.month < 1 || out.data.month > 12 || out.data.day < 1) {
        error = "日期不合法：解析到 " + std::to_string(out.data.year) + "-" +
                std::to_string(out.data.month) + "-" + std::to_string(out.data.day);
        return false;
    }
    return true;
}

std::string ChartFile::serialize(const ChartRecord& record) {
    std::ostringstream out;
    out << "# Jyotish Studio 星盘存档（UTF-8）\n";
    out << "name=" << record.name << "\n";
    out << "place=" << record.data.place << "\n";
    out << "placeLabel=" << record.placeLabel << "\n";
    out << "country=" << record.country << "\n";
    out << "timezone=" << record.timezoneId << "\n";
    char date[32];
    std::snprintf(date, sizeof(date), "%04d-%02d-%02d", record.data.year, record.data.month,
                  record.data.day);
    out << "date=" << date << "\n";
    char time[32];
    std::snprintf(time, sizeof(time), "%02d:%02d:%02d", record.data.hour, record.data.minute,
                  static_cast<int>(std::lround(record.data.second)));
    out << "time=" << time << "\n";
    out << "latitude=" << formatNumber(record.data.latitude, 6) << "\n";
    out << "longitude=" << formatNumber(record.data.longitude, 6) << "\n";
    out << "tzOffset=" << formatNumber(record.data.timezoneHours, 4) << "\n";
    out << "daylightSaving=" << (record.data.daylightSaving ? 1 : 0) << "\n";
    out << "ayanamsa=" << ayanamsaInfo(record.data.ayanamsa).key << "\n";
    return out.str();
}

bool ChartFile::save(const std::string& path, const ChartRecord& record, std::string& error) {
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream) {
        error = "无法写入文件：" + path;
        return false;
    }
    stream << serialize(record);
    if (!stream.good()) {
        error = "写入失败：" + path;
        return false;
    }
    return true;
}

std::string ChartFile::toJhd(const ChartRecord& record) {
    std::ostringstream out;
    out << record.data.month << "\n";
    out << record.data.day << "\n";
    out << record.data.year << "\n";
    // 时间 HH.MM（分为两位十进分钟，与 JHD 一致）
    char timeText[32];
    std::snprintf(timeText, sizeof(timeText), "%d.%02d0000", record.data.hour,
                  record.data.minute);
    out << timeText << "\n";
    // 时区、经度：东经为负；采用 度.分 写法。
    out << formatNumber(-decimalToDegMin(record.data.timezoneHours), 6) << "\n";
    out << formatNumber(-decimalToDegMin(record.data.longitude), 6) << "\n";
    out << formatNumber(decimalToDegMin(record.data.latitude), 6) << "\n";
    out << "0.000000\n";
    out << formatNumber(-record.data.timezoneHours, 6) << "\n";
    out << formatNumber(-record.data.timezoneHours, 6) << "\n";
    out << "1\n";
    out << "105\n";
    out << record.data.place << "\n";
    out << record.country << "\n";
    out << "1\n";
    out << "1013.250000\n";
    out << "20.000000\n";
    out << "1\n";
    return out.str();
}

bool ChartFile::saveJhd(const std::string& path, const ChartRecord& record, std::string& error) {
    std::ofstream stream(path, std::ios::binary | std::ios::trunc);
    if (!stream) {
        error = "无法写入文件：" + path;
        return false;
    }
    stream << toJhd(record);
    if (!stream.good()) {
        error = "写入失败：" + path;
        return false;
    }
    return true;
}

}  // namespace jyotish
