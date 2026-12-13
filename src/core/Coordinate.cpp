#include "core/Coordinate.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <vector>

namespace jyotish {

namespace {

bool isSeparator(char c) {
    switch (c) {
        case '\xC2':  // UTF-8 度数符号的首字节（°）
            return true;
        case '\xB0':
        case '\'':
        case '"':
        case ':':
        case ',':
        case 'd':
        case 'D':
        case 'm':
        case 'M':
        case 's':
        case 'S':
        case ' ':
        case '\t':
        case '\xA0':
            return true;
        default:
            return false;
    }
}

std::string trim(const std::string& text) {
    std::size_t begin = 0;
    std::size_t end = text.size();
    while (begin < end && std::isspace(static_cast<unsigned char>(text[begin]))) ++begin;
    while (end > begin && std::isspace(static_cast<unsigned char>(text[end - 1]))) --end;
    return text.substr(begin, end - begin);
}

}  // namespace

Dms splitDms(double value) {
    Dms result;
    result.positive = value >= 0.0;
    const double absolute = std::fabs(value);
    result.degrees = static_cast<int>(std::floor(absolute));
    const double restMinutes = (absolute - result.degrees) * 60.0;
    result.minutes = static_cast<int>(std::floor(restMinutes));
    result.seconds = (restMinutes - result.minutes) * 60.0;
    return result;
}

double dmsToDecimal(int degrees, int minutes, double seconds, bool positive) {
    const double value = std::fabs(static_cast<double>(degrees)) +
                         std::fabs(static_cast<double>(minutes)) / 60.0 +
                         std::fabs(seconds) / 3600.0;
    return positive ? value : -value;
}

std::string formatDms(double value, bool isLatitude, int secondDecimals) {
    if (secondDecimals < 0) secondDecimals = 0;
    Dms dms = splitDms(value);

    const double scale = std::pow(10.0, secondDecimals);
    double seconds = std::round(dms.seconds * scale) / scale;
    int degrees = dms.degrees;
    int minutes = dms.minutes;
    if (seconds >= 60.0) {
        seconds -= 60.0;
        ++minutes;
    }
    if (minutes >= 60) {
        minutes -= 60;
        ++degrees;
    }

    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%d\xC2\xB0%02d'%.*f\"%c", degrees, minutes,
                  secondDecimals, seconds,
                  isLatitude ? (dms.positive ? 'N' : 'S') : (dms.positive ? 'E' : 'W'));
    return std::string(buffer);
}

std::string formatDmsShort(double value, bool isLatitude) {
    Dms dms = splitDms(value);
    int degrees = dms.degrees;
    int minutes = static_cast<int>(std::lround(dms.seconds / 60.0));
    if (minutes >= 60) {
        minutes -= 60;
        ++degrees;
    }
    char buffer[32];
    std::snprintf(buffer, sizeof(buffer), "%d\xC2\xB0%02d'%c", degrees, minutes,
                  isLatitude ? (dms.positive ? 'N' : 'S') : (dms.positive ? 'E' : 'W'));
    return std::string(buffer);
}

std::string formatDmsAngle(double value, int secondDecimals) {
    if (secondDecimals < 0) secondDecimals = 0;
    Dms dms = splitDms(value);
    const double scale = std::pow(10.0, secondDecimals);
    double seconds = std::round(dms.seconds * scale) / scale;
    int degrees = dms.degrees;
    int minutes = dms.minutes;
    if (seconds >= 60.0) {
        seconds -= 60.0;
        ++minutes;
    }
    if (minutes >= 60) {
        minutes -= 60;
        ++degrees;
    }
    char buffer[64];
    std::snprintf(buffer, sizeof(buffer), "%s%d\xC2\xB0%02d'%.*f\"", dms.positive ? "" : "-",
                  degrees, minutes, secondDecimals, seconds);
    return std::string(buffer);
}

bool parseDms(const std::string& text, bool isLatitude, double& value) {
    std::string work = trim(text);
    if (work.empty()) return false;

    bool positive = true;
    bool hasHemisphere = false;
    auto consumeHemisphere = [&](char c) -> bool {
        const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        if (upper == 'N' || upper == 'E') {
            positive = true;
            hasHemisphere = true;
            return true;
        }
        if (upper == 'S' || upper == 'W') {
            positive = false;
            hasHemisphere = true;
            return true;
        }
        return false;
    };

    if (consumeHemisphere(work.front())) {
        work.erase(work.begin());
    } else if (consumeHemisphere(work.back())) {
        work.pop_back();
    }

    std::string cleaned;
    cleaned.reserve(work.size());
    for (std::size_t i = 0; i < work.size(); ++i) {
        const char c = work[i];
        if (c == '\xC2' && i + 1 < work.size() && static_cast<unsigned char>(work[i + 1]) == 0xB0) {
            cleaned.push_back(' ');
            ++i;
            continue;
        }
        cleaned.push_back(isSeparator(c) ? ' ' : c);
    }

    std::vector<double> numbers;
    const char* cursor = cleaned.c_str();
    while (*cursor != '\0') {
        while (*cursor != '\0' && std::isspace(static_cast<unsigned char>(*cursor))) ++cursor;
        if (*cursor == '\0') break;
        char* end = nullptr;
        const double parsed = std::strtod(cursor, &end);
        if (end == cursor) return false;
        numbers.push_back(parsed);
        cursor = end;
        if (numbers.size() > 3) return false;
    }
    if (numbers.empty()) return false;

    double result = 0.0;
    if (numbers.size() == 1) {
        result = numbers[0];
        if (hasHemisphere) result = std::fabs(result) * (positive ? 1.0 : -1.0);
    } else {
        const double degrees = std::fabs(numbers[0]);
        const double minutes = numbers.size() > 1 ? std::fabs(numbers[1]) : 0.0;
        const double seconds = numbers.size() > 2 ? std::fabs(numbers[2]) : 0.0;
        if (minutes >= 60.0 || seconds >= 60.0) return false;
        bool signPositive = numbers[0] >= 0.0;
        if (hasHemisphere) signPositive = positive;
        result = degrees + minutes / 60.0 + seconds / 3600.0;
        if (!signPositive) result = -result;
    }

    const double limit = isLatitude ? 90.0 : 180.0;
    if (std::fabs(result) > limit) return false;
    value = result;
    return true;
}

}  // namespace jyotish
