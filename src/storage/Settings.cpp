#include "Settings.hpp"

#include <algorithm>
#include <fstream>
#include <sstream>

#include "Paths.hpp"

namespace bingo {
namespace {

std::filesystem::path settingsFile() { return paths::dataDir() / "settings.txt"; }

int clampInt(int value, int low, int high) { return std::clamp(value, low, high); }

} // namespace

Settings Settings::load() {
    Settings s;
    std::ifstream in(settingsFile());
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream parts(line);
        std::string key;
        int value = 0;
        if (!(std::getline(parts, key, '=') >> value)) continue;

        if (key == "inputMode")         s.inputMode = static_cast<InputMode>(clampInt(value, 0, 2));
        else if (key == "masterVolume") s.masterVolume = clampInt(value, 0, 100);
        else if (key == "musicVolume")  s.musicVolume = clampInt(value, 0, 100);
        else if (key == "sfxVolume")    s.sfxVolume = clampInt(value, 0, 100);
        else if (key == "musicEnabled") s.musicEnabled = value != 0;
        else if (key == "musicTrack")   s.musicTrack = clampInt(value, 0, 999);
    }
    return s;
}

void Settings::save() const {
    std::ofstream out(settingsFile());
    out << "inputMode=" << static_cast<int>(inputMode) << '\n'
        << "masterVolume=" << masterVolume << '\n'
        << "musicVolume=" << musicVolume << '\n'
        << "sfxVolume=" << sfxVolume << '\n'
        << "musicEnabled=" << (musicEnabled ? 1 : 0) << '\n'
        << "musicTrack=" << musicTrack << '\n';
}

} // namespace bingo
