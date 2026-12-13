#pragma once

#include <filesystem>
#include <functional>
#include <string>

namespace jyotish {

// 命中判定：返回非空路径即表示在这个目录里找到了想要的东西。
using PathMatch = std::function<std::filesystem::path(const std::filesystem::path&)>;

// 从 startDirectory 起逐级向上最多 maxDepth 层，结果按本地 ANSI 编码返回
// （Windows 下 fopen / ifstream 可直接打开含中文的路径）。
std::string searchUpFromDirectory(const std::filesystem::path& startDirectory, int maxDepth,
                                  const PathMatch& match);

// 从可执行文件所在目录出发，逐级向上最多 maxDepth 层，把每层目录交给 match 检查；
// match 返回非空路径即作为结果返回（返回时转成本地 ANSI 编码）。
//
// Windows 下优先用 GetModuleFileNameW 取真实路径：argv[0] 是本地代码页字节，
// 若目录名含中文，直接喂给 std::filesystem::path 会被当成 UTF-8 而抛
// "Cannot convert character sequence"。这里全程走宽字符路径，并吞掉所有异常。
// 找不到或任何编码问题都只返回空串，绝不抛出。
std::string searchUpFromExecutable(const std::string& executablePath, int maxDepth,
                                   const PathMatch& match);

// 宽字符路径 → 本地 ANSI 字节串（Windows 下是系统代码页，中文系统即 GBK）。
std::string pathToLocalAnsi(const std::wstring& widePath);

}  // namespace jyotish
