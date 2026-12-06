#include "Widgets.hpp"

#include <cmath>

#include "Draw.hpp"
#include "Theme.hpp"

namespace bingo {

// ---------------------------------------------------------------- Button

Button::Button(std::string label, sf::FloatRect bounds, sf::Color color)
    : label_(std::move(label)), bounds_(bounds), color_(color) {}

void Button::draw(sf::RenderTarget& target, const sf::Font& font, float time) const {
    const sf::Vector2f pos = bounds_.position, size = bounds_.size;
    const sf::Color base = enabled_ ? color_ : sf::Color(90, 84, 120);
    const float pulse = focused_ && enabled_ ? 0.5f + 0.5f * std::sin(time * 6.f) : 0.f;

    draw::shadow(target, pos, size, 14.f, focused_ ? 14.f : 8.f);
    target.draw(draw::roundedRect(pos, size, 14.f, focused_ ? theme::lighten(base, 28) : base));

    // Glossy top half.
    target.draw(draw::roundedRect(pos + sf::Vector2f(3.f, 3.f), {size.x - 6.f, size.y * 0.45f}, 11.f,
                                  sf::Color(255, 255, 255, 36)));

    if (focused_ && enabled_) {
        target.draw(draw::roundedRect(pos - sf::Vector2f(4.f, 4.f), size + sf::Vector2f(8.f, 8.f), 17.f,
                                      sf::Color::Transparent,
                                      theme::withAlpha(theme::kText, static_cast<std::uint8_t>(150 + 100 * pulse)), 2.f));
    }
    const sf::Color textColor = enabled_ ? theme::kCellText : sf::Color(170, 164, 200);
    const unsigned fontSize = static_cast<unsigned>(size.y * 0.42f);
    draw::textCentered(target, font, label_, fontSize, base.r + base.g + base.b > 520 ? textColor : theme::kText,
                       pos + size / 2.f - sf::Vector2f(0.f, 2.f), true);
}

// ----------------------------------------------------------- ButtonGroup

void ButtonGroup::addColumn(const std::vector<std::pair<std::string, std::function<void()>>>& items,
                            float centerX, float top, sf::Vector2f size, float gap, sf::Color color) {
    float y = top;
    for (const auto& [label, action] : items) {
        add(Button(label, {{centerX - size.x / 2.f, y}, size}, color), action);
        y += size.y + gap;
    }
}

void ButtonGroup::add(Button button, std::function<void()> onActivate) {
    entries_.push_back({std::move(button), std::move(onActivate)});
    if (entries_.size() == 1) entries_[0].button.setFocused(true);
}

void ButtonGroup::setFocus(size_t index) {
    if (index >= entries_.size()) return;
    entries_[focus_].button.setFocused(false);
    focus_ = index;
    entries_[focus_].button.setFocused(true);
}

void ButtonGroup::moveFocus(int step) {
    const int count = static_cast<int>(entries_.size());
    if (count == 0) return;
    int next = static_cast<int>(focus_);
    for (int tries = 0; tries < count; ++tries) {   // skip disabled buttons
        next = (next + step + count) % count;
        if (entries_[static_cast<size_t>(next)].button.enabled()) break;
    }
    setFocus(static_cast<size_t>(next));
}

void ButtonGroup::activate(size_t index, AppContext& ctx) {
    if (!entries_[index].button.enabled()) {
        ctx.audio.play(Sfx::Error);
        return;
    }
    ctx.audio.play(Sfx::Click);
    entries_[index].onActivate();
}

bool ButtonGroup::handleEvent(const sf::Event& event, AppContext& ctx) {
    if (ctx.settings.mouseAllowed()) {
        if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
            const sf::Vector2f p = ctx.toCanvas(moved->position);
            for (size_t i = 0; i < entries_.size(); ++i) {
                if (entries_[i].button.contains(p) && i != focus_) setFocus(i);
            }
        } else if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
            if (press->button != sf::Mouse::Button::Left) return false;
            const sf::Vector2f p = ctx.toCanvas(press->position);
            for (size_t i = 0; i < entries_.size(); ++i) {
                if (entries_[i].button.contains(p)) {
                    setFocus(i);
                    activate(i, ctx);
                    return true;
                }
            }
        }
    }
    if (keyboardNav_ && ctx.settings.keyboardAllowed()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
            switch (key->code) {
                case sf::Keyboard::Key::Up:
                case sf::Keyboard::Key::W:
                    moveFocus(-1);
                    return true;
                case sf::Keyboard::Key::Down:
                case sf::Keyboard::Key::S:
                    moveFocus(1);
                    return true;
                case sf::Keyboard::Key::Enter:
                case sf::Keyboard::Key::Space:
                    if (!entries_.empty()) activate(focus_, ctx);
                    return true;
                default: break;
            }
        }
    }
    return false;
}

void ButtonGroup::draw(sf::RenderTarget& target, const sf::Font& font, float time) const {
    for (const Entry& entry : entries_) entry.button.draw(target, font, time);
}

// ------------------------------------------------------------- TextInput

TextInput::TextInput(std::string placeholder, sf::FloatRect bounds, sf::Color accent, size_t maxLength)
    : placeholder_(std::move(placeholder)), bounds_(bounds), accent_(accent), maxLength_(maxLength) {}

void TextInput::setText(std::string text) {
    text_.clear();
    for (char c : text) {
        if (c >= 32 && c < 127 && text_.size() < maxLength_) text_.push_back(c);
    }
}

void TextInput::handleEvent(const sf::Event& event) {
    if (!focused_) return;
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) {
        if (key->control && key->code == sf::Keyboard::Key::V) setText(text_ + sf::Clipboard::getString().toAnsiString());
        return;
    }
    if (const auto* typed = event.getIf<sf::Event::TextEntered>()) {
        const char32_t c = typed->unicode;
        if (c == 8) {                                   // backspace
            if (!text_.empty()) text_.pop_back();
        } else if (c >= 32 && c < 127 && text_.size() < maxLength_) {
            text_.push_back(static_cast<char>(c));
        }
    }
}

void TextInput::draw(sf::RenderTarget& target, const sf::Font& font, float time) const {
    const sf::Vector2f pos = bounds_.position, size = bounds_.size;
    target.draw(draw::roundedRect(pos, size, 12.f, sf::Color(255, 255, 255, focused_ ? 40 : 22),
                                  focused_ ? accent_ : theme::kPanelBorder, focused_ ? 3.f : 2.f));

    const sf::Vector2f anchor{pos.x + 18.f, pos.y + size.y / 2.f - 2.f};
    const unsigned fontSize = static_cast<unsigned>(size.y * 0.45f);
    if (text_.empty()) {
        draw::textLeft(target, font, placeholder_, fontSize, theme::withAlpha(theme::kTextDim, 150), anchor);
    } else {
        draw::textLeft(target, font, text_, fontSize, theme::kText, anchor, true);
    }

    if (focused_ && std::fmod(time, 1.f) < 0.55f) {   // blinking caret
        const float textWidth = text_.empty() ? 0.f
            : draw::makeText(font, text_, fontSize, sf::Color::White, false).getLocalBounds().size.x;
        sf::RectangleShape caret({2.f, size.y * 0.5f});
        caret.setPosition({anchor.x + textWidth + 4.f, pos.y + size.y * 0.25f});
        caret.setFillColor(accent_);
        target.draw(caret);
    }
}

// --------------------------------------------------------------- selectors

namespace {
constexpr float kArrowSize = 40.f;
}

sf::FloatRect selectorMinus(sf::FloatRect row) {
    return {{row.position.x + row.size.x - 300.f, row.position.y + (row.size.y - kArrowSize) / 2.f}, {kArrowSize, kArrowSize}};
}

sf::FloatRect selectorPlus(sf::FloatRect row) {
    return {{row.position.x + row.size.x - 50.f, row.position.y + (row.size.y - kArrowSize) / 2.f}, {kArrowSize, kArrowSize}};
}

void drawSelectorRow(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect row,
                     const std::string& label, const std::string& value, bool focused) {
    target.draw(draw::roundedRect(row.position, row.size, 12.f, sf::Color(255, 255, 255, focused ? 40 : 22),
                                  focused ? theme::kAccent : theme::kPanelBorder, focused ? 3.f : 2.f));
    draw::textLeft(target, font, label, 20, theme::kText, row.position + sf::Vector2f(18.f, row.size.y / 2.f - 2.f), true);

    const sf::FloatRect minus = selectorMinus(row), plus = selectorPlus(row);
    for (const auto& [bounds, symbol] : {std::pair{minus, "-"}, std::pair{plus, "+"}}) {
        target.draw(draw::roundedRect(bounds.position, bounds.size, 10.f, theme::kAccent));
        draw::textCentered(target, font, symbol, 28, theme::kCellText, bounds.position + bounds.size / 2.f - sf::Vector2f(0.f, 3.f), true);
    }
    const float middle = (minus.position.x + minus.size.x + plus.position.x) / 2.f;
    const float room = plus.position.x - (minus.position.x + minus.size.x) - 12.f;
    draw::textCentered(target, font, draw::fitText(font, value, 19, room, true), 19, theme::kText,
                       {middle, row.position.y + row.size.y / 2.f - 2.f}, true);
}

// ------------------------------------------------------------- Page helpers

void drawPanel(sf::RenderTarget& target, sf::FloatRect area, float radius) {
    draw::shadow(target, area.position, area.size, radius, 16.f, 90);
    target.draw(draw::roundedRect(area.position, area.size, radius, theme::kPanel, theme::kPanelBorder, 2.f));
}

void drawTitle(sf::RenderTarget& target, const sf::Font& font, const std::string& title, float y) {
    draw::textCentered(target, font, title, 52, theme::kText, {theme::kWidth / 2.f, y}, true);
    target.draw(draw::roundedRect({theme::kWidth / 2.f - 50.f, y + 40.f}, {100.f, 5.f}, 2.5f, theme::kAccent));
}

} // namespace bingo
