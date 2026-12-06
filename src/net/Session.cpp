#include "Session.hpp"

#include <chrono>

namespace bingo::net {
namespace {

constexpr float kConnectSeconds = 4.f;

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
    listener_.close();
    socket_.disconnect();
}

void Session::host(std::uint16_t port) {
    port_ = port;
    if (listener_.listen(port) != sf::Socket::Status::Done) {
        fail(Phase::Failed, "Could not open port " + std::to_string(port) + ". Is another game already hosting?");
        return;
    }
    listener_.setBlocking(false);
    phase_ = Phase::Listening;
}

void Session::join(const std::string& address, std::uint16_t port) {
    port_ = port;
    phase_ = Phase::Connecting;
    error_.clear();
    connectJob_ = std::async(std::launch::async, connectTo, address, port);
}

void Session::acceptPending() {
    if (listener_.accept(socket_) != sf::Socket::Status::Done) return;
    listener_.close();
    socket_.setBlocking(false);
    phase_ = Phase::Connected;
}

void Session::finishConnecting() {
    if (connectJob_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;
    std::unique_ptr<sf::TcpSocket> connected = connectJob_.get();
    if (!connected) {
        fail(Phase::Failed, "Could not reach that address. Check the address and that the host is waiting.");
        return;
    }
    // Move the open connection into our own socket object.
    socket_ = std::move(*connected);
    socket_.setBlocking(false);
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
        fail(Phase::Closed, "The connection was lost.");
        return;
    }
}

void Session::update() {
    switch (phase_) {
        case Phase::Listening:  acceptPending(); break;
        case Phase::Connecting: finishConnecting(); break;
        case Phase::Connected:  receiveAll(); break;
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
    if (status == sf::Socket::Status::Disconnected || status == sf::Socket::Status::Error) {
        fail(Phase::Closed, "The connection was lost.");
    }
}

void Session::close() {
    if (phase_ == Phase::Connected) {
        Message leave;
        leave.type = Message::Type::Leave;
        send(leave);
    }
    listener_.close();
    socket_.disconnect();
    if (phase_ == Phase::Connected || phase_ == Phase::Listening || phase_ == Phase::Connecting) phase_ = Phase::Closed;
}

std::string Session::localAddress() {
    const std::optional<sf::IpAddress> address = sf::IpAddress::getLocalAddress();
    return address ? address->toString() : "unknown";
}

} // namespace bingo::net
