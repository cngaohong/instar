#pragma once

#include <string>

namespace jyotish {

// 从可执行文件路径出发查找随程序分发的 ephe 目录；
// 找到 sepl_18.se1 时返回其绝对路径，否则返回空字符串（表示回退到内置 Moshier 星历）。
std::string defaultEphemerisPath(const std::string& executablePath);

}  // namespace jyotish
