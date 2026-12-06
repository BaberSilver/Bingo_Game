#pragma once
#include <functional>
#include <string>
#include <vector>

#include <SFML/Graphics.hpp>

#include "Screen.hpp"

namespace bingo {

// A rounded push button. State (hover / keyboard focus) is set by its owner.
class Button {
public:
    Button(std::string label, sf::FloatRect bounds, sf::Color color);

    bool contains(sf::Vector2f point) const { return bounds_.contains(point); }
    void setLabel(std::string label) { label_ = std::move(label); }
    void setFocused(bool focused) { focused_ = focused; }
    void setEnabled(bool enabled) { enabled_ = enabled; }
    bool enabled() const { return enabled_; }
    const sf::FloatRect& bounds() const { return bounds_; }

    void draw(sf::RenderTarget& target, const sf::Font& font, float time) const;

private:
    std::string label_;
    sf::FloatRect bounds_;
    sf::Color     color_;
    bool          focused_ = false;
    bool          enabled_ = true;
};

// A group of buttons navigated by mouse hover/click and/or Up/Down/Enter,
// depending on the input mode in the settings.
class ButtonGroup {
public:
    struct Entry {
        Button                button;
        std::function<void()> onActivate;
    };

    // Stacks buttons vertically, centered on `centerX`.
    void addColumn(const std::vector<std::pair<std::string, std::function<void()>>>& items,
                   float centerX, float top, sf::Vector2f size, float gap, sf::Color color);

    void add(Button button, std::function<void()> onActivate);

    // Returns true if the event was used.
    bool handleEvent(const sf::Event& event, AppContext& ctx);
    void draw(sf::RenderTarget& target, const sf::Font& font, float time) const;
    void setFocus(size_t index);
    Button& button(size_t index) { return entries_[index].button; }

    // Turn off Up/Down/Enter handling when the owning screen uses those keys itself.
    void setKeyboardNavigation(bool enabled) { keyboardNav_ = enabled; }

private:
    void activate(size_t index, AppContext& ctx);
    void moveFocus(int step);

    std::vector<Entry> entries_;
    size_t             focus_ = 0;
    bool               keyboardNav_ = true;
};

// Single-line text box (printable ASCII only). Ctrl+V pastes from the clipboard.
class TextInput {
public:
    TextInput(std::string placeholder, sf::FloatRect bounds, sf::Color accent, size_t maxLength = 14);

    void setText(std::string text);

    void setFocused(bool focused) { focused_ = focused; }
    bool focused() const { return focused_; }
    bool contains(sf::Vector2f point) const { return bounds_.contains(point); }
    const std::string& text() const { return text_; }
    // Typed text, or the placeholder when the box is empty.
    std::string valueOrPlaceholder() const { return text_.empty() ? placeholder_ : text_; }

    void handleEvent(const sf::Event& event);
    void draw(sf::RenderTarget& target, const sf::Font& font, float time) const;

private:
    std::string   text_;
    std::string   placeholder_;
    sf::FloatRect bounds_;
    sf::Color     accent_;
    size_t        maxLength_;
    bool          focused_ = false;
};

// A labelled row with "-" / "+" buttons on the right showing `value` in between.
void drawSelectorRow(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect row,
                     const std::string& label, const std::string& value, bool focused);
sf::FloatRect selectorMinus(sf::FloatRect row);
sf::FloatRect selectorPlus(sf::FloatRect row);

// Text panel with a translucent card look, used behind page content.
void drawPanel(sf::RenderTarget& target, sf::FloatRect area, float radius = 22.f);

// Page title with an accent underline.
void drawTitle(sf::RenderTarget& target, const sf::Font& font, const std::string& title, float y = 70.f);

} // namespace bingo
