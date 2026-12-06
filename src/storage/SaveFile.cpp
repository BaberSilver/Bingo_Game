#include "SaveFile.hpp"

#include <fstream>
#include <sstream>

#include "../core/GameCodec.hpp"
#include "Paths.hpp"

namespace fs = std::filesystem;

namespace bingo::savefile {
namespace {

fs::path saveFile() { return paths::dataDir() / "savegame.txt"; }

} // namespace

void store(const Game& game) {
    std::ofstream(saveFile()) << codec::serialize(game);
}

std::optional<Game> load() {
    std::ifstream in(saveFile());
    std::ostringstream text;
    text << in.rdbuf();
    return codec::parse(text.str());
}

bool exists() {
    std::error_code ec;
    return fs::exists(saveFile(), ec);
}

void remove() {
    std::error_code ec;
    fs::remove(saveFile(), ec);
}

} // namespace bingo::savefile
