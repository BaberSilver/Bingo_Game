#include "Paths.hpp"

#include <cstdlib>
#include <vector>

#if defined(_WIN32)
    #ifndef NOMINMAX
        #define NOMINMAX
    #endif
    #include <windows.h>
#elif defined(__APPLE__)
    #include <mach-o/dyld.h>
#endif

namespace fs = std::filesystem;

namespace bingo::paths {
namespace {

std::string envOr(const char* name, const std::string& fallback = {}) {
    const char* value = std::getenv(name);
    return value ? value : fallback;
}

fs::path executableDir() {
    std::error_code ec;
#if defined(_WIN32)
    wchar_t buffer[MAX_PATH];
    const DWORD length = GetModuleFileNameW(nullptr, buffer, MAX_PATH);
    if (length > 0) return fs::path(std::wstring(buffer, length)).parent_path();
#elif defined(__APPLE__)
    char buffer[4096];
    uint32_t size = sizeof(buffer);
    if (_NSGetExecutablePath(buffer, &size) == 0) return fs::weakly_canonical(buffer, ec).parent_path();
#else
    const fs::path self = fs::read_symlink("/proc/self/exe", ec);
    if (!ec) return self.parent_path();
#endif
    return fs::current_path(ec);
}

} // namespace

fs::path dataDir() {
    fs::path base;
#if defined(_WIN32)
    base = envOr("APPDATA", ".");
#elif defined(__APPLE__)
    base = fs::path(envOr("HOME", ".")) / "Library" / "Application Support";
#else
    const std::string xdg = envOr("XDG_DATA_HOME");
    base = xdg.empty() ? fs::path(envOr("HOME", ".")) / ".local" / "share" : fs::path(xdg);
#endif
    const fs::path dir = base / "BingoGame";
    std::error_code ec;
    fs::create_directories(dir, ec);
    return dir;
}

namespace {

fs::path locateAsset(const std::string& name, bool wantFolder) {
    std::vector<fs::path> roots = {
        executableDir() / "assets",
        executableDir() / ".." / "assets",
        fs::path("assets"),
    };
#ifdef BINGO_SOURCE_ASSET_DIR
    roots.emplace_back(BINGO_SOURCE_ASSET_DIR);
#endif
    for (const fs::path& root : roots) {
        std::error_code ec;
        const fs::path candidate = root / name;
        if (wantFolder ? fs::is_directory(candidate, ec) : fs::exists(candidate, ec)) return candidate;
    }
    return {};
}

} // namespace

fs::path findAsset(const std::string& fileName) { return locateAsset(fileName, false); }

fs::path findAssetFolder(const std::string& folderName) { return locateAsset(folderName, true); }

} // namespace bingo::paths
