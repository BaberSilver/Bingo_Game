#include "Game.hpp"

#include <algorithm>

namespace bingo {

Game Game::create(int boardSize, std::string name1, std::string name2, Opponent opponent) {
    std::mt19937 rng{std::random_device{}()};
    const int id      = std::uniform_int_distribution<int>(1000, 9999)(rng);
    const int starter = std::uniform_int_distribution<int>(0, 1)(rng);

    return Game(id, 1, starter, {std::move(name1), std::move(name2)},
                {Board::shuffled(boardSize, rng), Board::shuffled(boardSize, rng)}, {}, opponent);
}

Game::Game(int id, int turn, int currentPlayer, std::array<std::string, 2> names,
           std::array<Board, 2> boards, std::vector<int> picked, Opponent opponent)
    : id_(id), turn_(turn), currentPlayer_(currentPlayer),
      names_(std::move(names)), boards_(std::move(boards)), picked_(std::move(picked)),
      opponent_(opponent) {
    // A loaded game may already be finished (e.g. saved on the winning move).
    updateWinner(currentPlayer_);
}

bool Game::wasPicked(int number) const {
    return std::find(picked_.begin(), picked_.end(), number) != picked_.end();
}

PickResult Game::pick(int number) {
    if (isOver()) return PickResult::GameOver;
    const int total = boardSize() * boardSize();
    if (number < 1 || number > total) return PickResult::OutOfRange;
    if (wasPicked(number)) return PickResult::AlreadyPicked;

    picked_.push_back(number);
    for (Board& board : boards_) board.mark(number);

    const int mover = currentPlayer_;
    updateWinner(mover);
    if (!isOver()) {
        currentPlayer_ = 1 - currentPlayer_;
        ++turn_;
    }
    return PickResult::Accepted;
}

// The player who made the pick wins ties: they completed their card on their own move.
void Game::updateWinner(int mover) {
    if (boards_[mover].hasWon())          winner_ = mover;
    else if (boards_[1 - mover].hasWon()) winner_ = 1 - mover;
}

} // namespace bingo
