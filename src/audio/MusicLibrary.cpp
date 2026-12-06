#include "MusicLibrary.hpp"

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdlib>

#include <SFML/Audio/Music.hpp>

#include "../storage/Paths.hpp"

namespace fs = std::filesystem;

namespace bingo::music {
namespace {

constexpr std::array<const char*, 4> kExtensions = {".ogg", ".wav", ".flac", ".mp3"};
constexpr std::uintmax_t kMaxBytes = 200ull * 1024 * 1024;

std::string trim(std::string text) {
    const auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    text.erase(text.begin(), std::find_if(text.begin(), text.end(), notSpace));
    text.erase(std::find_if(text.rbegin(), text.rend(), notSpace).base(), text.end());
    return text;
}

// Accepts paths as typed, quoted, or pasted from a file manager ("file:///home/me/my%20song.ogg").
std::string cleanPath(std::string text) {
    text = trim(std::move(text));
    if (text.size() >= 2 && (text.front() == '"' || text.front() == '\'') && text.back() == text.front()) {
        text = text.substr(1, text.size() - 2);
    }
    if (text.rfind("file://", 0) == 0) {
        text.erase(0, 7);
        std::string decoded;
        for (size_t i = 0; i < text.size(); ++i) {
            if (text[i] == '%' && i + 2 < text.size() && std::isxdigit(static_cast<unsigned char>(text[i + 1])) &&
                std::isxdigit(static_cast<unsigned char>(text[i + 2]))) {
                decoded.push_back(static_cast<char>(std::stoi(text.substr(i + 1, 2), nullptr, 16)));
                i += 2;
            } else {
                decoded.push_back(text[i]);
            }
        }
        text = decoded;
#ifdef _WIN32
        if (text.size() > 2 && text[0] == '/' && text[2] == ':') text.erase(0, 1);   // /C:/music -> C:/music
#endif
    }
    return trim(std::move(text));
}

void runShell(const std::string& command) {
    [[maybe_unused]] const int status = std::system(command.c_str());   // best effort: nothing to do if it fails
}

// A name that does not clash with a file already in `folder`.
fs::path uniqueTarget(const fs::path& folder, const fs::path& name) {
    fs::path target = folder / name;
    for (int copy = 2; fs::exists(target); ++copy) {
        target = folder / (name.stem().string() + " (" + std::to_string(copy) + ")" + name.extension().string());
    }
    return target;
}

} // namespace

fs::path userFolder() {
    const fs::path folder = paths::dataDir() / "music";
    std::error_code ec;
    fs::create_directories(folder, ec);
    return folder;
}

bool isSupportedFile(const fs::path& path) {
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return std::find(kExtensions.begin(), kExtensions.end(), extension) != kExtensions.end();
}

std::vector<fs::path> filesIn(const fs::path& folder) {
    std::vector<fs::path> files;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(folder, ec)) {
        if (entry.is_regular_file(ec) && isSupportedFile(entry.path())) files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());
    return files;
}

ImportResult importFile(const std::string& rawPath) {
    const fs::path source = cleanPath(rawPath);
    std::error_code ec;

    if (source.empty()) return {false, "Type or paste the full path of a music file first", {}};
    if (!fs::is_regular_file(source, ec)) return {false, "No file found at that path", {}};
    if (!isSupportedFile(source)) return {false, "Use an .ogg, .wav, .flac or .mp3 file", {}};
    if (fs::file_size(source, ec) > kMaxBytes) return {false, "That file is too large (200 MB limit)", {}};

    sf::Music probe;   // make sure SFML can really decode it before keeping a copy
    if (!probe.openFromFile(source)) return {false, "SFML could not read that audio file", {}};

    const fs::path target = uniqueTarget(userFolder(), source.filename());
    fs::copy_file(source, target, ec);
    if (ec) return {false, "Could not copy the file: " + ec.message(), {}};
    return {true, "Added " + target.stem().string(), target};
}

bool removeFile(const fs::path& file) {
    std::error_code ec;
    return fs::remove(file, ec);
}

void openUserFolder() {
    const std::string folder = userFolder().string();
#if defined(_WIN32)
    if (folder.find('"') == std::string::npos) runShell("explorer \"" + folder + "\"");
#else
    // Single-quote the path for the shell; a quote inside it is escaped.
    std::string quoted = "'";
    for (char c : folder) quoted += c == '\'' ? std::string("'\\''") : std::string(1, c);
    quoted += "'";
    #if defined(__APPLE__)
    runShell("open " + quoted + " &");
    #else
    runShell("xdg-open " + quoted + " >/dev/null 2>&1 &");
    #endif
#endif
}

} // namespace bingo::music
