#include "HostScreen.hpp"

#include <algorithm>

#include "../../core/GameCodec.hpp"
#include "../Draw.hpp"
#include "../Theme.hpp"
#include "OnlineMenuScreen.hpp"
#include "PlayScreen.hpp"

namespace bingo {
namespace {
constexpr float kPanelLeft = 290.f, kPanelWidth = 700.f;
const sf::FloatRect kSizeRow{{kPanelLeft + 40.f, 400.f}, {kPanelWidth - 80.f, 50.f}};
}

HostScreen::HostScreen(AppContext& ctx, std::string hostName)
    : ctx_(ctx), hostName_(std::move(hostName)), address_(net::Session::localAddress()),
      cancel_("Cancel", {{theme::kWidth / 2.f - 130.f, 500.f}, {260.f, 52.f}}, {120, 110, 170}) {
    cancel_.setFocused(false);
    startListening();
}

void HostScreen::startListening() {
    session_ = std::make_shared<net::Session>();
    session_->host();
    if (session_->phase() == net::Phase::Listening) beacon_.start(hostName_, session_->port());
}

void HostScreen::cancel() { ctx_.screens.goTo<OnlineMenuScreen>(); }

void HostScreen::changeSize(int delta) {
    const int next = std::clamp(boardSize_ + delta, kMinBoardSize, kMaxBoardSize);
    ctx_.audio.play(next == boardSize_ ? Sfx::Error : Sfx::Click);
    boardSize_ = next;
}

void HostScreen::handleEvent(const sf::Event& event) {
    if (ctx_.settings.mouseAllowed()) {
        if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
            press && press->button == sf::Mouse::Button::Left) {
            const sf::Vector2f p = ctx_.toCanvas(press->position);
            if (selectorMinus(kSizeRow).contains(p)) changeSize(-1);
            else if (selectorPlus(kSizeRow).contains(p)) changeSize(+1);
            else if (cancel_.contains(p)) { ctx_.audio.play(Sfx::Click); cancel(); }
        }
    }
    if (!ctx_.settings.keyboardAllowed()) return;
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        switch (key->code) {
            case sf::Keyboard::Key::Escape: cancel(); break;
            case sf::Keyboard::Key::Left:   changeSize(-1); break;
            case sf::Keyboard::Key::Right:  changeSize(+1); break;
            default: break;
        }
    }
}

void HostScreen::startMatch(const net::Message& hello) {
    if (hello.version != net::kProtocolVersion) {
        note_ = "A friend with a different game version tried to join.";
        startListening();
        return;
    }
    std::string guest = net::cleanName(hello.name);
    if (guest.empty()) guest = "Guest";

    const Game game = Game::create(boardSize_, hostName_, guest);
    net::Message welcome;
    welcome.type = net::Message::Type::Welcome;
    welcome.name = hostName_;
    welcome.gameData = codec::serialize(game);
    session_->send(welcome);

    ctx_.screens.goTo<PlayScreen>(game, OnlineLink{session_, 0});
}

void HostScreen::update(float dt) {
    time_ += dt;
    session_->update();
    if (session_->phase() == net::Phase::Listening) beacon_.update();
    else beacon_.stop();

    for (const net::Message& message : session_->takeMessages()) {
        if (message.type == net::Message::Type::Hello) {
            startMatch(message);
            return;
        }
    }
    if (session_->phase() == net::Phase::Closed) {
        note_ = "Your friend disconnected. Waiting for someone new...";
        startListening();
    }
}

void HostScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "Host a Game");
    drawPanel(target, {{kPanelLeft, 140.f}, {kPanelWidth, 430.f}});

    const sf::Vector2f center{theme::kWidth / 2.f, 0.f};
    draw::textCentered(target, ctx_.font, "Your friend picks Join: this game shows up there, or they type:", 18, theme::kTextDim, {center.x, 185.f});
    draw::textCentered(target, ctx_.font, address_, 46, theme::kAccent, {center.x, 238.f}, true);
    draw::textCentered(target, ctx_.font, "port " + std::to_string(session_->port()) + "  (the port is added automatically)", 16, theme::kTextDim, {center.x, 282.f});

    if (session_->phase() == net::Phase::Failed) {
        draw::textCentered(target, ctx_.font, draw::fitText(ctx_.font, session_->error(), 18, kPanelWidth - 60.f), 18, theme::kDanger, {center.x, 335.f}, true);
    } else {
        const std::string dots(static_cast<size_t>(1 + static_cast<int>(time_ * 2.f) % 3), '.');
        draw::textCentered(target, ctx_.font, "Waiting for a friend" + dots, 24, theme::kText, {center.x, 335.f}, true);
    }
    if (!note_.empty()) draw::textCentered(target, ctx_.font, note_, 15, theme::kPlayer2, {center.x, 365.f});

    drawSelectorRow(target, ctx_.font, kSizeRow, "Board size", std::to_string(boardSize_) + " x " + std::to_string(boardSize_), true);
    cancel_.draw(target, ctx_.font, time_);
    draw::textCentered(target, ctx_.font, "Same network: use the address above. Over the internet: forward the port or use a VPN (see README)",
                       14, theme::kTextDim, {center.x, 600.f});
}

} // namespace bingo
