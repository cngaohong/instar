#include "core/EphemerisPath.h"

#include "core/PlatformPath.h"

#include <filesystem>

namespace jyotish {

std::string defaultEphemerisPath(const std::string& executablePath) {
    // 目录名允许含中文/空格：内部走宽字符路径，返回本地 ANSI 编码给 Swiss Ephemeris 的 fopen 用。
    return searchUpFromExecutable(
        executablePath, 4, [](const std::filesystem::path& dir) -> std::filesystem::path {
            const std::filesystem::path candidate = dir / "ephe";
            std::error_code ec;
            if (std::filesystem::is_regular_file(candidate / "sepl_18.se1", ec)) return candidate;
            return std::filesystem::path();
        });
}

}  // namespace jyotish
