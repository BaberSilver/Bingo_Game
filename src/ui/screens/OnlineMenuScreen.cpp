#include "OnlineMenuScreen.hpp"

#include "../Draw.hpp"
#include "../Theme.hpp"
#include "HostScreen.hpp"
#include "JoinScreen.hpp"
#include "MainMenuScreen.hpp"

namespace bingo {
namespace {
constexpr float kPanelLeft = 330.f, kPanelWidth = 620.f;
constexpr float kFieldLeft = kPanelLeft + 40.f, kFieldWidth = kPanelWidth - 80.f;
}

OnlineMenuScreen::OnlineMenuScreen(AppContext& ctx)
    : ctx_(ctx),
      name_("Player", {{kFieldLeft, 215.f}, {kFieldWidth, 54.f}}, theme::kPlayer1),
      host_("Host a game", {{kFieldLeft, 305.f}, {kFieldWidth, 58.f}}, theme::kAccent),
      join_("Join a game", {{kFieldLeft, 380.f}, {kFieldWidth, 58.f}}, theme::kAccent),
      back_("Back", {{kFieldLeft, 485.f}, {kFieldWidth, 52.f}}, {120, 110, 170}) {
    focus(NameSlot);
}

Button& OnlineMenuScreen::buttonFor(Slot slot) {
    return slot == HostSlot ? host_ : slot == JoinSlot ? join_ : back_;
}

void OnlineMenuScreen::focus(Slot slot) {
    focus_ = slot;
    name_.setFocused(slot == NameSlot);
    host_.setFocused(slot == HostSlot);
    join_.setFocused(slot == JoinSlot);
    back_.setFocused(slot == BackSlot);
}

std::string OnlineMenuScreen::playerName() const { return name_.valueOrPlaceholder(); }

void OnlineMenuScreen::activate(Slot slot) {
    ctx_.audio.play(Sfx::Click);
    switch (slot) {
        case NameSlot: focus(HostSlot); break;
        case HostSlot: ctx_.screens.goTo<HostScreen>(playerName()); break;
        case JoinSlot: ctx_.screens.goTo<JoinScreen>(playerName()); break;
        case BackSlot: ctx_.screens.goTo<MainMenuScreen>(); break;
        default: break;
    }
}

void OnlineMenuScreen::handleEvent(const sf::Event& event) {
    name_.handleEvent(event);

    if (ctx_.settings.mouseAllowed()) {
        if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
            press && press->button == sf::Mouse::Button::Left) {
            const sf::Vector2f p = ctx_.toCanvas(press->position);
            if (name_.contains(p)) { focus(NameSlot); return; }
            for (Slot slot : {HostSlot, JoinSlot, BackSlot}) {
                if (buttonFor(slot).contains(p)) { focus(slot); activate(slot); return; }
            }
        }
    }
    if (!ctx_.settings.keyboardAllowed()) return;
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return;

    switch (key->code) {
        case sf::Keyboard::Key::Escape: activate(BackSlot); break;
        case sf::Keyboard::Key::Tab:    focus(static_cast<Slot>((focus_ + (key->shift ? SlotCount - 1 : 1)) % SlotCount)); break;
        case sf::Keyboard::Key::Down:   focus(static_cast<Slot>((focus_ + 1) % SlotCount)); break;
        case sf::Keyboard::Key::Up:     focus(static_cast<Slot>((focus_ + SlotCount - 1) % SlotCount)); break;
        case sf::Keyboard::Key::Enter:  activate(focus_); break;
        default: break;
    }
}

void OnlineMenuScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "Play Online");
    drawPanel(target, {{kPanelLeft, 140.f}, {kPanelWidth, 450.f}});

    draw::textLeft(target, ctx_.font, "Your name", 16, theme::kPlayer1, {kFieldLeft + 4.f, 198.f}, true);
    name_.draw(target, ctx_.font, time_);

    host_.draw(target, ctx_.font, time_);
    join_.draw(target, ctx_.font, time_);
    draw::textCentered(target, ctx_.font, "One of you hosts, the other joins with the host's address",
                       15, theme::kTextDim, {theme::kWidth / 2.f, 458.f});
    back_.draw(target, ctx_.font, time_);
}

} // namespace bingo
