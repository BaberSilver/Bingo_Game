#pragma once
#include <string>

#include <SFML/Graphics.hpp>

namespace bingo::draw {

// Rounded rectangle with its top-left corner at `position`.
sf::ConvexShape roundedRect(sf::Vector2f position, sf::Vector2f size, float radius,
                            sf::Color fill, sf::Color outline = sf::Color::Transparent,
                            float outlineThickness = 0.f);

// Soft shadow under a rounded rectangle.
void shadow(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size, float radius,
            float spread = 10.f, std::uint8_t alpha = 70);

void verticalGradient(sf::RenderTarget& target, sf::FloatRect area, sf::Color top, sf::Color bottom);

sf::Text makeText(const sf::Font& font, const std::string& string, unsigned size,
                  sf::Color color, bool bold = false);

// Draws text centered on `center`.
void textCentered(sf::RenderTarget& target, const sf::Font& font, const std::string& string,
                  unsigned size, sf::Color color, sf::Vector2f center, bool bold = false);

// Draws text with its left edge at `position.x` and vertical middle at `position.y`.
void textLeft(sf::RenderTarget& target, const sf::Font& font, const std::string& string,
              unsigned size, sf::Color color, sf::Vector2f position, bool bold = false);

// Draws text with its right edge at `position.x` and vertical middle at `position.y`.
void textRight(sf::RenderTarget& target, const sf::Font& font, const std::string& string,
               unsigned size, sf::Color color, sf::Vector2f position, bool bold = false);

// Shrinks a name with "..." so it fits in `maxWidth` pixels.
std::string fitText(const sf::Font& font, std::string string, unsigned size, float maxWidth, bool bold = false);

// Inserts line breaks so no line is wider than `maxWidth` pixels.
std::string wrapText(const sf::Font& font, const std::string& string, unsigned size, float maxWidth);

} // namespace bingo::draw
