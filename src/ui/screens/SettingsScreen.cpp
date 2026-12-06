#include "SettingsScreen.hpp"

#include <algorithm>

#include "../Draw.hpp"
#include "../Theme.hpp"
#include "MainMenuScreen.hpp"
#include "MusicLibraryScreen.hpp"

namespace bingo {
namespace {
constexpr float kPanelLeft = 240.f, kPanelWidth = 800.f;
constexpr float kFirstRow = 145.f, kRowStep = 56.f, kRowHeight = 48.f;
constexpr float kControlLeft = 590.f, kArrowSize = 38.f, kBarWidth = 200.f;
constexpr int   kSliderStep = 5;

const char* inputModeName(InputMode mode) {
    switch (mode) {
        case InputMode::MouseAndKeyboard: return "Mouse + Keyboard";
        case InputMode::MouseOnly:        return "Mouse only";
        case InputMode::KeyboardOnly:     return "Keyboard only";
    }
    return "";
}

int cycle(int value, int direction, int count) { return (value + direction + count) % count; }
} // namespace

SettingsScreen::SettingsScreen(AppContext& ctx)
    : ctx_(ctx),
      back_("Back", {{theme::kWidth / 2.f - 120.f, 624.f}, {240.f, 48.f}}, theme::kAccent) {
    buildRows();
    back_.setFocused(false);
}

void SettingsScreen::buildRows() {
    Settings& s = ctx_.settings;

    auto slider = [&](std::string label, int& value) {
        const auto set = [&value](int v) { value = std::clamp(v, 0, 100); };
        return Row{std::move(label), true, false, [&value] { return std::to_string(value) + "%"; },
                   [&value] { return value; }, set,
                   [&value, set](int dir) { set(value + dir * kSliderStep); }};
    };

    rows_.push_back({"Controls", false, false, [&s] { return std::string(inputModeName(s.inputMode)); }, nullptr, nullptr,
                     [&s](int dir) { s.inputMode = static_cast<InputMode>(cycle(static_cast<int>(s.inputMode), dir, 3)); }});
    rows_.push_back(slider("Master volume", s.masterVolume));
    rows_.push_back(slider("Music volume", s.musicVolume));
    rows_.push_back(slider("Effects volume", s.sfxVolume));
    rows_.push_back({"Music", false, false, [&s] { return std::string(s.musicEnabled ? "On" : "Off"); }, nullptr, nullptr,
                     [&s](int) { s.musicEnabled = !s.musicEnabled; }});
    rows_.push_back({"Music track", false, false, [this, &s] { return ctx_.audio.trackName(s.musicTrack); }, nullptr, nullptr,
                     [this, &s](int dir) { s.musicTrack = cycle(s.musicTrack, dir, ctx_.audio.trackCount()); }});
    rows_.push_back({"Your own music", false, true, [] { return std::string("Add or remove songs"); }, nullptr, nullptr,
                     [this](int) { ctx_.screens.goTo<MusicLibraryScreen>(); }});
}

// ----------------------------------------------------------------- layout

sf::FloatRect SettingsScreen::rowBounds(size_t row) const {
    return {{kPanelLeft + 30.f, kFirstRow + kRowStep * static_cast<float>(row)}, {kPanelWidth - 60.f, kRowHeight}};
}

sf::FloatRect SettingsScreen::leftArrow(size_t row) const {
    const sf::FloatRect r = rowBounds(row);
    return {{kControlLeft, r.position.y + (kRowHeight - kArrowSize) / 2.f}, {kArrowSize, kArrowSize}};
}

sf::FloatRect SettingsScreen::bar(size_t row) const {
    const sf::FloatRect left = leftArrow(row);
    return {{left.position.x + kArrowSize + 14.f, left.position.y}, {kBarWidth, kArrowSize}};
}

sf::FloatRect SettingsScreen::rightArrow(size_t row) const {
    const sf::FloatRect b = bar(row);
    return {{b.position.x + b.size.x + 14.f, b.position.y}, {kArrowSize, kArrowSize}};
}

// ---------------------------------------------------------------- actions

void SettingsScreen::changeRow(size_t row, int direction) {
    rows_[row].step(direction);
    ctx_.saveSettings();
    ctx_.audio.play(Sfx::Click);
}

void SettingsScreen::dragSlider(size_t row, float mouseX) {
    const sf::FloatRect b = bar(row);
    const float fraction = std::clamp((mouseX - b.position.x) / b.size.x, 0.f, 1.f);
    rows_[row].setSlider(static_cast<int>(fraction * 100.f / kSliderStep + 0.5f) * kSliderStep);
    ctx_.audio.apply(ctx_.settings);
}

void SettingsScreen::select(size_t row) {
    selected_ = row;
    back_.setFocused(row == rows_.size());
}

void SettingsScreen::goBack() { ctx_.screens.goTo<MainMenuScreen>(); }

bool SettingsScreen::handleMouse(const sf::Event& event) {
    if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        const sf::Vector2f p = ctx_.toCanvas(moved->position);
        if (dragging_ >= 0) {
            dragSlider(static_cast<size_t>(dragging_), p.x);
            return true;
        }
        for (size_t i = 0; i < rows_.size(); ++i) {
            if (rowBounds(i).contains(p)) select(i);
        }
        if (back_.contains(p)) select(rows_.size());
    } else if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (press->button != sf::Mouse::Button::Left) return false;
        const sf::Vector2f p = ctx_.toCanvas(press->position);

        if (back_.contains(p)) {
            ctx_.audio.play(Sfx::Click);
            goBack();
            return true;
        }
        for (size_t i = 0; i < rows_.size(); ++i) {
            if (rows_[i].isAction && rowBounds(i).contains(p)) { select(i); changeRow(i, +1); return true; }
            if (leftArrow(i).contains(p))  { select(i); changeRow(i, -1); return true; }
            if (rightArrow(i).contains(p)) { select(i); changeRow(i, +1); return true; }
            if (rows_[i].isSlider && bar(i).contains(p)) {
                select(i);
                dragging_ = static_cast<int>(i);
                dragSlider(i, p.x);
                return true;
            }
        }
    } else if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>()) {
        if (release->button == sf::Mouse::Button::Left && dragging_ >= 0) {
            dragging_ = -1;
            ctx_.saveSettings();
            ctx_.audio.play(Sfx::Click);
            return true;
        }
    }
    return false;
}

bool SettingsScreen::handleKeyboard(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return false;
    const size_t count = rows_.size() + 1;   // rows plus the Back button

    switch (key->code) {
        case sf::Keyboard::Key::Escape: goBack(); return true;
        case sf::Keyboard::Key::Up:   case sf::Keyboard::Key::W: select((selected_ + count - 1) % count); return true;
        case sf::Keyboard::Key::Down: case sf::Keyboard::Key::S: select((selected_ + 1) % count); return true;
        case sf::Keyboard::Key::Left:  case sf::Keyboard::Key::A:
            if (selected_ < rows_.size()) changeRow(selected_, -1);
            return true;
        case sf::Keyboard::Key::Right: case sf::Keyboard::Key::D:
            if (selected_ < rows_.size()) changeRow(selected_, +1);
            return true;
        case sf::Keyboard::Key::Enter: case sf::Keyboard::Key::Space:
            if (selected_ == rows_.size()) goBack();
            else if (!rows_[selected_].isSlider) changeRow(selected_, +1);
            return true;
        default: return false;
    }
}

void SettingsScreen::handleEvent(const sf::Event& event) {
    if (ctx_.settings.mouseAllowed() && handleMouse(event)) return;
    if (ctx_.settings.keyboardAllowed()) handleKeyboard(event);
}

// ---------------------------------------------------------------- drawing

void SettingsScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "Settings");
    drawPanel(target, {{kPanelLeft, 125.f}, {kPanelWidth, 460.f}});

    for (size_t i = 0; i < rows_.size(); ++i) {
        const Row& row = rows_[i];
        const sf::FloatRect bounds = rowBounds(i);
        const bool selected = selected_ == i;

        target.draw(draw::roundedRect(bounds.position, bounds.size, 12.f, sf::Color(255, 255, 255, selected ? 30 : 12),
                                      selected ? theme::kAccent : sf::Color::Transparent, selected ? 2.f : 0.f));
        draw::textLeft(target, ctx_.font, row.label, 22, theme::kText, bounds.position + sf::Vector2f(20.f, kRowHeight / 2.f - 2.f), true);

        if (row.isAction) {
            const sf::FloatRect left = leftArrow(i), right = rightArrow(i);
            const sf::Vector2f size{right.position.x + right.size.x - left.position.x, left.size.y};
            target.draw(draw::roundedRect(left.position, size, 9.f, theme::kAccent));
            draw::textCentered(target, ctx_.font, row.valueText(), 18, theme::kCellText, left.position + size / 2.f - sf::Vector2f(0.f, 2.f), true);
            continue;
        }
        for (const auto& [arrow, label] : {std::pair{leftArrow(i), "<"}, std::pair{rightArrow(i), ">"}}) {
            target.draw(draw::roundedRect(arrow.position, arrow.size, 9.f, theme::kAccent));
            draw::textCentered(target, ctx_.font, label, 22, theme::kCellText, arrow.position + arrow.size / 2.f - sf::Vector2f(0.f, 2.f), true);
        }

        const sf::FloatRect b = bar(i);
        if (row.isSlider) {
            const float fraction = static_cast<float>(row.sliderValue()) / 100.f;
            target.draw(draw::roundedRect({b.position.x, b.position.y + b.size.y / 2.f - 5.f}, {b.size.x, 10.f}, 5.f, sf::Color(255, 255, 255, 40)));
            target.draw(draw::roundedRect({b.position.x, b.position.y + b.size.y / 2.f - 5.f}, {std::max(10.f, b.size.x * fraction), 10.f}, 5.f, theme::kPlayer1));
            sf::CircleShape knob(10.f);
            knob.setOrigin({10.f, 10.f});
            knob.setPosition({b.position.x + b.size.x * fraction, b.position.y + b.size.y / 2.f});
            knob.setFillColor(theme::kText);
            target.draw(knob);
            draw::textLeft(target, ctx_.font, row.valueText(), 18, theme::kTextDim, {rightArrow(i).position.x + kArrowSize + 14.f, b.position.y + b.size.y / 2.f});
        } else {
            draw::textCentered(target, ctx_.font, draw::fitText(ctx_.font, row.valueText(), 20, b.size.x, true), 20, theme::kText, b.position + b.size / 2.f - sf::Vector2f(0.f, 2.f), true);
        }
    }

    const InputMode mode = ctx_.settings.inputMode;
    const char* hint = mode == InputMode::KeyboardOnly ? "Keyboard only: use arrows, Enter and Esc. The mouse is ignored in menus and matches."
                     : mode == InputMode::MouseOnly    ? "Mouse only: click everything. Typing is still allowed for player names."
                                                       : "Use the mouse or the keyboard, whichever you prefer.";
    draw::textCentered(target, ctx_.font, hint, 15, theme::kTextDim, {theme::kWidth / 2.f, 598.f});
    back_.draw(target, ctx_.font, time_);
}

} // namespace bingo
