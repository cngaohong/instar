#include <cmath>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>

#include <io.h>
#endif

#include "core/Coordinate.h"
#include "core/DataPath.h"
#include "core/DateTimeUtils.h"
#include "core/EphemerisPath.h"
#include "core/AshtakavargaCalculator.h"
#include "core/Ayanamsa.h"
#include "core/DashaTimeline.h"
#include "core/DashaTransitAnalysis.h"
#include "core/Nakshatra.h"
#include "core/Panchanga.h"
#include "core/PlaceDatabase.h"
#include "core/ShadbalaCalculator.h"
#include "core/VargaCalculator.h"
#include "core/VedicCalculator.h"
#include "core/VimshottariDasha.h"
#include "core/ZoneOffsets.h"

namespace {

const char* kUsage =
    "用法: jyotish-cli.exe [年 月 日 时 分] [纬度 经度 时区] [选项]\n"
    "  位置参数可给 5 个（只给时刻，配 --place）或 8 个（含经纬度与时区）。\n"
    "  经纬度支持度分秒写法：39°54'15\"N 或 116:24:27E，也接受十进制度数。\n"
    "  无位置参数时使用内置示例盘：1990-01-01 12:00 北京 39°54'15\"N 116°24'27\"E UTC+8\n"
    "选项:\n"
    "  --place=北京       按地名取经纬度与时区（中英文均可，如 --place=Tokyo）\n"
    "  --lat=39°54'15\"N   纬度，覆盖 --place 的结果\n"
    "  --lon=116°24'27\"E  经度，覆盖 --place 的结果\n"
    "  --tz=8             时区偏移小时数，覆盖自动判定结果\n"
    "  --ayanamsa=lahiri  岁差：lahiri / raman / kp / fagan / truechitra /\n"
    "                     yukteshwar / jnbhasin / truepushya\n"
    "  --varga=N          指定分盘，如 --varga=9（Navamsha）\n"
    "  --panchanga        星历五支（Tithi / Vara / Nakshatra / Yoga / Karana）\n"
    "  --shadbala         六强（Shadbala）\n"
    "  --ashtakavarga     八强（BAV / SAV）\n"
    "  --dasha            Vimshottari 大运三层时间线\n"
    "  --transit          行运吉凶与大运主星点数\n"
    "  --date=YYYY-MM-DD  行运/大运的参考日期\n";

// 从资源管理器双击时（无参数、且标准输入是控制台），计算完停留一下，
// 否则窗口会在输出结束后立刻关闭，看起来像「无法运行」。
void pauseIfLaunchedDirectly(int argc) {
#ifdef _WIN32
    if (argc > 1) return;
    if (!_isatty(_fileno(stdin))) return;
    std::cout << "\n按回车键退出..." << std::flush;
    std::cin.get();
#else
    (void)argc;
#endif
}

// 源码里的中文是 UTF-8；Windows 控制台默认 GBK，不切换会把中文显示成乱码。
void prepareConsoleEncoding() {
#ifdef _WIN32
    if (_isatty(_fileno(stdout))) {
        SetConsoleOutputCP(CP_UTF8);
        SetConsoleCP(CP_UTF8);
    }
#endif
}

// Windows 的 argv 是系统 ANSI 代码页（中文系统为 GBK），而地名库是 UTF-8，
// 直接把 argv 交给 UTF-8 比较会匹配不上（例如 --place=北京）。
std::string toUtf8Argument(const char* text) {
    if (text == nullptr) return {};
#ifdef _WIN32
    // 已经是合法 UTF-8 就原样返回（Git Bash / Windows Terminal 等场景）。
    bool validUtf8 = true;
    for (const unsigned char* p = reinterpret_cast<const unsigned char*>(text); *p != 0;) {
        int extra = 0;
        if (*p < 0x80) {
            extra = 0;
        } else if ((*p & 0xE0) == 0xC0) {
            extra = 1;
        } else if ((*p & 0xF0) == 0xE0) {
            extra = 2;
        } else if ((*p & 0xF8) == 0xF0) {
            extra = 3;
        } else {
            validUtf8 = false;
            break;
        }
        ++p;
        for (int i = 0; i < extra; ++i, ++p) {
            if ((*p & 0xC0) != 0x80) {
                validUtf8 = false;
                break;
            }
        }
        if (!validUtf8) break;
    }
    if (validUtf8) return std::string(text);

    const int wideLength = MultiByteToWideChar(CP_ACP, 0, text, -1, nullptr, 0);
    if (wideLength <= 0) return std::string(text);
    std::wstring wide(static_cast<std::size_t>(wideLength), L'\0');
    MultiByteToWideChar(CP_ACP, 0, text, -1, wide.data(), wideLength);
    const int utf8Length =
        WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (utf8Length <= 0) return std::string(text);
    std::string utf8(static_cast<std::size_t>(utf8Length - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, wide.c_str(), -1, utf8.data(), utf8Length, nullptr, nullptr);
    return utf8;
#else
    return std::string(text);
#endif
}

std::string toFixedPercent(double fraction) {
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%.1f%% left", (1.0 - fraction) * 100.0);
    return std::string(buffer);
}

}  // namespace

int run(int argc, char** argv) {
    using namespace jyotish;

    prepareConsoleEncoding();

    if (argc <= 1) {
        std::cout << "未提供参数，使用内置示例盘。\n" << kUsage << "\n";
    }

    int division = 1;
    bool showPanchanga = false;
    bool showShadbala = false;
    bool showAshtakavarga = false;
    bool showTransit = false;
    bool showDasha = false;
    int refYear = 0;
    int refMonth = 0;
    int refDay = 0;
    std::string placeQuery;
    std::string placeDisplay;
    std::string zoneId;
    Ayanamsa ayanamsa = Ayanamsa::Lahiri;
    bool haveLatitude = false;
    bool haveLongitude = false;
    bool haveTimezone = false;
    bool timezoneFromPlace = false;
    bool placeHasDaylight = false;
    bool dstRequested = false;
    double latitudeValue = 0.0;
    double longitudeValue = 0.0;
    double timezoneValue = 0.0;
    std::vector<std::string> positional;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = toUtf8Argument(argv[i]);
        if (arg.rfind("--varga=", 0) == 0) {
            division = std::stoi(arg.substr(8));
        } else if (arg == "--panchanga") {
            showPanchanga = true;
        } else if (arg == "--shadbala") {
            showShadbala = true;
        } else if (arg == "--ashtakavarga") {
            showAshtakavarga = true;
        } else if (arg == "--transit") {
            showTransit = true;
        } else if (arg == "--dasha") {
            showDasha = true;
        } else if (arg.rfind("--date=", 0) == 0) {
            const std::string value = arg.substr(7);
            if (value.size() < 10) throw std::runtime_error("--date 需要 YYYY-MM-DD");
            refYear = std::stoi(value.substr(0, 4));
            refMonth = std::stoi(value.substr(5, 2));
            refDay = std::stoi(value.substr(8, 2));
        } else if (arg.rfind("--ayanamsa=", 0) == 0) {
            const std::string key = arg.substr(11);
            if (!ayanamsaFromKey(key, ayanamsa)) {
                throw std::runtime_error("无法识别的岁差：" + key +
                                         "（可用 lahiri / raman / kp / fagan / truechitra / "
                                         "yukteshwar / jnbhasin / truepushya）");
            }
        } else if (arg.rfind("--place=", 0) == 0) {
            placeQuery = arg.substr(8);
        } else if (arg.rfind("--lat=", 0) == 0) {
            const std::string value = arg.substr(6);
            if (!parseDms(value, true, latitudeValue)) {
                throw std::runtime_error("无法解析纬度：" + value);
            }
            haveLatitude = true;
        } else if (arg.rfind("--lon=", 0) == 0) {
            const std::string value = arg.substr(6);
            if (!parseDms(value, false, longitudeValue)) {
                throw std::runtime_error("无法解析经度：" + value);
            }
            haveLongitude = true;
        } else if (arg.rfind("--tz=", 0) == 0) {
            timezoneValue = std::stod(arg.substr(5));
            haveTimezone = true;
        } else if (arg == "--dst") {
            dstRequested = true;
        } else {
            positional.push_back(arg);
        }
    }

    BirthData data;
    data.year = 1990;
    data.month = 1;
    data.day = 1;
    data.hour = 12;
    data.minute = 0;
    data.latitude = 39.9042;
    data.longitude = 116.4074;
    data.timezoneHours = 8.0;
    data.place = "北京";

    if (!positional.empty() && positional.size() != 5 && positional.size() != 8) {
        throw std::runtime_error("位置参数需 5 个（年月日时分）或 8 个（再加经纬度与时区）");
    }
    if (positional.size() >= 5) {
        data.year = std::stoi(positional[0]);
        data.month = std::stoi(positional[1]);
        data.day = std::stoi(positional[2]);
        data.hour = std::stoi(positional[3]);
        data.minute = std::stoi(positional[4]);
    }
    if (positional.size() == 8) {
        if (!parseDms(positional[5], true, data.latitude)) {
            throw std::runtime_error("无法解析纬度：" + positional[5]);
        }
        if (!parseDms(positional[6], false, data.longitude)) {
            throw std::runtime_error("无法解析经度：" + positional[6]);
        }
        data.timezoneHours = std::stod(positional[7]);
    }

    // 地名 → 经纬度 + IANA 时区（时区偏移按出生年月从离线表取，含夏令时）。
    if (!placeQuery.empty()) {
        PlaceDatabase& database = PlaceDatabase::instance();
        if (!database.loaded()) {
            const std::string directory = defaultDataDirectory(argc > 0 ? argv[0] : "");
            if (!directory.empty()) {
                database.load(directory + "/cities.csv");
                ZoneOffsets::instance().load(directory + "/zone_offsets.csv");
            }
        }
        if (!database.loaded()) {
            throw std::runtime_error("地名库不可用：找不到 data/cities.csv");
        }
        const PlaceEntry* entry = database.exact(placeQuery);
        if (entry == nullptr) {
            const auto hits = database.search(placeQuery, 1);
            if (!hits.empty()) {
                entry = hits.front();
                std::cout << "未找到同名地点，按最接近的 " << entry->displayName() << " 计算。\n";
            }
        }
        if (entry == nullptr) throw std::runtime_error("地名库中没有：" + placeQuery);

        data.latitude = entry->latitude;
        data.longitude = entry->longitude;
        placeDisplay = entry->displayName();
        data.place = placeDisplay;
        zoneId = entry->timezone;

        double hours = 0.0;
        if (ZoneOffsets::instance().loaded() &&
            ZoneOffsets::instance().offsetHours(zoneId, data.year, data.month, hours,
                                                &placeHasDaylight)) {
            data.timezoneHours = hours;
            timezoneFromPlace = true;
        }
    }
    if (haveLatitude) data.latitude = latitudeValue;
    if (haveLongitude) data.longitude = longitudeValue;
    if (haveTimezone) {
        data.timezoneHours = timezoneValue;
        timezoneFromPlace = false;
    }
    data.ayanamsa = ayanamsa;
    data.daylightSaving = dstRequested;

    try {
        const std::string ephePath = defaultEphemerisPath(argc > 0 ? argv[0] : "");
        VedicCalculator calculator(ephePath);
        const NatalChart chart = calculator.computeNatalChart(data);

        std::cout << std::fixed << std::setprecision(4);
        std::cout << "Ephemeris: "
                  << (calculator.usingHighPrecisionEphemeris() ? "Swiss .se1" : "Moshier fallback")
                  << (ephePath.empty() ? "" : " (" + ephePath + ")") << "\n";
        std::cout << "JD UT: " << chart.julianDayUT << "\n";
        std::cout << "Birth: " << data.year << "-" << std::setw(2) << std::setfill('0') << data.month
                  << "-" << std::setw(2) << data.day << " " << std::setw(2) << data.hour << ":"
                  << std::setw(2) << data.minute << std::setfill(' ') << " (local)\n";
        std::cout << "Place: " << (placeDisplay.empty() ? data.place : placeDisplay) << "\n";
        std::cout << "Lat/Lon: " << formatDms(data.latitude, true) << "  "
                  << formatDms(data.longitude, false) << "\n";
        {
            const double offset = data.timezoneHours;
            const int totalMinutes = static_cast<int>(std::lround(std::fabs(offset) * 60.0));
            char zoneText[32];
            std::snprintf(zoneText, sizeof(zoneText), "UTC%s%02d:%02d", offset < 0 ? "-" : "+",
                          totalMinutes / 60, totalMinutes % 60);
            std::cout << "Timezone: " << zoneText;
            if (data.daylightSaving) std::cout << "  (+1h 夏令时)";
            if (!zoneId.empty()) {
                std::cout << "  " << zoneId;
                std::cout << (timezoneFromPlace ? (placeHasDaylight ? " (夏令时)" : " (标准时)")
                                                : " (手动指定)");
            } else if (!haveTimezone) {
                std::cout << "  (来自位置参数)";
            }
            std::cout << "\n";
        }
        std::cout << "Ayanamsa: " << ayanamsaName(data.ayanamsa) << " "
                  << formatDmsAngle(chart.ayanamsa) << " (" << chart.ayanamsa << ")\n";
        std::cout << "Ascendant: " << chart.ascendantSidereal << "  "
                  << formatDmsAngle(chart.ascendantSidereal) << "\n";
        std::cout << "\nPlanets:\n";
        for (const auto& position : chart.planets) {
            const int nakshatra = Nakshatra::indexOf(position.siderealLongitude);
            std::cout << std::left << std::setw(10) << planetName(position.planet)
                      << " sign=" << position.sign + 1
                      << " deg=" << position.degreesInSign
                      << " nak=" << std::setw(2) << nakshatra + 1
                      << " pada=" << Nakshatra::padaOf(position.siderealLongitude)
                      << " " << Nakshatra::info(nakshatra).sanskrit
                      << " retro=" << (position.retrograde ? "yes" : "no") << "\n";
        }

        if (division != 1) {
            const VargaChart varga = VargaCalculator::compute(chart, division);
            std::cout << "\nVarga D" << division << " ("
                      << VargaCalculator::divisionName(division) << ")\n";
            std::cout << "Ascendant sign: " << varga.ascendantSign + 1 << "\n";
            for (const auto& position : varga.planets) {
                std::cout << std::left << std::setw(10) << planetName(position.planet)
                          << " sign=" << position.sign + 1 << "\n";
            }
        }

        double moonSidereal = chart.ascendantSidereal;
        for (const auto& position : chart.planets) {
            if (position.planet == Planet::Moon) {
                moonSidereal = position.siderealLongitude;
                break;
            }
        }

        std::cout << "\nMoon sidereal: " << moonSidereal << "\n";

        VimshottariDasha dashaEngine;
        const auto dashas = dashaEngine.mahadasha(chart.julianDayUT, moonSidereal);
        std::cout << "\nMahadasha:\n";
        for (const auto& period : dashas) {
            std::cout << planetName(period.lord) << ": "
                      << period.startYear << "-" << period.startMonth << "-" << period.startDay
                      << " -> JD " << period.endJulianDay << "\n";
        }
        if (showPanchanga) {
            const PanchangaReport panchanga = Panchanga::compute(chart, data.timezoneHours);
            std::cout << "\n=== Panchanga (five limbs) ===\n";
            std::cout << "Tithi     : " << panchanga.tithi.detail << " " << panchanga.tithi.name
                      << " (limb " << panchanga.tithi.number << ", "
                      << toFixedPercent(panchanga.tithi.fraction) << ")\n";
            std::cout << "Vara      : " << panchanga.vara.name << " (lord "
                      << planetName(panchanga.varaLord) << ")\n";
            std::cout << "Nakshatra : " << panchanga.nakshatra.name << " ("
                      << panchanga.nakshatra.detail << ", lord "
                      << planetName(panchanga.nakshatraLord) << ")\n";
            std::cout << "Yoga      : " << panchanga.yoga.name << " (" << panchanga.yoga.number
                      << ")\n";
            std::cout << "Karana    : " << panchanga.karana.name << " ("
                      << panchanga.karana.number << ")\n";
            std::cout << "Sun / Moon: " << formatDmsAngle(panchanga.sunSidereal) << "  /  "
                      << formatDmsAngle(panchanga.moonSidereal) << "   elongation "
                      << formatDmsAngle(panchanga.elongation) << "\n";
        }
        if (showShadbala) {
            const ShadbalaReport report = ShadbalaCalculator::compute(chart, data);
            std::cout << "\nShadbala (virupa / rupas):\n";
            std::cout << std::left << std::setw(10) << "Planet"
                      << std::right << std::setw(9) << "Sthana"
                      << std::setw(8) << "Dig" << std::setw(8) << "Kala"
                      << std::setw(9) << "Cheshta" << std::setw(11) << "Naisargika"
                      << std::setw(8) << "Drik" << std::setw(10) << "Total"
                      << std::setw(9) << "Required" << std::setw(8) << "Ratio" << "\n";
            for (const auto& entry : report.planets) {
                const auto& c = entry.components;
                std::cout << std::left << std::setw(10) << planetName(entry.planet)
                          << std::right << std::fixed << std::setprecision(2)
                          << std::setw(9) << c.sthana()
                          << std::setw(8) << c.dig()
                          << std::setw(8) << c.kala()
                          << std::setw(9) << c.cheshta()
                          << std::setw(11) << c.naisargika()
                          << std::setw(8) << c.drik()
                          << std::setw(10) << c.totalRupas()
                          << std::setw(9) << entry.requiredRupas
                          << std::setw(8) << entry.ratio() << "\n";
            }
        }
        if (showAshtakavarga) {
            const AshtakavargaReport av = AshtakavargaCalculator::compute(chart);
            std::cout << "\nBhinnashtakavarga (columns = signs 1..12 from Aries):\n";
            std::cout << std::left << std::setw(11) << "Reference";
            for (int s = 0; s < 12; ++s) std::cout << std::right << std::setw(4) << s + 1;
            std::cout << std::setw(8) << "Total" << "\n";
            for (int r = 0; r < 8; ++r) {
                std::cout << std::left << std::setw(11)
                          << AshtakavargaCalculator::sourceLatinName(r);
                for (int s = 0; s < 12; ++s) {
                    std::cout << std::right << std::setw(4) << av.bhinna[r][s];
                }
                std::cout << std::setw(8) << av.bavTotals[r];
                if (r == 7) std::cout << "  (Lagna table, excluded from SAV)";
                std::cout << "\n";
            }
            std::cout << "\nSarvashtakavarga (7 planetary tables, total 337):\n";
            std::cout << std::left << std::setw(11) << "SAV/sign";
            for (int s = 0; s < 12; ++s) std::cout << std::right << std::setw(4) << av.sarva[s];
            std::cout << std::setw(8) << av.sarvaTotal << "\n";
            std::cout << std::left << std::setw(11) << "SAV/house";
            for (int h = 0; h < 12; ++h) {
                std::cout << std::right << std::setw(4) << av.sarvaByHouse[h];
            }
            std::cout << "\n";
            std::cout << "Ascendant sign: " << av.ascendantSign + 1
                      << " | threshold: " << AshtakavargaCalculator::sarvaThreshold()
                      << " | strength: >=30 strong, 25-29 medium, <25 weak\n";
        }
        if (showTransit) {
            BirthData reference;
            std::time_t now = std::time(nullptr);
            if (std::tm* local = std::localtime(&now)) {
                reference.year = local->tm_year + 1900;
                reference.month = local->tm_mon + 1;
                reference.day = local->tm_mday;
            }
            if (refYear > 0) {
                reference.year = refYear;
                reference.month = refMonth;
                reference.day = refDay;
            }
            reference.hour = 12;
            reference.minute = 0;
            reference.timezoneHours = data.timezoneHours;

            const double refJd = localToJulianDayUT(reference);
            const std::vector<PlanetPosition> transit = calculator.computeTransitPositions(refJd);
            const DashaTransitReport report =
                DashaTransitAnalyzer::analyze(chart, transit, refJd);

            auto dateText = [](int y, int m, int d) {
                char buffer[32];
                std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", y, m, d);
                return std::string(buffer);
            };
            auto toFixed = [](double value, int digits) {
                char buffer[32];
                std::snprintf(buffer, sizeof(buffer), "%.*f", digits, value);
                return std::string(buffer);
            };
            auto enStrength = [](const std::string& value) {
                if (value == "强") return std::string("strong");
                if (value == "中") return std::string("medium");
                if (value == "弱") return std::string("weak");
                return std::string("n/a");
            };
            auto enVerdict = [](const std::string& value) {
                if (value == "吉") return std::string("good");
                if (value == "平") return std::string("fair");
                return std::string("poor");
            };

            std::cout << "\n=== Dasha & Transit (reference "
                      << dateText(reference.year, reference.month, reference.day)
                      << ", JD " << refJd << ") ===\n";
            std::cout << std::fixed << std::setprecision(1);
            std::cout << "Mahadasha : " << planetName(report.mahadasha.lord)
                      << "  " << dateText(report.mahadasha.startYear, report.mahadasha.startMonth,
                                          report.mahadasha.startDay)
                      << " -> "
                      << dateText(report.mahadasha.endYear, report.mahadasha.endMonth,
                                  report.mahadasha.endDay)
                      << "\n  sign=" << report.mahaStrength.sign + 1
                      << " house=" << report.mahaStrength.house
                      << " ownBAV="
                      << (report.mahaStrength.ownSignBindus >= 0
                              ? std::to_string(report.mahaStrength.ownSignBindus) + "/8"
                              : std::string("n/a"))
                      << " houseSAV=" << report.mahaStrength.houseSav
                      << " score=" << report.mahaStrength.score
                      << " (" << enStrength(report.mahaStrength.label) << ")\n";
            std::cout << "Antardasha: " << planetName(report.antardasha.lord)
                      << "  " << dateText(report.antardasha.startYear, report.antardasha.startMonth,
                                          report.antardasha.startDay)
                      << " -> "
                      << dateText(report.antardasha.endYear, report.antardasha.endMonth,
                                  report.antardasha.endDay)
                      << "\n  sign=" << report.antarStrength.sign + 1
                      << " house=" << report.antarStrength.house
                      << " ownBAV="
                      << (report.antarStrength.ownSignBindus >= 0
                              ? std::to_string(report.antarStrength.ownSignBindus) + "/8"
                              : std::string("n/a"))
                      << " houseSAV=" << report.antarStrength.houseSav
                      << " score=" << report.antarStrength.score
                      << " (" << enStrength(report.antarStrength.label) << ")\n";
            std::cout << "Overall   : " << report.score << " -> "
                      << enVerdict(report.verdict) << "  (transit average "
                      << report.transitAverage << ")\n";

            auto lpad = [](const std::string& value, std::size_t width) {
                return value.size() >= width ? value
                                             : value + std::string(width - value.size(), ' ');
            };
            auto rpad = [](const std::string& value, std::size_t width) {
                return value.size() >= width ? value
                                             : std::string(width - value.size(), ' ') + value;
            };

            std::cout << "\nMahadasha timeline (9 periods; score = own-sign BAV + house SAV):\n";
            std::cout << lpad("Lord", 8) << "  " << lpad("Start", 10) << "  " << lpad("End", 10)
                      << "  " << rpad("Sign", 4) << "  " << rpad("House", 5) << "  "
                      << rpad("OwnBAV", 6) << "  " << rpad("HouseSAV", 8) << "  "
                      << rpad("Score", 5) << "  " << lpad("Level", 7) << "\n";
            for (const auto& outlook : report.mahadashaTimeline) {
                const std::string ownBav =
                    outlook.strength.ownSignBindus >= 0
                        ? std::to_string(outlook.strength.ownSignBindus) + "/8"
                        : std::string("n/a");
                std::cout << lpad(planetName(outlook.period.lord), 8) << "  "
                          << lpad(dateText(outlook.period.startYear, outlook.period.startMonth,
                                          outlook.period.startDay), 10) << "  "
                          << lpad(dateText(outlook.period.endYear, outlook.period.endMonth,
                                          outlook.period.endDay), 10) << "  "
                          << rpad(std::to_string(outlook.strength.sign + 1), 4) << "  "
                          << rpad(std::to_string(outlook.strength.house), 5) << "  "
                          << rpad(ownBav, 6) << "  "
                          << rpad(std::to_string(outlook.strength.houseSav), 8) << "  "
                          << rpad(toFixed(outlook.strength.score, 1), 5) << "  "
                          << lpad(enStrength(outlook.strength.label), 7) << "\n";
            }

            std::cout << "\nTransit (gochara from natal Moon; vedha checked; kakshya 3d45m):\n";
            std::cout << lpad("Planet", 8) << "  " << rpad("Sign", 4) << "  " << rpad("Moon", 4)
                      << "  " << rpad("Lagna", 5) << "  " << lpad("Gochara", 7) << "  "
                      << lpad("Vedha", 16) << "  " << rpad("BAV", 3) << "  " << rpad("SAV", 3)
                      << "  " << lpad("Kakshya", 11) << "  " << rpad("Score", 5) << "  "
                      << lpad("Verdict", 7) << "\n";
            for (const auto& entry : report.transits) {
                const std::string vedha =
                    entry.vedhaActive
                        ? ("by " + planetName(entry.vedhaBy) + " (h" +
                           std::to_string(entry.vedhaHouse) + ")")
                        : std::string("-");
                const std::string kakshya =
                    (entry.kakshyaIndex >= 0)
                        ? (std::to_string(entry.kakshyaIndex + 1) + "/" +
                           AshtakavargaCalculator::sourceLatinName(entry.kakshyaLord).substr(0, 3) +
                           (entry.kakshyaFavorable ? " +" : " -"))
                        : std::string("-");
                std::cout << lpad(planetName(entry.planet), 8) << "  "
                          << rpad(std::to_string(entry.sign + 1), 4) << "  "
                          << rpad(std::to_string(entry.houseFromMoon), 4) << "  "
                          << rpad(std::to_string(entry.houseFromLagna), 5) << "  "
                          << lpad(entry.gocharaFavorable ? "Y" : "N", 7) << "  "
                          << lpad(vedha, 16) << "  "
                          << rpad(entry.ownBavBindus >= 0 ? std::to_string(entry.ownBavBindus)
                                                          : std::string("-"), 3) << "  "
                          << rpad(std::to_string(entry.signSav), 3) << "  "
                          << lpad(kakshya, 11) << "  "
                          << rpad(toFixed(entry.score, 1), 5) << "  "
                          << lpad(enVerdict(entry.verdict), 7) << "\n";
            }
        }
        if (showDasha) {
            BirthData reference;
            std::time_t now = std::time(nullptr);
            if (std::tm* local = std::localtime(&now)) {
                reference.year = local->tm_year + 1900;
                reference.month = local->tm_mon + 1;
                reference.day = local->tm_mday;
            }
            if (refYear > 0) {
                reference.year = refYear;
                reference.month = refMonth;
                reference.day = refDay;
            }
            reference.hour = 12;
            reference.minute = 0;
            reference.timezoneHours = data.timezoneHours;

            const double refJd = localToJulianDayUT(reference);
            const DashaTimelineReport timeline =
                DashaTimeline::build(moonSidereal, chart.julianDayUT, refJd);

            auto jdText = [](double jd) {
                int year = 0, month = 0, day = 0;
                julianDayToGregorian(jd, year, month, day);
                char buffer[32];
                std::snprintf(buffer, sizeof(buffer), "%04d-%02d-%02d", year, month, day);
                return std::string(buffer);
            };
            auto yearsText = [](const DashaNode& node) {
                char buffer[32];
                std::snprintf(buffer, sizeof(buffer), "%.2f",
                              node.lengthDays() / DashaTimeline::kJulianYear);
                return std::string(buffer);
            };
            auto lpad = [](const std::string& value, std::size_t width) {
                return value.size() >= width ? value
                                             : value + std::string(width - value.size(), ' ');
            };
            auto rpad = [](const std::string& value, std::size_t width) {
                return value.size() >= width ? value
                                             : std::string(width - value.size(), ' ') + value;
            };
            const NakshatraInfo& moonNak = Nakshatra::info(timeline.moonNakshatra);

            std::cout << "\n=== Vimshottari timeline ===\n";
            std::cout << "Moon nakshatra: " << timeline.moonNakshatra + 1 << " " << moonNak.sanskrit
                      << " pada " << timeline.moonPada << "\n";
            std::cout << std::fixed << std::setprecision(2);
            std::cout << "Birth mahadasha: " << planetName(timeline.birthLord)
                      << " | elapsed " << timeline.elapsedYears << " y | balance "
                      << timeline.balanceYears << " y | true start "
                      << jdText(timeline.anchorJulianDay) << "\n";

            std::cout << "\n" << lpad("Level", 10) << "  " << lpad("Lord", 8) << "  "
                      << lpad("Start", 10) << "  " << lpad("End", 10) << "  "
                      << rpad("Years", 6) << "\n";
            auto printNode = [&](const DashaNode& node, const char* level) {
                std::cout << lpad(level, 10) << "  " << lpad(planetName(node.lord), 8) << "  "
                          << lpad(jdText(node.startJulianDay), 10) << "  "
                          << lpad(jdText(node.endJulianDay), 10) << "  "
                          << rpad(yearsText(node), 6) << "\n";
            };
            for (const auto& maha : timeline.mahadashas) {
                printNode(maha, "Maha");
                for (const auto& antar : maha.children) {
                    if (!antar.contains(refJd)) continue;
                    printNode(antar, "  Antar");
                    for (const auto& pratyantar : antar.children) {
                        if (!pratyantar.contains(refJd)) continue;
                        printNode(pratyantar, "    Pratyantar");
                    }
                }
            }

            std::cout << "\nCurrent path at " << jdText(refJd) << ":\n";
            static const char* kLevelNames[3] = {"Mahadasha", "Antardasha", "Pratyantardasha"};
            for (std::size_t i = 0; i < timeline.currentPath.size(); ++i) {
                const auto& node = timeline.currentPath[i];
                std::cout << "  " << lpad(i < 3 ? kLevelNames[i] : "?", 16) << " "
                          << lpad(planetName(node.lord), 8) << " " << jdText(node.startJulianDay)
                          << " -> " << jdText(node.endJulianDay) << "\n";
            }
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        pauseIfLaunchedDirectly(argc);
        return 1;
    }
    pauseIfLaunchedDirectly(argc);
    return 0;
}

int main(int argc, char** argv) {
    // 参数解析也会抛异常（例如 --ayanamsa= 写错），这里统一兜住并给出中文提示，
    // 避免双击运行时因未捕获异常直接崩掉。
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << "\n";
        pauseIfLaunchedDirectly(argc);
        return 1;
    }
}
