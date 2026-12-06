#pragma once
#include <filesystem>
#include <string>
#include <vector>

namespace bingo::music {

// The player's own music lives in a per-user folder, so it survives rebuilds.
std::filesystem::path userFolder();

bool isSupportedFile(const std::filesystem::path& path);

// Supported audio files in `folder`, sorted by name.
std::vector<std::filesystem::path> filesIn(const std::filesystem::path& folder);

struct ImportResult {
    bool                  ok = false;
    std::string           message;
    std::filesystem::path added;   // the copy inside userFolder(), when ok
};

// Copies the file at `rawPath` (as typed or pasted) into the user folder after
// checking that it exists and can be decoded.
ImportResult importFile(const std::string& rawPath);

bool removeFile(const std::filesystem::path& file);

// Shows the user folder in the system file manager.
void openUserFolder();

} // namespace bingo::music
