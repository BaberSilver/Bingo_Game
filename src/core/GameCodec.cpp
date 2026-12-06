#include "GameCodec.hpp"

#include <sstream>

namespace bingo::codec {
namespace {

constexpr const char* kHeaderV1 = "BINGO_SAVE_1";   // no opponent line
constexpr const char* kHeaderV2 = "BINGO_SAVE_2";

std::vector<int> readInts(std::istream& in, size_t count) {
    std::vector<int> values(count);
    for (int& v : values) {
        if (!(in >> v)) return {};
    }
    return values;
}

bool isPermutation(const std::vector<int>& numbers) {
    std::vector<bool> seen(numbers.size() + 1, false);
    for (int n : numbers) {
        if (n < 1 || static_cast<size_t>(n) >= seen.size() || seen[static_cast<size_t>(n)]) return false;
        seen[static_cast<size_t>(n)] = true;
    }
    return true;
}

} // namespace

std::string serialize(const Game& game) {
    std::ostringstream out;
    out << kHeaderV2 << '\n'
        << static_cast<int>(game.opponent()) << '\n'
        << game.id() << ' ' << game.turn() << ' ' << game.currentPlayer() << ' ' << game.boardSize() << '\n'
        << game.name(0) << '\n' << game.name(1) << '\n';
    for (int player = 0; player < 2; ++player) {
        for (int n : game.board(player).numbers()) out << n << ' ';
        out << '\n';
    }
    out << game.picked().size() << '\n';
    for (int n : game.picked()) out << n << ' ';
    out << '\n';
    return out.str();
}

std::optional<Game> parse(const std::string& text) {
    std::istringstream in(text);
    std::string header;
    if (!std::getline(in, header) || (header != kHeaderV1 && header != kHeaderV2)) return std::nullopt;

    int opponent = 0;
    if (header == kHeaderV2 && (!(in >> opponent) || opponent < 0 || opponent > 3)) return std::nullopt;

    int id, turn, current, size;
    if (!(in >> id >> turn >> current >> size)) return std::nullopt;
    if (size < kMinBoardSize || size > kMaxBoardSize || (current != 0 && current != 1)) return std::nullopt;

    std::string name0, name1;
    in.ignore();
    std::getline(in, name0);
    std::getline(in, name1);

    const size_t cells = static_cast<size_t>(size) * size;
    std::vector<int> numbers0 = readInts(in, cells);
    std::vector<int> numbers1 = readInts(in, cells);
    if (numbers0.empty() || numbers1.empty() || !isPermutation(numbers0) || !isPermutation(numbers1)) return std::nullopt;

    size_t pickedCount = 0;
    if (!(in >> pickedCount) || pickedCount > cells) return std::nullopt;
    const std::vector<int> picked = readInts(in, pickedCount);
    if (picked.size() != pickedCount) return std::nullopt;

    std::array<Board, 2> boards = {Board(size, std::move(numbers0)), Board(size, std::move(numbers1))};
    for (Board& board : boards) {
        for (int n : picked) board.mark(n);
    }
    return Game(id, turn, current, {name0, name1}, std::move(boards), picked, static_cast<Opponent>(opponent));
}

} // namespace bingo::codec
