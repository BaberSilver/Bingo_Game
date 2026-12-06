#include "Protocol.hpp"

namespace bingo::net {

sf::Packet encode(const Message& message) {
    sf::Packet packet;
    packet << static_cast<std::uint8_t>(message.type);
    switch (message.type) {
        case Message::Type::Hello:   packet << message.version << message.name; break;
        case Message::Type::Welcome: packet << message.version << message.name << message.gameData; break;
        case Message::Type::Pick:    packet << static_cast<std::int32_t>(message.number); break;
        case Message::Type::NewGame: packet << message.gameData; break;
        case Message::Type::Chat:    packet << message.text; break;
        case Message::Type::Leave:
        case Message::Type::Rematch: break;
    }
    return packet;
}

std::optional<Message> decode(sf::Packet& packet) {
    std::uint8_t type = 0;
    if (!(packet >> type) || type > static_cast<std::uint8_t>(Message::Type::Chat)) return std::nullopt;

    Message message;
    message.type = static_cast<Message::Type>(type);
    switch (message.type) {
        case Message::Type::Hello:   packet >> message.version >> message.name; break;
        case Message::Type::Welcome: packet >> message.version >> message.name >> message.gameData; break;
        case Message::Type::Pick: {
            std::int32_t number = 0;
            packet >> number;
            message.number = number;
            break;
        }
        case Message::Type::NewGame: packet >> message.gameData; break;
        case Message::Type::Chat:    packet >> message.text; break;
        case Message::Type::Leave:
        case Message::Type::Rematch: break;
    }
    if (!packet) return std::nullopt;
    return message;
}

std::string cleanName(const std::string& raw, size_t maxLength) {
    std::string name;
    for (char c : raw) {
        if (c >= 32 && c < 127 && name.size() < maxLength) name.push_back(c);
    }
    return name;
}

} // namespace bingo::net
