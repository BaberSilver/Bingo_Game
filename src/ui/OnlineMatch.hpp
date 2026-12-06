#pragma once
#include <memory>
#include <optional>
#include <vector>

#include "../core/Game.hpp"
#include "../net/Session.hpp"
#include "ChatBox.hpp"

namespace bingo {

// Everything about talking to the other machine during a match: sending and
// receiving picks, rematch and chat, and recovering after a dropped connection.
// PlayScreen owns the Game and decides what the news means.
class OnlineMatch {
public:
    OnlineMatch(std::shared_ptr<net::Session> session, int seat);

    struct Incoming {
        std::vector<int>    picks;    // numbers the other player crossed out
        std::optional<Game> state;    // the host's current game after a reconnect: replace ours with it
        std::optional<Game> rematch;  // a fresh game, both players agreed to play again
        bool                left = false;   // the other player quit or the connection is gone for good
    };

    // Call every frame. `game` is this machine's current game.
    Incoming poll(const Game& game);

    void sendPick(int number);
    void sendChat(const std::string& text, const Game& game);

    // Asks for a rematch. Only the host can create the new game, so on the host this
    // returns it as soon as both sides have asked.
    std::optional<Game> requestRematch(const Game& game);
    void resetRematch() { iWantRematch_ = opponentWantsRematch_ = false; }
    bool iWantRematch() const { return iWantRematch_; }
    bool opponentWantsRematch() const { return opponentWantsRematch_; }

    bool reconnecting() const { return session_->phase() == net::Phase::Reconnecting; }
    int  reconnectSecondsLeft() const { return session_->reconnectSecondsLeft(); }

    int       seat() const { return seat_; }
    bool      isHost() const { return seat_ == 0; }
    ChatBox&  chat() { return chat_; }
    const ChatBox& chat() const { return chat_; }
    void      leave() { session_->close(); }

private:
    void send(net::Message message) { session_->send(message); }
    std::optional<Game> startRematchAsHost(const Game& game);
    sf::Color seatColor(int seat) const;

    std::shared_ptr<net::Session> session_;
    int      seat_;
    ChatBox  chat_;
    bool     iWantRematch_ = false;
    bool     opponentWantsRematch_ = false;
    bool     wasReconnecting_ = false;
};

} // namespace bingo
