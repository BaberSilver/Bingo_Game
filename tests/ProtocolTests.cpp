#include "TestHarness.hpp"
#include "net/Protocol.hpp"

using bingo::net::Message;

namespace {

Message roundTrip(const Message& message) {
    sf::Packet packet = bingo::net::encode(message);
    const auto decoded = bingo::net::decode(packet);
    CHECK(decoded.has_value());
    return decoded.value_or(Message{});
}

} // namespace

TEST(protocol_hello_keeps_version_and_name) {
    Message hello;
    hello.type = Message::Type::Hello;
    hello.name = "Ann";
    const Message copy = roundTrip(hello);
    CHECK(copy.type == Message::Type::Hello);
    CHECK_EQ(copy.name, std::string("Ann"));
    CHECK_EQ(copy.version, bingo::net::kProtocolVersion);
}

TEST(protocol_welcome_carries_the_game_text) {
    Message welcome;
    welcome.type = Message::Type::Welcome;
    welcome.name = "Host";
    welcome.gameData = "line one\nline two\n";
    const Message copy = roundTrip(welcome);
    CHECK_EQ(copy.gameData, welcome.gameData);
    CHECK_EQ(copy.name, std::string("Host"));
}

TEST(protocol_pick_chat_and_newgame_round_trip) {
    Message pick;
    pick.type = Message::Type::Pick;
    pick.number = 42;
    CHECK_EQ(roundTrip(pick).number, 42);

    Message chat;
    chat.type = Message::Type::Chat;
    chat.text = "good luck!";
    CHECK_EQ(roundTrip(chat).text, std::string("good luck!"));

    Message fresh;
    fresh.type = Message::Type::NewGame;
    fresh.gameData = "data";
    CHECK_EQ(roundTrip(fresh).gameData, std::string("data"));
}

TEST(protocol_messages_without_payload_round_trip) {
    for (auto type : {Message::Type::Leave, Message::Type::Rematch}) {
        Message message;
        message.type = type;
        CHECK(roundTrip(message).type == type);
    }
}

TEST(protocol_rejects_garbage) {
    sf::Packet empty;
    CHECK(!bingo::net::decode(empty).has_value());

    sf::Packet unknownType;
    unknownType << static_cast<std::uint8_t>(200);
    CHECK(!bingo::net::decode(unknownType).has_value());

    sf::Packet truncated;
    truncated << static_cast<std::uint8_t>(Message::Type::Pick);   // number missing
    CHECK(!bingo::net::decode(truncated).has_value());
}

TEST(clean_name_keeps_printable_ascii_and_limits_length) {
    CHECK_EQ(bingo::net::cleanName("Ann\n\t\x01 Lee"), std::string("Ann Lee"));
    CHECK_EQ(bingo::net::cleanName("abcdefghijklmnopqrstuvwxyz", 5), std::string("abcde"));
    CHECK_EQ(bingo::net::cleanName(""), std::string(""));
}
