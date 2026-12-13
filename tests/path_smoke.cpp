// 分发路径回归测试：程序被拷到含中文/空格的目录（例如别人电脑上的「桌面\星盘 v1」）时，
// 仍要能找到随程序分发的 ephe 与 data 目录，并且返回的本地编码路径能被 fopen 打开。
// 之前的实现把 argv[0] 的 GBK 字节直接喂给 std::filesystem::path（按 UTF-8 解释），
// 在中文路径下抛 "Cannot convert character sequence" 直接终止进程。

#include "core/DataPath.h"
#include "core/EphemerisPath.h"
#include "core/PlatformPath.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace fs = std::filesystem;

namespace {

int failures = 0;

void check(bool ok, const std::string& what) {
    if (!ok) {
        std::cerr << "FAIL: " << what << "\n";
        ++failures;
    }
}

// 用本地 ANSI 路径直接 fopen：这正是 Swiss Ephemeris 内部打开 .se1 的方式。
bool readable(const std::string& ansiPath) {
    std::FILE* file = std::fopen(ansiPath.c_str(), "rb");
    if (!file) return false;
    std::fclose(file);
    return true;
}

}  // namespace

int main() {
#ifdef _WIN32
    const fs::path root = fs::temp_directory_path() / fs::path(L"instar 分发测试") /
                          fs::path(L"星盘 v1");
#else
    const fs::path root =
        fs::temp_directory_path() / fs::path("instar 分发测试") / fs::path("星盘 v1");
#endif
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "ephe", ec);
    fs::create_directories(root / "data", ec);
    {
        std::ofstream(root / "ephe" / "sepl_18.se1") << "placeholder\n";
        std::ofstream(root / "data" / "cities.csv") << "name,lat\n";
    }

    // 模拟「程序被放在很深的子目录里」：从两层深的子目录向上找。
#ifdef _WIN32
    const fs::path deep = root / fs::path(L"子目录 a") / fs::path(L"子目录 b");
#else
    const fs::path deep = root / fs::path("子目录 a") / fs::path("子目录 b");
#endif
    fs::create_directories(deep, ec);
    check(fs::is_directory(deep, ec), "创建含中文的临时目录");

    const auto epheMatch = [](const fs::path& dir) -> fs::path {
        const fs::path candidate = dir / "ephe";
        std::error_code inner;
        if (fs::is_regular_file(candidate / "sepl_18.se1", inner)) return candidate;
        return fs::path();
    };
    const auto dataMatch = [](const fs::path& dir) -> fs::path {
        std::error_code inner;
        const fs::path nested = dir / "data";
        if (fs::is_regular_file(nested / "cities.csv", inner)) return nested;
        return fs::path();
    };

    const std::string ephe = jyotish::searchUpFromDirectory(deep, 4, epheMatch);
    check(!ephe.empty(), "向上 4 层能找到 ephe 目录");
    check(readable(ephe + "/sepl_18.se1"), "ephe 路径能被 fopen 打开（本地编码）");

    const std::string data = jyotish::searchUpFromDirectory(deep, 4, dataMatch);
    check(!data.empty(), "向上 4 层能找到 data 目录");
    check(readable(data + "/cities.csv"), "data 路径能被 fopen 打开（本地编码）");

    // 层数不够时应老实返回空串，而不是硬报错。
    check(jyotish::searchUpFromDirectory(deep, 1, epheMatch).empty(), "层数不足时返回空串");

    // 默认入口（走真实 exe 路径）也必须不抛异常。
    const std::string exeEphe = jyotish::defaultEphemerisPath("");
    const std::string exeData = jyotish::defaultDataDirectory("");
    if (!exeEphe.empty()) {
        check(readable(exeEphe + "/sepl_18.se1"), "exe 同级 ephe 可读");
    }
    if (!exeData.empty()) {
        check(readable(exeData + "/cities.csv"), "exe 同级 data 可读");
    }

    fs::remove_all(root, ec);
    if (failures != 0) {
        std::cerr << failures << " 项失败\n";
        return 1;
    }
    std::cout << "path_smoke: 中文/空格路径下的分发目录定位正常\n";
    return 0;
}
