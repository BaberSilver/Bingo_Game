#pragma once
#include <filesystem>
#include <string>

namespace bingo::paths {

// Per-user writable folder (saves, scores, settings). Created on first use.
//   Windows: %APPDATA%\BingoGame   macOS: ~/Library/Application Support/BingoGame
//   Linux/other: $XDG_DATA_HOME/BingoGame or ~/.local/share/BingoGame
std::filesystem::path dataDir();

// Finds a bundled asset (font, ...) next to the executable, in ./assets,
// or in the source tree. Returns an empty path if nothing matches.
std::filesystem::path findAsset(const std::string& fileName);

// Same search for a folder such as "music" or "sounds". Empty if it does not exist.
std::filesystem::path findAssetFolder(const std::string& folderName);

} // namespace bingo::paths
