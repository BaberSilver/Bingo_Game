#include "Board.hpp"

#include <algorithm>
#include <numeric>
#include <utility>

namespace bingo {

Board::Board(int size, std::vector<int> numbers, std::vector<bool> marked)
    : size_(size), numbers_(std::move(numbers)), marked_(std::move(marked)) {
    marked_.resize(numbers_.size(), false);
}

Board Board::shuffled(int size, std::mt19937& rng) {
    std::vector<int> numbers(static_cast<size_t>(size) * size);
    std::iota(numbers.begin(), numbers.end(), 1);
    std::shuffle(numbers.begin(), numbers.end(), rng);
    return Board(size, std::move(numbers));
}

std::optional<std::pair<int, int>> Board::find(int number) const {
    const auto it = std::find(numbers_.begin(), numbers_.end(), number);
    if (it == numbers_.end()) return std::nullopt;
    const int index = static_cast<int>(it - numbers_.begin());
    return std::pair{index / size_, index % size_};
}

bool Board::mark(int number) {
    const auto it = std::find(numbers_.begin(), numbers_.end(), number);
    if (it == numbers_.end()) return false;
    marked_[static_cast<size_t>(it - numbers_.begin())] = true;
    return true;
}

int Board::completedLines() const {
    int lines = 0;
    bool mainDiagonal = true, antiDiagonal = true;

    for (int i = 0; i < size_; ++i) {
        bool rowDone = true, colDone = true;
        for (int j = 0; j < size_; ++j) {
            rowDone = rowDone && isMarked(i, j);
            colDone = colDone && isMarked(j, i);
        }
        lines += rowDone + colDone;
        mainDiagonal = mainDiagonal && isMarked(i, i);
        antiDiagonal = antiDiagonal && isMarked(i, size_ - 1 - i);
    }
    return lines + mainDiagonal + antiDiagonal;
}

bool Board::inCompletedLine(int row, int col) const {
    auto allMarked = [&](auto cellOf) {
        for (int i = 0; i < size_; ++i) {
            const auto [r, c] = cellOf(i);
            if (!isMarked(r, c)) return false;
        }
        return true;
    };
    using Cell = std::pair<int, int>;

    if (allMarked([&](int i) { return Cell{row, i}; })) return true;
    if (allMarked([&](int i) { return Cell{i, col}; })) return true;
    if (row == col && allMarked([](int i) { return Cell{i, i}; })) return true;
    return row + col == size_ - 1 && allMarked([&](int i) { return Cell{i, size_ - 1 - i}; });
}

} // namespace bingo
