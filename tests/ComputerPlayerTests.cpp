#include <numeric>

#include "TestHarness.hpp"
#include "core/ComputerPlayer.hpp"

using namespace bingo;

namespace {

// Ordered 3 x 3 cards, computer is Player 2 (index 1) and to move, after 1 and 2 were picked.
Game gameAfterPicking1And2(Opponent level) {
    std::vector<int> numbers(9);
    std::iota(numbers.begin(), numbers.end(), 1);
    std::array<Board, 2> boards = {Board(3, numbers), Board(3, numbers)};
    for (Board& board : boards) {
        board.mark(1);
        board.mark(2);
    }
    return Game(1000, 3, 1, {"Human", "Computer"}, std::move(boards), {1, 2}, level);
}

} // namespace

TEST(easy_computer_picks_an_open_number) {
    const Game game = gameAfterPicking1And2(Opponent::Easy);
    for (unsigned seed = 0; seed < 20; ++seed) {
        ComputerPlayer computer(Opponent::Easy, seed);
        const int pick = computer.choosePick(game, 1);
        CHECK(pick >= 3 && pick <= 9);
    }
}

TEST(normal_computer_finishes_a_nearly_complete_row) {
    // 1 and 2 are crossed out, so 3 completes the top row and is the best move.
    const Game game = gameAfterPicking1And2(Opponent::Normal);
    for (unsigned seed = 0; seed < 20; ++seed) {
        ComputerPlayer computer(Opponent::Normal, seed);
        CHECK_EQ(computer.choosePick(game, 1), 3);
    }
}

TEST(hard_computer_also_picks_an_open_number) {
    const Game game = gameAfterPicking1And2(Opponent::Hard);
    ComputerPlayer computer(Opponent::Hard, 5);
    const int pick = computer.choosePick(game, 1);
    CHECK(!game.wasPicked(pick));
}

TEST(computer_takes_the_winning_move_when_there_is_one) {
    // 3 x 3: top row (1 2 3), diagonal (1 5 9) done; 7 would finish the anti diagonal.
    std::vector<int> numbers(9);
    std::iota(numbers.begin(), numbers.end(), 1);
    std::array<Board, 2> boards = {Board(3, numbers), Board(3, numbers)};
    const std::vector<int> picked = {1, 2, 3, 5, 9};
    for (Board& board : boards) {
        for (int n : picked) board.mark(n);
    }
    const Game game(1000, 6, 1, {"Human", "Computer"}, std::move(boards), picked, Opponent::Normal);

    ComputerPlayer computer(Opponent::Normal, 3);
    CHECK_EQ(computer.choosePick(game, 1), 7);
}
