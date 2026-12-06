#pragma once
#include <chrono>
#include <deque>
#include <future>
#include <memory>
#include <string>
#include <vector>

#include <SFML/Network.hpp>

#include "Protocol.hpp"

namespace bingo::net {

enum class Phase {
    Idle,
    Listening,     // host: waiting for a friend to join
    Connecting,    // joiner: trying to reach the host
    Connected,
    Reconnecting,  // the link dropped mid-match; both sides keep trying to restore it
    Failed,        // could not start or connect; see error()
    Closed,        // the other side left or the connection could not be restored
};

// One TCP connection between two players. Nothing here blocks the game loop:
// call update() every frame, then read incoming messages with takeMessages().
class Session {
public:
    Session() = default;
    ~Session();
    Session(const Session&) = delete;
    Session& operator=(const Session&) = delete;

    // Host: start listening for one friend.
    void host(std::uint16_t port = kDefaultPort);

    // Joiner: connect in the background. `address` is an IP or a host name.
    void join(const std::string& address, std::uint16_t port = kDefaultPort);

    // Once a match has started: if the link drops, keep trying to restore it
    // (the host listens again, the joiner dials again) instead of giving up.
    void enableReconnect(bool enabled = true) { reconnectEnabled_ = enabled; }
    int  reconnectSecondsLeft() const;

    void update();
    std::vector<Message> takeMessages();
    void send(const Message& message);
    void close();   // tells the other side we are leaving, then disconnects

    Phase               phase() const { return phase_; }
    const std::string&  error() const { return error_; }
    std::uint16_t       port() const { return port_; }
    // This machine's address on the local network, for the host to read out loud.
    static std::string  localAddress();

private:
    enum class Role { None, Host, Joiner };

    void fail(Phase phase, std::string reason);
    void connectionLost();
    void beginReconnect();
    void updateReconnect();
    void startConnectJob();
    void acceptPending();
    void finishConnecting();
    void receiveAll();
    bool listen();

    Phase         phase_ = Phase::Idle;
    Role          role_ = Role::None;
    std::string   error_;
    std::string   address_;     // joiner: where the host is, kept for reconnecting
    std::uint16_t port_ = kDefaultPort;

    sf::TcpListener listener_;
    sf::TcpSocket   socket_;
    bool            listening_ = false;
    std::future<std::unique_ptr<sf::TcpSocket>> connectJob_;
    std::deque<Message> inbox_;

    bool reconnectEnabled_ = false;
    bool reconnecting_ = false;
    std::chrono::steady_clock::time_point reconnectStarted_;
    std::chrono::steady_clock::time_point lastAttempt_;
};

} // namespace bingo::net
