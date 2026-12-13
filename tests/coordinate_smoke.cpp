#include <cmath>
#include <cstdlib>
#include <iostream>
#include <string>

#include "core/Coordinate.h"

using namespace jyotish;

namespace {

void check(bool condition, const std::string& message) {
    if (!condition) {
        std::cerr << "coordinate_smoke FAILED: " << message << "\n";
        std::abort();
    }
}

void checkNear(double actual, double expected, double tolerance, const std::string& message) {
    if (std::fabs(actual - expected) > tolerance) {
        std::cerr << "coordinate_smoke FAILED: " << message << " (expected " << expected
                  << ", got " << actual << ")\n";
        std::abort();
    }
}

void testSplit() {
    const Dms beijing = splitDms(39.9042);
    check(beijing.degrees == 39, "degrees part");
    check(beijing.minutes == 54, "minutes part");
    checkNear(beijing.seconds, 15.12, 0.05, "seconds part");
    check(beijing.positive, "north hemisphere");

    const Dms sydney = splitDms(-33.8688);
    check(sydney.degrees == 33, "negative degrees are absolute");
    check(!sydney.positive, "south hemisphere");

    checkNear(dmsToDecimal(39, 54, 15.12, true), 39.9042, 1e-4, "dms to decimal");
    checkNear(dmsToDecimal(33, 52, 7.68, false), -33.8688, 1e-4, "negative dms to decimal");
}

void testFormat() {
    const std::string lat = formatDms(39.9042, true);
    check(lat.find("39") == 0, "latitude starts with degrees");
    check(lat.find('N') != std::string::npos, "latitude hemisphere letter");
    check(lat.find("54'") != std::string::npos, "latitude minutes");
    check(lat.find('\xB0') != std::string::npos, "degree sign present");

    const std::string south = formatDms(-33.8688, true);
    check(south.find('S') != std::string::npos, "southern latitude uses S");

    const std::string west = formatDms(-74.0060, false);
    check(west.find('W') != std::string::npos, "western longitude uses W");

    const std::string east = formatDms(116.4074, false);
    check(east.find('E') != std::string::npos, "eastern longitude uses E");

    const std::string shortForm = formatDmsShort(39.9042, true);
    check(shortForm.find("39") == 0 && shortForm.find('N') != std::string::npos,
          "short form keeps degrees and hemisphere");
}

void testParse() {
    double value = 0.0;

    check(parseDms("39.9042", true, value), "decimal latitude parses");
    checkNear(value, 39.9042, 1e-6, "decimal latitude value");

    check(parseDms("-33.8688", true, value), "negative decimal parses");
    checkNear(value, -33.8688, 1e-6, "negative decimal value");

    check(parseDms("39\xC2\xB0" "54'15.1\"N", true, value), "dms with symbols parses");
    checkNear(value, 39.9042, 1e-3, "dms with symbols value");

    check(parseDms("33d52m8sS", true, value), "compact d/m/s form parses");
    checkNear(value, -33.8688, 1e-3, "compact southern value");

    check(parseDms("N39 54 15", true, value), "leading hemisphere letter parses");
    checkNear(value, 39.9042, 1e-3, "leading hemisphere value");

    check(parseDms("116:24:27E", false, value), "colon separated longitude parses");
    checkNear(value, 116.4075, 1e-3, "colon longitude value");

    check(parseDms("74 0 22 W", false, value), "spaced western longitude parses");
    checkNear(value, -74.0061, 1e-3, "western longitude value");

    // 非法输入必须被拒绝，而不是给出一个看似合理的数字。
    check(!parseDms("", true, value), "empty text rejected");
    check(!parseDms("39 70 00", true, value), "minutes >= 60 rejected");
    check(!parseDms("39 50 61", true, value), "seconds >= 60 rejected");
    check(!parseDms("95", true, value), "latitude beyond 90 rejected");
    check(!parseDms("200", false, value), "longitude beyond 180 rejected");
    check(!parseDms("abc", true, value), "non numeric text rejected");

    // 边界值
    check(parseDms("90N", true, value) && std::fabs(value - 90.0) < 1e-9, "north pole accepted");
    check(parseDms("180W", false, value) && std::fabs(value + 180.0) < 1e-9, "antimeridian accepted");
    check(parseDms("0", true, value) && std::fabs(value) < 1e-12, "equator accepted");
}

void testRoundTrip() {
    const double samples[] = {0.0, 12.5, 39.9042, 51.5074, 64.1466, 89.9999, -33.8688, -0.1807};
    for (double sample : samples) {
        const std::string text = formatDms(sample, true);
        double parsed = 0.0;
        check(parseDms(text, true, parsed), "formatted latitude re-parses: " + text);
        checkNear(parsed, sample, 1e-3, "round trip within one thousandth of a degree: " + text);
    }
}

}  // namespace

int main() {
    testSplit();
    testFormat();
    testParse();
    testRoundTrip();
    std::cout << "coordinate_smoke OK (DMS split/format/parse, edge cases rejected)\n";
    return 0;
}
