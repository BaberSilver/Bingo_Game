#pragma once
#include <optional>

#include "../core/Game.hpp"

namespace bingo::savefile {

// One resumable match, stored as plain text in the user data folder.
void                store(const Game& game);
std::optional<Game> load();
bool                exists();
void                remove();

} // namespace bingo::savefile
