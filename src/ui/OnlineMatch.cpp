#include "OnlineMatch.hpp"

#include "../core/GameCodec.hpp"
#include "Theme.hpp"

namespace bingo {

OnlineMatch::OnlineMatch(std::shared_ptr<net::Session> session, int seat)
    : session_(std::move(session)), seat_(seat) {
    session_->enableReconnect();   // a dropped link is restored instead of ending the match
}

sf::Color OnlineMatch::seatColor(int seat) const { return seat == 0 ? theme::kPlayer1 : theme::kPlayer2; }

OnlineMatch::Incoming OnlineMatch::poll(const Game& game) {
    Incoming incoming;
    session_->update();

    // The link is back after a drop: the joiner introduces itself again, and the host answers with the game.
    const bool reconnectingNow = reconnecting();
    if (wasReconnecting_ && !reconnectingNow && session_->phase() == net::Phase::Connected && !isHost()) {
        net::Message hello;
        hello.type = net::Message::Type::Hello;
        hello.name = game.name(seat_);
        send(hello);
    }
    wasReconnecting_ = reconnectingNow;

    for (const net::Message& message : session_->takeMessages()) {
        using Type = net::Message::Type;
        switch (message.type) {
            case Type::Pick:
                incoming.picks.push_back(message.number);
                break;
            case Type::Leave:
                incoming.left = true;
                session_->close();
                break;
            case Type::Hello:
                if (isHost()) {
                    net::Message welcome;
                    welcome.type = Type::Welcome;
                    welcome.name = game.name(0);
                    welcome.gameData = codec::serialize(game);
                    send(welcome);
                }
                break;
            case Type::Welcome:
                if (!isHost()) incoming.state = codec::parse(message.gameData);
                break;
            case Type::Rematch:
                opponentWantsRematch_ = true;
                if (iWantRematch_) incoming.rematch = startRematchAsHost(game);
                break;
            case Type::NewGame:
                if (!isHost()) incoming.rematch = codec::parse(message.gameData);
                break;
            case Type::Chat:
                chat_.add(game.name(1 - seat_), net::cleanName(message.text, 80), seatColor(1 - seat_));
                break;
        }
    }

    const net::Phase phase = session_->phase();
    if (phase == net::Phase::Closed || phase == net::Phase::Failed) incoming.left = true;
    return incoming;
}

void OnlineMatch::sendPick(int number) {
    net::Message pick;
    pick.type = net::Message::Type::Pick;
    pick.number = number;
    send(pick);
}

void OnlineMatch::sendChat(const std::string& text, const Game& game) {
    net::Message chat;
    chat.type = net::Message::Type::Chat;
    chat.text = net::cleanName(text, 80);
    send(chat);
    chat_.add(game.name(seat_), chat.text, seatColor(seat_));
}

std::optional<Game> OnlineMatch::startRematchAsHost(const Game& game) {
    if (!isHost()) return std::nullopt;
    const Game fresh = Game::create(game.boardSize(), game.name(0), game.name(1));

    net::Message newGame;
    newGame.type = net::Message::Type::NewGame;
    newGame.gameData = codec::serialize(fresh);
    send(newGame);
    return fresh;
}

std::optional<Game> OnlineMatch::requestRematch(const Game& game) {
    iWantRematch_ = true;
    net::Message ask;
    ask.type = net::Message::Type::Rematch;
    send(ask);
    return opponentWantsRematch_ ? startRematchAsHost(game) : std::nullopt;
}

} // namespace bingo
