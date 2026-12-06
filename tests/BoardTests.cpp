#include <algorithm>
#include <numeric>

#include "TestHarness.hpp"
#include "core/Board.hpp"

using bingo::Board;

namespace {

// 3 x 3 card laid out 1 2 3 / 4 5 6 / 7 8 9.
Board orderedBoard() {
    std::vector<int> numbers(9);
    std::iota(numbers.begin(), numbers.end(), 1);
    return Board(3, numbers);
}

} // namespace

TEST(shuffled_board_holds_every_number_once) {
    std::mt19937 rng(1);
    const Board board = Board::shuffled(5, rng);

    std::vector<int> sorted = board.numbers();
    std::sort(sorted.begin(), sorted.end());
    std::vector<int> expected(25);
    std::iota(expected.begin(), expected.end(), 1);

    CHECK_EQ(board.size(), 5);
    CHECK(sorted == expected);
}

TEST(two_shuffled_boards_differ) {
    std::mt19937 rng(7);
    CHECK(Board::shuffled(6, rng).numbers() != Board::shuffled(6, rng).numbers());
}

TEST(mark_crosses_out_only_the_requested_number) {
    Board board = orderedBoard();
    CHECK(board.mark(5));
    CHECK(board.isMarked(1, 1));
    CHECK(!board.isMarked(0, 0));
    CHECK(!board.mark(42));
}

TEST(find_returns_row_and_column) {
    const Board board = orderedBoard();
    const auto cell = board.find(6);
    CHECK(cell.has_value());
    CHECK_EQ(cell->first, 1);
    CHECK_EQ(cell->second, 2);
    CHECK(!board.find(10).has_value());
}

TEST(completed_row_column_and_diagonals_are_counted) {
    Board board = orderedBoard();
    for (int n : {1, 2, 3}) board.mark(n);        // top row
    CHECK_EQ(board.completedLines(), 1);

    for (int n : {5, 9}) board.mark(n);            // main diagonal 1-5-9
    CHECK_EQ(board.completedLines(), 2);

    board.mark(7);                                 // anti diagonal 3-5-7
    CHECK_EQ(board.completedLines(), 3);

    board.mark(4);                                 // left column 1-4-7
    CHECK_EQ(board.completedLines(), 4);
}

TEST(board_wins_with_size_lines) {
    Board board = orderedBoard();
    for (int n : {1, 2, 3, 5, 9}) board.mark(n);   // 2 lines, 3 needed
    CHECK(!board.hasWon());
    board.mark(7);
    CHECK(board.hasWon());
}

TEST(inCompletedLine_flags_only_cells_in_finished_lines) {
    Board board = orderedBoard();
    for (int n : {1, 2, 3, 4}) board.mark(n);
    CHECK(board.inCompletedLine(0, 0));
    CHECK(board.inCompletedLine(0, 2));
    CHECK(!board.inCompletedLine(1, 0));           // marked, but its row is not finished
    CHECK(!board.inCompletedLine(2, 2));
}
