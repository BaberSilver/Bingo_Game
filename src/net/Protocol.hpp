#pragma once
#include <cstdint>
#include <optional>
#include <string>

#include <SFML/Network/Packet.hpp>

namespace bingo::net {

constexpr std::uint16_t kDefaultPort      = 53000;
constexpr std::uint16_t kDiscoveryPort    = 53001;   // UDP, used to find hosts on the local network
constexpr std::uint32_t kProtocolVersion  = 2;

// What two machines say to each other. The match itself is the same Game on both
// sides, so after the opening exchange mostly Pick travels. Welcome is also the
// answer to a Hello that arrives mid-match (a reconnect): it carries the host's
// current Game so both sides are back in step.
struct Message {
    enum class Type : std::uint8_t {
        Hello,     // joiner -> host:  version, joiner's name
        Welcome,   // host -> joiner:  version, host's name, the whole Game (codec text)
        Pick,      // either way:      the number crossed out on the sender's turn
        Leave,     // either way:      the sender is quitting for good (no reconnect)
        Rematch,   // either way:      the sender wants to play again
        NewGame,   // host -> joiner:  the fresh Game for the rematch (codec text)
        Chat,      // either way:      a line of text for the other player
    };

    Type          type = Type::Leave;
    std::uint32_t version = kProtocolVersion;
    std::string   name;       // Hello, Welcome
    std::string   gameData;   // Welcome, NewGame
    std::string   text;       // Chat
    int           number = 0; // Pick
};

sf::Packet                 encode(const Message& message);
std::optional<Message>     decode(sf::Packet& packet);   // nothing if the packet is malformed

// Keeps only printable ASCII and limits the length (names arrive from the other machine).
std::string cleanName(const std::string& raw, size_t maxLength = 14);

} // namespace bingo::net
