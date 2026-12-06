#include <numeric>

#include "TestHarness.hpp"
#include "core/Game.hpp"
#include "core/GameCodec.hpp"

using namespace bingo;

namespace {

// Both players hold the ordered 3 x 3 card 1..9; Player 1 (index 0) starts.
Game orderedGame(Opponent opponent = Opponent::Human) {
    std::vector<int> numbers(9);
    std::iota(numbers.begin(), numbers.end(), 1);
    return Game(1234, 1, 0, {"Ann", "Bob"}, {Board(3, numbers), Board(3, numbers)}, {}, opponent);
}

} // namespace

TEST(new_game_has_two_full_boards) {
    const Game game = Game::create(4, "A", "B");
    CHECK_EQ(game.boardSize(), 4);
    CHECK_EQ(game.board(0).numbers().size(), static_cast<size_t>(16));
    CHECK(game.currentPlayer() == 0 || game.currentPlayer() == 1);
    CHECK(!game.isOver());
    CHECK(game.id() >= 1000 && game.id() <= 9999);
}

TEST(accepted_pick_switches_player_and_marks_both_boards) {
    Game game = orderedGame();
    CHECK(game.pick(5) == PickResult::Accepted);
    CHECK_EQ(game.currentPlayer(), 1);
    CHECK_EQ(game.turn(), 2);
    CHECK(game.board(0).isMarked(1, 1));
    CHECK(game.board(1).isMarked(1, 1));
    CHECK_EQ(game.lastPicked(), 5);
}

TEST(same_number_cannot_be_picked_twice) {
    Game game = orderedGame();
    CHECK(game.pick(4) == PickResult::Accepted);
    CHECK(game.pick(4) == PickResult::AlreadyPicked);
    CHECK_EQ(game.currentPlayer(), 1);             // a refused pick keeps the turn
    CHECK_EQ(game.picked().size(), static_cast<size_t>(1));
}

TEST(numbers_outside_the_board_are_refused) {
    Game game = orderedGame();
    CHECK(game.pick(0) == PickResult::OutOfRange);
    CHECK(game.pick(10) == PickResult::OutOfRange);
    CHECK(game.pick(-3) == PickResult::OutOfRange);
}

TEST(player_completing_enough_lines_wins_and_game_stops) {
    Game game = orderedGame();
    // Picks alternate Ann, Bob, Ann, Bob, Ann, Bob. After 1,2,3,5,9,7 the cards
    // hold the top row, the main diagonal and the anti diagonal: 3 lines.
    for (int n : {1, 2, 3, 5, 9}) CHECK(game.pick(n) == PickResult::Accepted);
    CHECK(!game.isOver());

    CHECK(game.pick(7) == PickResult::Accepted);   // Bob's pick completes the third line
    CHECK(game.isOver());
    CHECK_EQ(*game.winner(), 1);
    CHECK(game.pick(4) == PickResult::GameOver);
}

TEST(computer_turn_only_when_it_is_player_two) {
    Game game = orderedGame(Opponent::Normal);
    CHECK(!game.isComputerTurn());                 // Player 1 (human) starts
    CHECK(game.pick(1) == PickResult::Accepted);
    CHECK(game.isComputerTurn());

    CHECK(!orderedGame(Opponent::Human).isComputerTurn());
}

TEST(codec_round_trip_keeps_the_whole_match) {
    Game game = Game::create(5, "Ann", "Bob", Opponent::Hard);
    for (int n : {3, 17, 8}) CHECK(game.pick(n) == PickResult::Accepted);

    const auto copy = codec::parse(codec::serialize(game));
    CHECK(copy.has_value());
    CHECK_EQ(copy->id(), game.id());
    CHECK_EQ(copy->turn(), game.turn());
    CHECK_EQ(copy->currentPlayer(), game.currentPlayer());
    CHECK_EQ(copy->name(0), std::string("Ann"));
    CHECK_EQ(copy->name(1), std::string("Bob"));
    CHECK(copy->picked() == game.picked());
    CHECK(copy->board(0).numbers() == game.board(0).numbers());
    CHECK(copy->board(1).numbers() == game.board(1).numbers());
    CHECK(copy->board(1).isMarked(0, 0) == game.board(1).isMarked(0, 0));
    CHECK(copy->opponent() == Opponent::Hard);
}

TEST(codec_rejects_damaged_data) {
    CHECK(!codec::parse("").has_value());
    CHECK(!codec::parse("not a save file").has_value());

    std::string text = codec::serialize(Game::create(3, "A", "B"));
    CHECK(!codec::parse(text.substr(0, text.size() / 2)).has_value());   // cut short
}
