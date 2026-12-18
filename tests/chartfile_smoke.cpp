// 星盘文件（JHD / Parashara's Light XML / 自有 .jys）与星历五支的冒烟测试。
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include "core/ChartFile.h"
#include "core/DataPath.h"
#include "core/DateTimeUtils.h"
#include "core/Nakshatra.h"
#include "core/Panchanga.h"
#include "core/PlaceDatabase.h"

using namespace jyotish;

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "chartfile_smoke FAILED: " << message << "\n";
        std::abort();
    }
}

void checkNear(double actual, double expected, double tolerance, const std::string& message) {
    if (std::fabs(actual - expected) > tolerance) {
        std::cerr << "chartfile_smoke FAILED: " << message << " (expected " << expected
                  << ", got " << actual << ")\n";
        std::abort();
    }
}

// Jagannatha Hora 真实保存的 .jhd（印度海得拉巴 1964-07-24 10:30，东经 84°55'）。
const char* kJhdIndia =
    "7\n24\n1964\n10.300000\n-5.300000\n-84.550000\n19.250000\n0.000000\n"
    "-5.500000\n-5.500000\n0\n105\nHyderabad\nIndia\n1\n1013.250000\n20.000000\n1\n";

// Parashara's Light 7+ 的 XML 存档（浦那，UTC 儒略日 + 东经为负）。
const char* kPlXml =
    "<?xml version=\"1.0\"?>\n<BirthData><BirthInfo>\n"
    "<FirstName>Bal</FirstName><LastName>Gandharva</LastName>\n"
    "<BirthDate>2410815.251389</BirthDate>\n"
    "<Longitude>-73.866667</Longitude><Latitude>18.533333</Latitude>\n"
    "<TimeZone>-5.500000</TimeZone><DST>0.000000</DST>\n"
    "<City>Pune</City><Country>India</Country>\n"
    "</BirthInfo></BirthData>\n";

}  // namespace

int main(int argc, char** argv) {
    const std::string dataDir = defaultDataDirectory(argc > 0 ? argv[0] : "");
    if (!dataDir.empty()) PlaceDatabase::instance().load(dataDir + "/cities.csv");

    // 1) JHD：定位置 18 行，时区/经度为「东经为负」的 度.分
    ChartRecord jhd;
    std::string error;
    check(ChartFile::parse(kJhdIndia, ChartFormat::Jhd, jhd, error), "JHD parses: " + error);
    check(jhd.data.year == 1964 && jhd.data.month == 7 && jhd.data.day == 24, "JHD date");
    check(jhd.data.hour == 10 && jhd.data.minute == 30, "JHD time 10.300000 -> 10:30");
    checkNear(jhd.data.latitude, 19.0 + 25.0 / 60.0, 1e-6, "JHD latitude 19.25 -> 19d25m");
    checkNear(jhd.data.longitude, 84.0 + 55.0 / 60.0, 1e-6, "JHD longitude east-negative");
    checkNear(jhd.data.timezoneHours, 5.5, 1e-6, "JHD timezone 5.300000 -> 5:30");
    check(jhd.country == "India", "JHD country");

    // 2) 现代写法（东经为正）也能通过地名纠正回来
    std::string modern = kJhdIndia;
    modern.replace(modern.find("-5.300000"), 9, "5.300000");
    modern.replace(modern.find("-84.550000"), 10, "84.550000");
    ChartRecord modernRecord;
    check(ChartFile::parse(modern, ChartFormat::Jhd, modernRecord, error),
          "east-positive JHD parses: " + error);
    checkNear(modernRecord.data.longitude, 84.0 + 55.0 / 60.0, 1e-6,
              "east-positive longitude kept east via Hyderabad");
    checkNear(modernRecord.data.timezoneHours, 5.5, 1e-6, "east-positive timezone kept east");

    // 3) PL XML：BirthDate 是 UTC 儒略日，经度是十进制度
    ChartRecord xml;
    check(ChartFile::parse(kPlXml, ChartFormat::ParasharaXml, xml, error),
          "PL XML parses: " + error);
    checkNear(xml.data.longitude, 73.866667, 1e-6, "PL XML longitude flips to east");
    checkNear(xml.data.latitude, 18.533333, 1e-6, "PL XML latitude");
    checkNear(xml.data.timezoneHours, 5.5, 1e-6, "PL XML timezone 5.5 -> 5:30");
    // 样例儒略日 2410815.251389 对应 UTC 1888-06-26 18:02，加 +5:30 后为当地 23:32。
    check(xml.data.year == 1888 && xml.data.month == 6 && xml.data.day == 26,
          "PL XML date from Julian day");
    check(xml.data.hour == 23 && xml.data.minute == 32, "PL XML local time from Julian day");
    check(xml.name == "Bal Gandharva", "PL XML name");
    check(xml.placeLabel.find("Pune") != std::string::npos, "PL XML place");

    // 4) 自有存档：序列化 → 解析 → 数值不变，岁差保留
    ChartRecord native;
    native.name = "测试盘";
    native.data.year = 1990;
    native.data.month = 1;
    native.data.day = 1;
    native.data.hour = 12;
    native.data.minute = 0;
    native.data.second = 0;
    native.data.latitude = 39.9042;
    native.data.longitude = 116.4074;
    native.data.timezoneHours = 8.0;
    native.data.daylightSaving = true;
    native.data.place = "北京";
    native.data.ayanamsa = Ayanamsa::Krishnamurti;
    native.country = "中国";
    native.placeLabel = "北京 · 中国（北京市）";
    native.timezoneId = "Asia/Shanghai";

    const std::string serialized = ChartFile::serialize(native);
    ChartRecord reloaded;
    check(ChartFile::parse(serialized, ChartFormat::JyotishStudio, reloaded, error),
          "native round trip parses: " + error);
    check(reloaded.data.year == 1990 && reloaded.data.month == 1 && reloaded.data.day == 1,
          "native date round trip");
    check(reloaded.data.hour == 12 && reloaded.data.minute == 0, "native time round trip");
    checkNear(reloaded.data.latitude, 39.9042, 1e-6, "native latitude round trip");
    checkNear(reloaded.data.longitude, 116.4074, 1e-6, "native longitude round trip");
    checkNear(reloaded.data.timezoneHours, 8.0, 1e-6, "native timezone round trip");
    check(reloaded.data.daylightSaving, "native daylight saving round trip");
    check(reloaded.data.ayanamsa == Ayanamsa::Krishnamurti, "native ayanamsa round trip");
    check(reloaded.name == "测试盘", "native name round trip");

    // 5) 导出 JHD 再读回：日期、经纬度、时区一致
    const std::string exported = ChartFile::toJhd(native);
    ChartRecord jhdBack;
    check(ChartFile::parse(exported, ChartFormat::Jhd, jhdBack, error),
          "exported JHD parses: " + error);
    check(jhdBack.data.year == 1990 && jhdBack.data.month == 1 && jhdBack.data.day == 1,
          "exported JHD date");
    check(jhdBack.data.hour == 12 && jhdBack.data.minute == 0, "exported JHD time");
    checkNear(jhdBack.data.longitude, 116.4074, 0.001, "exported JHD longitude");
    checkNear(jhdBack.data.timezoneHours, 8.0, 0.01, "exported JHD timezone");

    // 6) 星历五支：1990-01-01 12:00 北京应为周一（Somavara）
    NatalChart chart;
    chart.julianDayUT = localToJulianDayUT(native.data);
    chart.planets.resize(2);
    chart.planets[0].planet = Planet::Sun;
    chart.planets[0].siderealLongitude = 256.0;  // 约射手 16°
    chart.planets[1].planet = Planet::Moon;
    chart.planets[1].siderealLongitude = 304.6;  // 约水瓶 4.6°
    const PanchangaReport panchanga = Panchanga::compute(chart, 8.0);
    check(panchanga.vara.index == 1, "1990-01-01 is Monday (Somavara)");
    check(panchanga.varaLord == Planet::Moon, "Monday is ruled by the Moon");
    check(panchanga.tithi.index >= 0 && panchanga.tithi.index < 30, "tithi in range");
    check(panchanga.yoga.index >= 0 && panchanga.yoga.index < 27, "yoga in range");
    check(panchanga.karana.index >= 0 && panchanga.karana.index < 60, "karana in range");
    check(panchanga.nakshatra.index == Nakshatra::indexOf(304.6), "nakshatra matches Moon");
    check(!panchanga.tithi.name.empty() && !panchanga.karana.name.empty(),
          "panchanga names are filled");
    std::cout << "panchanga: tithi " << panchanga.tithi.detail << " " << panchanga.tithi.name
              << " | vara " << panchanga.vara.name << " | nakshatra " << panchanga.nakshatra.name
              << " | yoga " << panchanga.yoga.name << " | karana " << panchanga.karana.name << "\n";

    // 7) 格式自动识别
    check(ChartFile::detect(kJhdIndia, "a.jhd") == ChartFormat::Jhd, "detect JHD");
    check(ChartFile::detect(kPlXml, "a.xml") == ChartFormat::ParasharaXml, "detect PL XML");
    check(ChartFile::detect(serialized, "a.jys") == ChartFormat::JyotishStudio, "detect native");
    check(ChartFile::detect("hello world", "a.txt") == ChartFormat::Unknown, "detect unknown");

    std::cout << "chartfile_smoke OK (JHD / PL XML / native, panchanga 5 limbs)\n";
    return 0;
}
