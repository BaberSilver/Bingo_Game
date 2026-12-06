#pragma once
#include <array>
#include <optional>
#include <random>
#include <string>
#include <vector>

#include "Board.hpp"

namespace bingo {

constexpr int kMinBoardSize = 3;
constexpr int kMaxBoardSize = 10;

// Who plays as Player 2. The computer always takes that seat.
enum class Opponent { Human, Easy, Normal, Hard };

enum class PickResult { Accepted, AlreadyPicked, OutOfRange, GameOver };

// Rules and state of one match. Contains no I/O, so it is easy to save,
// load and reason about.
class Game {
public:
    // Fresh match: random cards, random starting player.
    static Game create(int boardSize, std::string name1, std::string name2,
                       Opponent opponent = Opponent::Human);

    // Rebuild a match from saved data (see SaveFile).
    Game(int id, int turn, int currentPlayer, std::array<std::string, 2> names,
         std::array<Board, 2> boards, std::vector<int> picked,
         Opponent opponent = Opponent::Human);

    PickResult pick(int number);

    int  id() const { return id_; }
    int  turn() const { return turn_; }                 // 1-based, counts picks made + 1
    int  currentPlayer() const { return currentPlayer_; }
    int  boardSize() const { return boards_[0].size(); }
    bool isOver() const { return winner_.has_value(); }
    std::optional<int> winner() const { return winner_; }
    Opponent opponent() const { return opponent_; }
    bool isComputerTurn() const { return opponent_ != Opponent::Human && currentPlayer_ == 1 && !isOver(); }
    bool wasPicked(int number) const;
    int  lastPicked() const { return picked_.empty() ? 0 : picked_.back(); }

    const std::string& name(int player) const { return names_[player]; }
    const Board&       board(int player) const { return boards_[player]; }
    const std::vector<int>& picked() const { return picked_; }

private:
    void updateWinner(int mover);

    int                      id_;
    int                      turn_;
    int                      currentPlayer_;
    std::array<std::string, 2> names_;
    std::array<Board, 2>     boards_;
    std::vector<int>         picked_;
    Opponent                 opponent_;
    std::optional<int>       winner_;
};

} // namespace bingo
