#include "Discovery.hpp"

#include <algorithm>

namespace bingo::net {
namespace {

constexpr const char* kQuestion = "BINGO?";
constexpr const char* kAnswer   = "BINGO!";
constexpr std::chrono::milliseconds kScanTime{1500};

} // namespace

// ------------------------------------------------------------------- Beacon

void Beacon::start(std::string hostName, std::uint16_t tcpPort) {
    hostName_ = std::move(hostName);
    tcpPort_ = tcpPort;
    running_ = socket_.bind(kDiscoveryPort) == sf::Socket::Status::Done;
    socket_.setBlocking(false);
}

void Beacon::stop() {
    if (!running_) return;
    socket_.unbind();
    running_ = false;
}

void Beacon::update() {
    if (!running_) return;
    for (;;) {
        sf::Packet question;
        std::optional<sf::IpAddress> sender;
        unsigned short senderPort = 0;
        if (socket_.receive(question, sender, senderPort) != sf::Socket::Status::Done) return;

        std::string magic;
        std::uint32_t version = 0;
        if (!sender || !(question >> magic >> version) || magic != kQuestion || version != kProtocolVersion) continue;

        sf::Packet answer;
        answer << std::string(kAnswer) << kProtocolVersion << hostName_ << static_cast<std::uint16_t>(tcpPort_);
        [[maybe_unused]] const auto status = socket_.send(answer, *sender, senderPort);   // best effort
    }
}

// ------------------------------------------------------------------ Scanner

void Scanner::start() {
    hosts_.clear();
    socket_.unbind();
    if (socket_.bind(sf::Socket::AnyPort) != sf::Socket::Status::Done) return;
    socket_.setBlocking(false);

    sf::Packet question;
    question << std::string(kQuestion) << kProtocolVersion;
    // Everyone on the local network, plus this machine (so two windows on one PC find each other).
    [[maybe_unused]] const auto toNetwork = socket_.send(question, sf::IpAddress::Broadcast, kDiscoveryPort);
    [[maybe_unused]] const auto toSelf    = socket_.send(question, sf::IpAddress::LocalHost, kDiscoveryPort);

    started_ = std::chrono::steady_clock::now();
    scanning_ = true;
}

void Scanner::update() {
    if (!scanning_) return;
    for (;;) {
        sf::Packet answer;
        std::optional<sf::IpAddress> sender;
        unsigned short senderPort = 0;
        if (socket_.receive(answer, sender, senderPort) != sf::Socket::Status::Done) break;

        std::string magic, name;
        std::uint32_t version = 0;
        std::uint16_t tcpPort = 0;
        if (!sender || !(answer >> magic >> version >> name >> tcpPort) || magic != kAnswer || version != kProtocolVersion) continue;

        HostInfo host{cleanName(name), sender->toString(), tcpPort};
        const bool known = std::any_of(hosts_.begin(), hosts_.end(), [&](const HostInfo& h) {
            return h.address == host.address && h.port == host.port;
        });
        if (!known) hosts_.push_back(std::move(host));
    }
    if (std::chrono::steady_clock::now() - started_ <= kScanTime) return;
    scanning_ = false;

    // A host on this machine answers twice (loopback and LAN address): keep the LAN one.
    const std::vector<HostInfo> all = hosts_;
    std::erase_if(hosts_, [&](const HostInfo& h) {
        return h.address == "127.0.0.1" &&
               std::any_of(all.begin(), all.end(), [&](const HostInfo& other) {
                   return other.address != h.address && other.name == h.name && other.port == h.port;
               });
    });
}

} // namespace bingo::net
