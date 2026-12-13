#pragma once

#include <string>

namespace jyotish {

// 数据目录（cities.csv 所在处）：先看可执行文件旁的 data/，再逐级向上找。
// 找不到时返回空串。
std::string defaultDataDirectory(const std::string& executablePath);

}  // namespace jyotish
