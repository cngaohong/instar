#include "core/DataPath.h"

#include "core/PlatformPath.h"

#include <filesystem>

namespace jyotish {

std::string defaultDataDirectory(const std::string& executablePath) {
    // 先看 exe 旁的 data/，再看该目录本身是否就是数据目录，然后逐级向上找。
    return searchUpFromExecutable(
        executablePath, 5, [](const std::filesystem::path& dir) -> std::filesystem::path {
            std::error_code ec;
            const std::filesystem::path nested = dir / "data";
            if (std::filesystem::is_regular_file(nested / "cities.csv", ec)) return nested;
            if (std::filesystem::is_regular_file(dir / "cities.csv", ec)) return dir;
            return std::filesystem::path();
        });
}

}  // namespace jyotish
