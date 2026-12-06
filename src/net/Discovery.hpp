#pragma once
#include <chrono>
#include <string>
#include <vector>

#include <SFML/Network.hpp>

#include "Protocol.hpp"

namespace bingo::net {

struct HostInfo {
    std::string   name;
    std::string   address;
    std::uint16_t port = kDefaultPort;
};

// Host side: answers "is anyone hosting?" questions broadcast on the local network.
class Beacon {
public:
    Beacon() = default;

    // Starts answering with the host's name and TCP port. If the discovery port is
    // taken (a second game on this machine) the beacon simply stays off.
    void start(std::string hostName, std::uint16_t tcpPort);
    void stop();
    void update();   // call every frame

private:
    sf::UdpSocket socket_;
    std::string   hostName_;
    std::uint16_t tcpPort_ = kDefaultPort;
    bool          running_ = false;
};

// Joiner side: asks the network who is hosting and collects the answers for a moment.
class Scanner {
public:
    Scanner() = default;

    void start();    // clears the list and sends a new question
    void update();   // call every frame

    bool scanning() const { return scanning_; }
    const std::vector<HostInfo>& hosts() const { return hosts_; }

private:
    sf::UdpSocket socket_;
    std::vector<HostInfo> hosts_;
    std::chrono::steady_clock::time_point started_;
    bool scanning_ = false;
};

} // namespace bingo::net
