#include "ComputerPlayer.hpp"

#include <algorithm>
#include <limits>
#include <vector>

namespace bingo {
namespace {

// How many cells are already marked in each line of a card.
struct LineMarks {
    std::vector<int> rows, cols;
    int diagonal = 0, antiDiagonal = 0;
};

LineMarks countMarks(const Board& board) {
    const int n = board.size();
    LineMarks marks{std::vector<int>(n, 0), std::vector<int>(n, 0)};
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (!board.isMarked(r, c)) continue;
            ++marks.rows[r];
            ++marks.cols[c];
            if (r == c) ++marks.diagonal;
            if (r + c == n - 1) ++marks.antiDiagonal;
        }
    }
    return marks;
}

// What crossing out one cell would do to that card.
struct Effect {
    double progress = 0.0;   // fuller lines are worth much more than empty ones
    int    linesCompleted = 0;
};

Effect effectOf(const Board& board, const LineMarks& marks, int row, int col) {
    const int n = board.size();
    Effect effect;
    auto addLine = [&](int markedInLine) {
        effect.progress += (markedInLine + 1) * (markedInLine + 1);
        effect.linesCompleted += markedInLine == n - 1;
    };
    addLine(marks.rows[row]);
    addLine(marks.cols[col]);
    if (row == col) addLine(marks.diagonal);
    if (row + col == n - 1) addLine(marks.antiDiagonal);
    return effect;
}

constexpr double kDefenseWeight  = 0.6;
constexpr double kWinsForOpponent = -1e6;   // never hand the other card the win
constexpr double kWinsForMe       = 1e6;

} // namespace

ComputerPlayer::ComputerPlayer(Opponent level, unsigned seed) : level_(level), rng_(seed) {}

int ComputerPlayer::choosePick(const Game& game, int player) {
    const Board& mine   = game.board(player);
    const Board& theirs = game.board(1 - player);
    const int n = mine.size();

    // Every number still open on the computer's own card.
    std::vector<int> open;
    for (int r = 0; r < n; ++r) {
        for (int c = 0; c < n; ++c) {
            if (!mine.isMarked(r, c)) open.push_back(mine.numberAt(r, c));
        }
    }
    if (level_ == Opponent::Easy || level_ == Opponent::Human) {
        return open[std::uniform_int_distribution<size_t>(0, open.size() - 1)(rng_)];
    }

    const LineMarks myMarks = countMarks(mine), theirMarks = countMarks(theirs);
    const double defense = level_ == Opponent::Hard ? kDefenseWeight : 0.0;

    std::vector<int> best;
    double bestScore = std::numeric_limits<double>::lowest();
    for (int number : open) {
        const auto [mr, mc] = *mine.find(number);
        const auto [tr, tc] = *theirs.find(number);
        const Effect mineEffect = effectOf(mine, myMarks, mr, mc);
        const Effect theirEffect = effectOf(theirs, theirMarks, tr, tc);

        double score = mineEffect.progress - defense * theirEffect.progress;
        if (mine.completedLines() + mineEffect.linesCompleted >= n) score += kWinsForMe;
        else if (theirs.completedLines() + theirEffect.linesCompleted >= n) score += kWinsForOpponent;

        if (score > bestScore) {
            bestScore = score;
            best = {number};
        } else if (score == bestScore) {
            best.push_back(number);   // keep ties so play is not predictable
        }
    }
    return best[std::uniform_int_distribution<size_t>(0, best.size() - 1)(rng_)];
}

} // namespace bingo
