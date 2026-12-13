#include "core/PlatformPath.h"

#include <exception>

#ifdef _WIN32
#include <windows.h>
#endif

namespace jyotish {

namespace {

#ifdef _WIN32

// 当前进程的 exe 完整路径（UTF-16）；失败返回空。
std::wstring executablePathWide() {
    std::wstring buffer(32768, L'\0');
    const DWORD length =
        GetModuleFileNameW(nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
    if (length == 0 || length >= buffer.size()) return std::wstring();
    buffer.resize(static_cast<std::size_t>(length));
    return buffer;
}

// 本地代码页（GBK 等）字节串 → 宽字符。
std::wstring localToWide(const std::string& text) {
    if (text.empty()) return std::wstring();
    const int need = MultiByteToWideChar(CP_ACP, 0, text.c_str(),
                                         static_cast<int>(text.size()), nullptr, 0);
    if (need <= 0) return std::wstring();
    std::wstring out(static_cast<std::size_t>(need), L'\0');
    MultiByteToWideChar(CP_ACP, 0, text.c_str(), static_cast<int>(text.size()), out.data(), need);
    return out;
}

#endif

}  // namespace

std::string pathToLocalAnsi(const std::wstring& widePath) {
    if (widePath.empty()) return std::string();
#ifdef _WIN32
    const int need = WideCharToMultiByte(CP_ACP, 0, widePath.c_str(),
                                         static_cast<int>(widePath.size()), nullptr, 0, nullptr,
                                         nullptr);
    if (need <= 0) return std::string();
    std::string out(static_cast<std::size_t>(need), '\0');
    WideCharToMultiByte(CP_ACP, 0, widePath.c_str(), static_cast<int>(widePath.size()), out.data(),
                        need, nullptr, nullptr);
    return out;
#else
    try {
        return std::filesystem::path(widePath).string();
    } catch (const std::exception&) {
        return std::string();
    }
#endif
}

std::string searchUpFromDirectory(const std::filesystem::path& startDirectory, int maxDepth,
                                  const PathMatch& match) {
    if (!match || maxDepth <= 0) return std::string();
    try {
        std::filesystem::path dir = startDirectory;
        for (int depth = 0; depth < maxDepth && !dir.empty(); ++depth) {
            const std::filesystem::path hit = match(dir);
            if (!hit.empty()) return pathToLocalAnsi(hit.wstring());
            const std::filesystem::path parent = dir.parent_path();
            if (parent == dir) break;
            dir = parent;
        }
    } catch (const std::exception&) {
        return std::string();
    } catch (...) {
        return std::string();
    }
    return std::string();
}

std::string searchUpFromExecutable(const std::string& executablePath, int maxDepth,
                                   const PathMatch& match) {
    if (!match || maxDepth <= 0) return std::string();
    std::filesystem::path dir;
    try {
        std::filesystem::path exe;
#ifdef _WIN32
        const std::wstring wide = executablePathWide();
        if (!wide.empty()) {
            exe = std::filesystem::path(wide);
        } else if (!executablePath.empty()) {
            const std::wstring fallback = localToWide(executablePath);
            if (!fallback.empty()) exe = std::filesystem::path(fallback);
        }
#else
        if (!executablePath.empty()) exe = std::filesystem::path(executablePath);
#endif
        if (exe.empty()) return std::string();

        std::error_code ec;
        const std::filesystem::path canonical = std::filesystem::weakly_canonical(exe, ec);
        dir = (ec ? exe : canonical).parent_path();
    } catch (const std::exception&) {
        return std::string();
    } catch (...) {
        return std::string();
    }
    return searchUpFromDirectory(dir, maxDepth, match);
}

}  // namespace jyotish
