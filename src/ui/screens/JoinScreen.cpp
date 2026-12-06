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
constexpr float kListTop = 388.f, kRowStep = 42.f;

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
      address_("Host address, e.g. 192.168.1.5", {{kFieldLeft, 190.f}, {kFieldWidth, 50.f}}, theme::kPlayer2, 60),
      connect_("Connect", {{kFieldLeft, 252.f}, {kFieldWidth, 52.f}}, theme::kAccent),
      search_("Search again", {{kFieldLeft + kFieldWidth - 190.f, 336.f}, {190.f, 38.f}}, theme::kPlayer1),
      back_("Back", {{kFieldLeft, 585.f}, {kFieldWidth, 50.f}}, {120, 110, 170}) {
    focus(AddressSlot);
    search();
}

// ------------------------------------------------------------------- focus

sf::FloatRect JoinScreen::hostRow(int index) const {
    return {{kFieldLeft, kListTop + kRowStep * static_cast<float>(index)}, {kFieldWidth, kRowStep - 6.f}};
}

bool JoinScreen::slotAvailable(int slot) const {
    if (slot >= HostRow0 && slot <= HostRow3) return static_cast<size_t>(slot - HostRow0) < scanner_.hosts().size();
    return true;
}

void JoinScreen::focus(Slot slot) {
    focus_ = slot;
    address_.setFocused(slot == AddressSlot);
    connect_.setFocused(slot == ConnectSlot);
    search_.setFocused(slot == SearchSlot);
    back_.setFocused(slot == BackSlot);
}

void JoinScreen::moveFocus(int step) {
    int next = focus_;
    do {
        next = (next + step + SlotCount) % SlotCount;
    } while (!slotAvailable(next));
    focus(static_cast<Slot>(next));
}

// ----------------------------------------------------------------- actions

void JoinScreen::goBack() { ctx_.screens.goTo<OnlineMenuScreen>(); }

void JoinScreen::search() { scanner_.start(); }

void JoinScreen::connectTo(const std::string& host, std::uint16_t port) {
    if (busy()) return;
    session_ = std::make_shared<net::Session>();
    session_->join(host, port);
    helloSent_ = false;
    status_ = "Connecting to " + host + "...";
    statusIsError_ = false;
}

void JoinScreen::connectFromField() {
    const Target target = parseTarget(address_.text());
    if (target.host.empty()) {
        status_ = "Type the host's address first, or pick a game below";
        statusIsError_ = true;
        ctx_.audio.play(Sfx::Error);
        return;
    }
    connectTo(target.host, target.port);
}

void JoinScreen::activate(Slot slot) {
    ctx_.audio.play(Sfx::Click);
    if (slot >= HostRow0 && slot <= HostRow3) {
        const net::HostInfo& host = scanner_.hosts()[static_cast<size_t>(slot - HostRow0)];
        connectTo(host.address, host.port);
        return;
    }
    switch (slot) {
        case AddressSlot: case ConnectSlot: connectFromField(); break;
        case SearchSlot: search(); break;
        case BackSlot: goBack(); break;
        default: break;
    }
}

// ------------------------------------------------------------------ events

void JoinScreen::handleEvent(const sf::Event& event) {
    address_.handleEvent(event);

    if (ctx_.settings.mouseAllowed()) {
        if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
            press && press->button == sf::Mouse::Button::Left) {
            const sf::Vector2f p = ctx_.toCanvas(press->position);
            if (address_.contains(p)) { focus(AddressSlot); return; }
            if (connect_.contains(p)) { focus(ConnectSlot); activate(ConnectSlot); return; }
            if (search_.contains(p))  { focus(SearchSlot); activate(SearchSlot); return; }
            if (back_.contains(p))    { focus(BackSlot); activate(BackSlot); return; }
            for (int i = 0; i < kVisibleHosts; ++i) {
                if (slotAvailable(HostRow0 + i) && hostRow(i).contains(p)) {
                    focus(static_cast<Slot>(HostRow0 + i));
                    activate(focus_);
                    return;
                }
            }
        }
    }
    if (!ctx_.settings.keyboardAllowed()) return;
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;

    switch (key->code) {
        case sf::Keyboard::Key::Escape: goBack(); break;
        case sf::Keyboard::Key::Tab:    moveFocus(key->shift ? -1 : 1); break;
        case sf::Keyboard::Key::Down:   moveFocus(1); break;
        case sf::Keyboard::Key::Up:     moveFocus(-1); break;
        case sf::Keyboard::Key::Enter:  activate(focus_); break;
        case sf::Keyboard::Key::F5:     search(); break;
        default: break;
    }
}

// ------------------------------------------------------------------ updating

void JoinScreen::handleSession() {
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

void JoinScreen::update(float dt) {
    time_ += dt;
    connect_.setEnabled(!busy());
    scanner_.update();
    if (!slotAvailable(focus_)) focus(SearchSlot);   // the list can shrink when a scan ends
    if (busy()) handleSession();
}

// ------------------------------------------------------------------ drawing

void JoinScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "Join a Game");
    drawPanel(target, {{kPanelLeft, 125.f}, {kPanelWidth, 535.f}});

    draw::textLeft(target, ctx_.font, "Host's address (Ctrl+V pastes)", 16, theme::kPlayer2, {kFieldLeft + 4.f, 172.f}, true);
    address_.draw(target, ctx_.font, time_);
    connect_.draw(target, ctx_.font, time_);

    if (!status_.empty()) {
        draw::textCentered(target, ctx_.font, draw::fitText(ctx_.font, status_, 17, kFieldWidth), 17,
                           statusIsError_ ? theme::kDanger : theme::kText, {theme::kWidth / 2.f, 322.f}, true);
    }

    const std::string dots(static_cast<size_t>(1 + static_cast<int>(time_ * 3.f) % 3), '.');
    draw::textLeft(target, ctx_.font, scanner_.scanning() ? "Looking for games" + dots : "Games on your network", 18,
                   theme::kAccent, {kFieldLeft + 4.f, 355.f}, true);
    search_.draw(target, ctx_.font, time_);

    const auto& hosts = scanner_.hosts();
    if (hosts.empty() && !scanner_.scanning()) {
        draw::textCentered(target, ctx_.font, "None found. Ask the host for their address, or search again.", 16,
                           theme::kTextDim, {theme::kWidth / 2.f, 450.f});
    }
    for (int i = 0; i < kVisibleHosts && static_cast<size_t>(i) < hosts.size(); ++i) {
        const net::HostInfo& host = hosts[static_cast<size_t>(i)];
        const sf::FloatRect row = hostRow(i);
        const bool focused = focus_ == HostRow0 + i;
        target.draw(draw::roundedRect(row.position, row.size, 10.f, sf::Color(255, 255, 255, focused ? 40 : 20),
                                      focused ? theme::kAccent : sf::Color::Transparent, focused ? 3.f : 0.f));
        draw::textLeft(target, ctx_.font, draw::fitText(ctx_.font, host.name, 20, 280.f, true), 20, theme::kText,
                       row.position + sf::Vector2f(16.f, row.size.y / 2.f - 2.f), true);
        draw::textRight(target, ctx_.font, host.address + ":" + std::to_string(host.port), 17, theme::kTextDim,
                        row.position + sf::Vector2f(row.size.x - 16.f, row.size.y / 2.f - 2.f));
    }
    back_.draw(target, ctx_.font, time_);
}

} // namespace bingo
