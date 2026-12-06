#pragma once
#include <deque>
#include <optional>
#include <string>

#include <SFML/Graphics.hpp>

#include "Widgets.hpp"

namespace bingo {

// Short messages between two online players: a fading log plus a one-line input box.
class ChatBox {
public:
    ChatBox();

    void add(const std::string& who, const std::string& text, sf::Color color);
    void update(float dt);

    void open();
    bool typing() const { return typing_; }

    // While typing, feed every event here. Returns the finished message when Enter is pressed.
    std::optional<std::string> handleEvent(const sf::Event& event);

    // The log is drawn bottom-up inside `area`; the input box sits along the bottom of the window.
    void drawLog(sf::RenderTarget& target, const sf::Font& font, sf::FloatRect area) const;
    void drawInput(sf::RenderTarget& target, const sf::Font& font, float time) const;

private:
    struct Line {
        std::string who, text;
        sf::Color   color;
        float       age = 0.f;
    };

    std::deque<Line> lines_;
    TextInput        input_;
    bool             typing_ = false;
};

} // namespace bingo
