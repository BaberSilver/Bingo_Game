#pragma once
#include <SFML/Graphics/Color.hpp>

namespace bingo::theme {

constexpr float kWidth  = 1280.f;   // logical canvas; the window scales it to fit
constexpr float kHeight = 720.f;

const sf::Color kBackgroundTop{34, 22, 84};
const sf::Color kBackgroundBottom{12, 8, 36};
const sf::Color kPanel{255, 255, 255, 22};
const sf::Color kPanelBorder{255, 255, 255, 60};

const sf::Color kText{244, 241, 255};
const sf::Color kTextDim{176, 168, 214};
const sf::Color kAccent{255, 183, 3};      // amber: primary actions, highlights
const sf::Color kDanger{255, 92, 110};
const sf::Color kSuccess{72, 214, 160};

const sf::Color kPlayer1{46, 196, 182};    // teal
const sf::Color kPlayer2{255, 99, 160};    // pink

const sf::Color kCell{248, 245, 255};
const sf::Color kCellText{38, 28, 84};
const sf::Color kCellMarked{70, 58, 120};

inline sf::Color withAlpha(sf::Color c, std::uint8_t alpha) { c.a = alpha; return c; }

inline sf::Color lighten(sf::Color c, int amount) {
    auto up = [&](std::uint8_t v) { return static_cast<std::uint8_t>(v + amount > 255 ? 255 : v + amount); };
    return {up(c.r), up(c.g), up(c.b), c.a};
}

inline sf::Color darken(sf::Color c, int amount) {
    auto down = [&](std::uint8_t v) { return static_cast<std::uint8_t>(v - amount < 0 ? 0 : v - amount); };
    return {down(c.r), down(c.g), down(c.b), c.a};
}

} // namespace bingo::theme
