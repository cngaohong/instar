#pragma once

#include <string>

namespace jyotish {

// 经纬度的度分秒表示与解析。纬度用 N/S，经度用 E/W，正数代表 N / E。
struct Dms {
    int degrees = 0;
    int minutes = 0;
    double seconds = 0.0;
    bool positive = true;
};

Dms splitDms(double value);

// 把十进制度数拆成度分秒后组合回小数。
double dmsToDecimal(int degrees, int minutes, double seconds, bool positive);

// 39°54'15.1"N / 116°24'26.6"E
std::string formatDms(double value, bool isLatitude, int secondDecimals = 1);

// 简短形式：39°54'N（用于状态栏等空间紧张处）
std::string formatDmsShort(double value, bool isLatitude);

// 不带半球字母的度分秒：23°43'2.7"（用于岁差等角度量）
std::string formatDmsAngle(double value, int secondDecimals = 1);

// 解析多种写法，任一种均可：
//   39.9042 / -33.8688
//   39°54'15.1"N   N39 54 15  39d54m15sN   39:54:15N   39 54 15 N
// 纬度可用 N/S，经度可用 E/W；省略半球字母时按正数处理。
bool parseDms(const std::string& text, bool isLatitude, double& value);

}  // namespace jyotish
