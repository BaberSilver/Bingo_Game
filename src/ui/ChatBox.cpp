#include "ChatBox.hpp"

#include <algorithm>

#include "Draw.hpp"
#include "Theme.hpp"

namespace bingo {
namespace {
constexpr size_t kMaxLines   = 8;
constexpr size_t kMaxLength  = 80;
constexpr float  kVisibleFor = 12.f;   // seconds a line stays fully visible
constexpr float  kFadeFor    = 2.f;
constexpr unsigned kFontSize = 14;
}

ChatBox::ChatBox()
    : input_("Type a message, Enter to send, Esc to cancel",
             {{theme::kWidth / 2.f - 320.f, 632.f}, {640.f, 46.f}}, theme::kAccent, kMaxLength) {}

void ChatBox::add(const std::string& who, const std::string& text, sf::Color color) {
    lines_.push_back({who, text, color, 0.f});
    if (lines_.size() > kMaxLines) lines_.pop_front();
}

void ChatBox::update(float dt) {
    if (typing_) return;   // keep everything readable while the player is typing
    for (Line& line : lines_) line.age += dt;
    while (!lines_.empty() && lines_.front().age > kVisibleFor + kFadeFor) lines_.pop_front();
}

void ChatBox::open() {
    typing_ = true;
    input_.setText("");
    input_.setFocused(true);
}

std::optional<std::string> ChatBox::handleEvent(const sf::Event& event) {
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->code == sf::Keyboard::Key::Escape) {
            typing_ = false;
            input_.setFocused(false);
            return std::nullopt;
        }
        if (key->code == sf::Keyboard::Key::Enter) {
            std::string text = input_.text();
            typing_ = false;
            input_.setFocused(false);
            if (text.find_first_not_of(' ') == std::string::npos) return std::nullopt;   // blank
            return text;
        }
    }
    input_.handleEvent(event);
    return std::nullopt;
}

void ChatBox::drawLog(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect area) const {
    float bottom = area.position.y + area.size.y;
    for (auto it = lines_.rbegin(); it != lines_.rend(); ++it) {
        const std::string wrapped = draw::wrapText(font, it->who + ": " + it->text, kFontSize, area.size.x);
        sf::Text text = draw::makeText(font, wrapped, kFontSize, it->color);

        const float height = text.getLocalBounds().size.y + text.getLocalBounds().position.y + 6.f;
        bottom -= height;
        if (bottom < area.position.y) break;   // no more room

        const float fade = it->age <= kVisibleFor ? 1.f : std::max(0.f, 1.f - (it->age - kVisibleFor) / kFadeFor);
        text.setFillColor(theme::withAlpha(it->color, static_cast<std::uint8_t>(255 * fade)));
        text.setPosition({area.position.x, bottom});
        target.draw(text);
    }
}

void ChatBox::drawInput(sf::RenderTarget& target, const sf::Font& font, float time) const {
    if (typing_) input_.draw(target, font, time);
}

} // namespace bingo
