#pragma once
#include <optional>
#include <string>

#include "Game.hpp"

namespace bingo::codec {

// Plain-text form of a match, used for save files and for sending a game over
// the network. parse() returns nothing for damaged or out-of-range data.
std::string                serialize(const Game& game);
std::optional<Game>        parse(const std::string& text);

} // namespace bingo::codec
