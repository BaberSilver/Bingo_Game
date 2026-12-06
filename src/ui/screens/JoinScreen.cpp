#include "JoinScreen.hpp"

#include <algorithm>

#include "../../core/GameCodec.hpp"
#include "../Draw.hpp"
#include "../Theme.hpp"
#include "OnlineMenuScreen.hpp"
#include "PlayScreen.hpp"

namespace bingo {
namespace {
constexpr float kPanelLeft = 290.f, kPanelWidth = 700.f;
constexpr float kFieldLeft = kPanelLeft + 40.f, kFieldWidth = kPanelWidth - 80.f;

struct Target {
    std::string   host;
    std::uint16_t port = net::kDefaultPort;
};

// "192.168.1.5" or "192.168.1.5:53001". A bare IPv6 address (several colons) is used as is.
Target parseTarget(std::string text) {
    text.erase(std::remove(text.begin(), text.end(), ' '), text.end());
    Target target{text};
    if (std::count(text.begin(), text.end(), ':') == 1) {
        const size_t colon = text.find(':');
        try {
            const int port = std::stoi(text.substr(colon + 1));
            if (port > 0 && port < 65536) target = {text.substr(0, colon), static_cast<std::uint16_t>(port)};
        } catch (...) {
            // keep the whole text as the host name
        }
    }
    return target;
}
} // namespace

JoinScreen::JoinScreen(AppContext& ctx, std::string playerName)
    : ctx_(ctx), playerName_(std::move(playerName)),
      address_("Host address, e.g. 192.168.1.5", {{kFieldLeft, 235.f}, {kFieldWidth, 54.f}}, theme::kPlayer2, 60),
      connect_("Connect", {{kFieldLeft, 330.f}, {kFieldWidth, 58.f}}, theme::kAccent),
      back_("Back", {{kFieldLeft, 480.f}, {kFieldWidth, 52.f}}, {120, 110, 170}) {
    focus(AddressSlot);
}

void JoinScreen::focus(Slot slot) {
    focus_ = slot;
    address_.setFocused(slot == AddressSlot);
    connect_.setFocused(slot == ConnectSlot);
    back_.setFocused(slot == BackSlot);
}

void JoinScreen::goBack() { ctx_.screens.goTo<OnlineMenuScreen>(); }

void JoinScreen::connect() {
    if (busy()) return;
    const Target target = parseTarget(address_.text());
    if (target.host.empty()) {
        status_ = "Type the host's address first";
        statusIsError_ = true;
        ctx_.audio.play(Sfx::Error);
        return;
    }
    session_ = std::make_shared<net::Session>();
    session_->join(target.host, target.port);
    helloSent_ = false;
    status_ = "Connecting...";
    statusIsError_ = false;
}

void JoinScreen::activate(Slot slot) {
    ctx_.audio.play(Sfx::Click);
    switch (slot) {
        case AddressSlot: case ConnectSlot: connect(); break;
        case BackSlot: goBack(); break;
        default: break;
    }
}

void JoinScreen::handleEvent(const sf::Event& event) {
    address_.handleEvent(event);

    if (ctx_.settings.mouseAllowed()) {
        if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
            press && press->button == sf::Mouse::Button::Left) {
            const sf::Vector2f p = ctx_.toCanvas(press->position);
            if (address_.contains(p)) { focus(AddressSlot); return; }
            if (connect_.contains(p)) { focus(ConnectSlot); activate(ConnectSlot); return; }
            if (back_.contains(p))    { focus(BackSlot); activate(BackSlot); return; }
        }
    }
    if (!ctx_.settings.keyboardAllowed()) return;
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;

    switch (key->code) {
        case sf::Keyboard::Key::Escape: goBack(); break;
        case sf::Keyboard::Key::Tab:    focus(static_cast<Slot>((focus_ + (key->shift ? SlotCount - 1 : 1)) % SlotCount)); break;
        case sf::Keyboard::Key::Down:   focus(static_cast<Slot>((focus_ + 1) % SlotCount)); break;
        case sf::Keyboard::Key::Up:     focus(static_cast<Slot>((focus_ + SlotCount - 1) % SlotCount)); break;
        case sf::Keyboard::Key::Enter:  activate(focus_); break;
        default: break;
    }
}

void JoinScreen::update(float dt) {
    time_ += dt;
    connect_.setEnabled(!busy());
    if (!busy()) return;

    session_->update();
    if (session_->phase() == net::Phase::Connected && !helloSent_) {
        net::Message hello;
        hello.type = net::Message::Type::Hello;
        hello.name = playerName_;
        session_->send(hello);
        helloSent_ = true;
        status_ = "Connected. Waiting for the host to start...";
    }

    for (const net::Message& message : session_->takeMessages()) {
        if (message.type != net::Message::Type::Welcome) continue;

        const std::optional<Game> game = codec::parse(message.gameData);
        if (message.version != net::kProtocolVersion || !game) {
            status_ = "The host uses a different version of the game.";
            statusIsError_ = true;
            session_.reset();
            return;
        }
        ctx_.screens.goTo<PlayScreen>(*game, OnlineLink{session_, 1});
        return;
    }
    if (session_->phase() == net::Phase::Failed || session_->phase() == net::Phase::Closed) {
        status_ = session_->error().empty() ? "The host closed the game." : session_->error();
        statusIsError_ = true;
        session_.reset();
    }
}

void JoinScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "Join a Game");
    drawPanel(target, {{kPanelLeft, 140.f}, {kPanelWidth, 450.f}});

    draw::textLeft(target, ctx_.font, "Host's address (Ctrl+V pastes)", 16, theme::kPlayer2, {kFieldLeft + 4.f, 215.f}, true);
    address_.draw(target, ctx_.font, time_);
    connect_.draw(target, ctx_.font, time_);

    if (!status_.empty()) {
        draw::textCentered(target, ctx_.font, draw::fitText(ctx_.font, status_, 18, kPanelWidth - 60.f), 18,
                           statusIsError_ ? theme::kDanger : theme::kText, {theme::kWidth / 2.f, 425.f}, true);
    }
    draw::textCentered(target, ctx_.font, "Ask the host for the address shown on their Host screen",
                       14, theme::kTextDim, {theme::kWidth / 2.f, 455.f});
    back_.draw(target, ctx_.font, time_);
}

} // namespace bingo
