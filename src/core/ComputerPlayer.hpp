#pragma once
#include <random>

#include "Game.hpp"

namespace bingo {

// Chooses the computer's pick. The computer plays from its own card, like a human.
//   Easy   - any number it has not crossed out yet.
//   Normal - the number that builds its own lines fastest (and wins when it can).
//   Hard   - like Normal, but also avoids numbers that help the other card.
class ComputerPlayer {
public:
    explicit ComputerPlayer(Opponent level, unsigned seed = std::random_device{}());

    // Number to pick for `player`. Requires a game that is not over.
    int choosePick(const Game& game, int player);

private:
    Opponent     level_;
    std::mt19937 rng_;
};

} // namespace bingo
