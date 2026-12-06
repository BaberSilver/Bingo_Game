#include "Session.hpp"

#include <algorithm>

namespace bingo::net {
namespace {

using Clock = std::chrono::steady_clock;

constexpr float kConnectSeconds = 4.f;
constexpr std::chrono::seconds kReconnectTimeout{60};
constexpr std::chrono::seconds kRetryEvery{2};

// Runs on a worker thread so a slow or unreachable host never freezes the window.
std::unique_ptr<sf::TcpSocket> connectTo(std::string address, std::uint16_t port) {
    std::optional<sf::IpAddress> ip = sf::IpAddress::fromString(address);
    if (!ip) {   // not a dotted address: try it as a host name
        if (const auto found = sf::Dns::resolve(address); found && !found->empty()) ip = found->front();
    }
    if (!ip) return nullptr;

    auto socket = std::make_unique<sf::TcpSocket>();
    if (socket->connect(*ip, port, sf::seconds(kConnectSeconds)) != sf::Socket::Status::Done) return nullptr;
    return socket;
}

} // namespace

Session::~Session() {
    close();
    if (connectJob_.valid()) connectJob_.wait();   // worker is bounded by the connect timeout
}

void Session::fail(Phase phase, std::string reason) {
    phase_ = phase;
    error_ = std::move(reason);
    reconnecting_ = false;
    listener_.close();
    listening_ = false;
    socket_.disconnect();
}

// ------------------------------------------------------------------ starting

bool Session::listen() {
    if (listener_.listen(port_) != sf::Socket::Status::Done) return false;
    listener_.setBlocking(false);
    listening_ = true;
    return true;
}

void Session::host(std::uint16_t port) {
    role_ = Role::Host;
    port_ = port;
    if (!listen()) {
        fail(Phase::Failed, "Could not open port " + std::to_string(port) + ". Is another game already hosting?");
        return;
    }
    phase_ = Phase::Listening;
}

void Session::startConnectJob() {
    connectJob_ = std::async(std::launch::async, connectTo, address_, port_);
    lastAttempt_ = Clock::now();
}

void Session::join(const std::string& address, std::uint16_t port) {
    role_ = Role::Joiner;
    address_ = address;
    port_ = port;
    phase_ = Phase::Connecting;
    error_.clear();
    startConnectJob();
}

// ---------------------------------------------------------- connection steps

void Session::acceptPending() {
    if (!listening_ || listener_.accept(socket_) != sf::Socket::Status::Done) return;
    listener_.close();
    listening_ = false;
    socket_.setBlocking(false);
    reconnecting_ = false;
    phase_ = Phase::Connected;
}

void Session::finishConnecting() {
    if (!connectJob_.valid() || connectJob_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    std::unique_ptr<sf::TcpSocket> connected = connectJob_.get();
    if (!connected) {
        if (!reconnecting_) fail(Phase::Failed, "Could not reach that address. Check the address and that the host is waiting.");
        return;   // while reconnecting, updateReconnect() simply tries again
    }
    socket_ = std::move(*connected);   // move the open connection into our own socket object
    socket_.setBlocking(false);
    reconnecting_ = false;
    phase_ = Phase::Connected;
}

void Session::receiveAll() {
    for (;;) {
        sf::Packet packet;
        const sf::Socket::Status status = socket_.receive(packet);
        if (status == sf::Socket::Status::NotReady) return;
        if (status == sf::Socket::Status::Done) {
            if (auto message = decode(packet)) inbox_.push_back(std::move(*message));
            continue;
        }
        connectionLost();
        return;
    }
}

// --------------------------------------------------------------- reconnecting

void Session::connectionLost() {
    if (reconnectEnabled_) beginReconnect();
    else fail(Phase::Closed, "The connection was lost.");
}

void Session::beginReconnect() {
    socket_.disconnect();
    listener_.close();
    listening_ = false;
    reconnecting_ = true;
    phase_ = Phase::Reconnecting;
    reconnectStarted_ = Clock::now();
    lastAttempt_ = Clock::time_point{};   // try right away
}

int Session::reconnectSecondsLeft() const {
    if (phase_ != Phase::Reconnecting) return 0;
    const auto left = kReconnectTimeout - std::chrono::duration_cast<std::chrono::seconds>(Clock::now() - reconnectStarted_);
    return std::max(0, static_cast<int>(left.count()));
}

void Session::updateReconnect() {
    if (Clock::now() - reconnectStarted_ > kReconnectTimeout) {
        fail(Phase::Closed, "Could not restore the connection.");
        return;
    }
    const bool dueForRetry = Clock::now() - lastAttempt_ >= kRetryEvery;

    if (role_ == Role::Host) {
        // The old port can stay busy for a moment, so keep trying to listen again.
        if (!listening_ && dueForRetry) {
            lastAttempt_ = Clock::now();
            listen();
        }
        acceptPending();
    } else {
        finishConnecting();
        if (phase_ == Phase::Reconnecting && !connectJob_.valid() && dueForRetry) startConnectJob();
    }
}

// ------------------------------------------------------------------- per frame

void Session::update() {
    switch (phase_) {
        case Phase::Listening:    acceptPending(); break;
        case Phase::Connecting:   finishConnecting(); break;
        case Phase::Connected:    receiveAll(); break;
        case Phase::Reconnecting: updateReconnect(); break;
        default: break;
    }
}

std::vector<Message> Session::takeMessages() {
    std::vector<Message> messages(inbox_.begin(), inbox_.end());
    inbox_.clear();
    return messages;
}

void Session::send(const Message& message) {
    if (phase_ != Phase::Connected) return;
    sf::Packet packet = encode(message);
    socket_.setBlocking(true);   // messages are tiny; a blocking send avoids partial writes
    const sf::Socket::Status status = socket_.send(packet);
    socket_.setBlocking(false);
    if (status == sf::Socket::Status::Disconnected || status == sf::Socket::Status::Error) connectionLost();
}

void Session::close() {
    reconnectEnabled_ = false;
    if (phase_ == Phase::Connected) {
        Message leave;
        leave.type = Message::Type::Leave;
        send(leave);
    }
    listener_.close();
    listening_ = false;
    socket_.disconnect();
    if (phase_ == Phase::Connected || phase_ == Phase::Listening || phase_ == Phase::Connecting || phase_ == Phase::Reconnecting) {
        phase_ = Phase::Closed;
    }
}

std::string Session::localAddress() {
    const std::optional<sf::IpAddress> address = sf::IpAddress::getLocalAddress();
    return address ? address->toString() : "unknown";
}

} // namespace bingo::net
