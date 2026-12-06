#pragma once
#include <optional>
#include <random>
#include <utility>
#include <vector>

namespace bingo {

// One player's N x N card. Numbers never change once generated; picking a
// number only marks the cell, which keeps "what was on the card" visible.
class Board {
public:
    Board() = default;
    Board(int size, std::vector<int> numbers, std::vector<bool> marked = {});

    // A card holding 1..size*size in random order.
    static Board shuffled(int size, std::mt19937& rng);

    int  size() const { return size_; }
    int  numberAt(int row, int col) const { return numbers_[index(row, col)]; }
    bool isMarked(int row, int col) const { return marked_[index(row, col)]; }

    // Row and column of `number`, if it is on this card.
    std::optional<std::pair<int, int>> find(int number) const;

    // Marks the cell holding `number`. Returns false if it is not on the card.
    bool mark(int number);

    // Rows + columns + the two diagonals that are fully marked.
    int  completedLines() const;
    bool hasWon() const { return completedLines() >= size_; }

    // True if the cell belongs to a fully marked row, column or diagonal.
    bool inCompletedLine(int row, int col) const;

    const std::vector<int>&  numbers() const { return numbers_; }
    const std::vector<bool>& marks() const { return marked_; }

private:
    int index(int row, int col) const { return row * size_ + col; }

    int               size_ = 0;
    std::vector<int>  numbers_;
    std::vector<bool> marked_;
};

} // namespace bingo
