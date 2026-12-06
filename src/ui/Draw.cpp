#include "Draw.hpp"

#include <algorithm>
#include <cmath>

namespace bingo::draw {
namespace {

constexpr float kPi = 3.14159265358979f;
constexpr int   kCornerSteps = 8;

} // namespace

sf::ConvexShape roundedRect(sf::Vector2f position, sf::Vector2f size, float radius,
                            sf::Color fill, sf::Color outline, float outlineThickness) {
    radius = std::min({radius, size.x / 2.f, size.y / 2.f});
    sf::ConvexShape shape(static_cast<size_t>(4 * (kCornerSteps + 1)));

    // Corner centers in clockwise order, each sweeping 90 degrees.
    const sf::Vector2f centers[4] = {
        {size.x - radius, radius}, {size.x - radius, size.y - radius},
        {radius, size.y - radius}, {radius, radius}};
    size_t index = 0;
    for (int corner = 0; corner < 4; ++corner) {
        for (int step = 0; step <= kCornerSteps; ++step) {
            const float angle = (-90.f + 90.f * corner + 90.f * step / kCornerSteps) * kPi / 180.f;
            shape.setPoint(index++, centers[corner] + sf::Vector2f(std::cos(angle), std::sin(angle)) * radius);
        }
    }
    shape.setPosition(position);
    shape.setFillColor(fill);
    shape.setOutlineColor(outline);
    shape.setOutlineThickness(outlineThickness);
    return shape;
}

void shadow(sf::RenderTarget& target, sf::Vector2f position, sf::Vector2f size, float radius,
            float spread, std::uint8_t alpha) {
    // A few stacked, fading layers fake a blur.
    for (int layer = 3; layer >= 1; --layer) {
        const float grow = spread * layer / 3.f;
        target.draw(roundedRect(position + sf::Vector2f(-grow, -grow + spread * 0.5f),
                                size + sf::Vector2f(grow * 2.f, grow * 2.f), radius + grow,
                                sf::Color(0, 0, 0, static_cast<std::uint8_t>(alpha / (layer + 1)))));
    }
}

void verticalGradient(sf::RenderTarget& target, sf::FloatRect area, sf::Color top, sf::Color bottom) {
    sf::VertexArray quad(sf::PrimitiveType::TriangleStrip, 4);
    const sf::Vector2f p = area.position, s = area.size;
    quad[0] = {p, top};
    quad[1] = {{p.x + s.x, p.y}, top};
    quad[2] = {{p.x, p.y + s.y}, bottom};
    quad[3] = {{p.x + s.x, p.y + s.y}, bottom};
    target.draw(quad);
}

sf::Text makeText(const sf::Font& font, const std::string& string, unsigned size, sf::Color color, bool bold) {
    sf::Text text(font, sf::String::fromUtf8(string.begin(), string.end()), size);
    text.setFillColor(color);
    if (bold) text.setStyle(sf::Text::Bold);
    return text;
}

void textCentered(sf::RenderTarget& target, const sf::Font& font, const std::string& string,
                  unsigned size, sf::Color color, sf::Vector2f center, bool bold) {
    sf::Text text = makeText(font, string, size, color, bold);
    const sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({b.position.x + b.size.x / 2.f, b.position.y + b.size.y / 2.f});
    text.setPosition(center);
    target.draw(text);
}

void textLeft(sf::RenderTarget& target, const sf::Font& font, const std::string& string,
              unsigned size, sf::Color color, sf::Vector2f position, bool bold) {
    sf::Text text = makeText(font, string, size, color, bold);
    const sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({b.position.x, b.position.y + b.size.y / 2.f});
    text.setPosition(position);
    target.draw(text);
}

void textRight(sf::RenderTarget& target, const sf::Font& font, const std::string& string,
               unsigned size, sf::Color color, sf::Vector2f position, bool bold) {
    sf::Text text = makeText(font, string, size, color, bold);
    const sf::FloatRect b = text.getLocalBounds();
    text.setOrigin({b.position.x + b.size.x, b.position.y + b.size.y / 2.f});
    text.setPosition(position);
    target.draw(text);
}

std::string fitText(const sf::Font& font, std::string string, unsigned size, float maxWidth, bool bold) {
    if (makeText(font, string, size, sf::Color::White, bold).getLocalBounds().size.x <= maxWidth) return string;
    while (!string.empty()) {
        string.pop_back();
        const std::string candidate = string + "...";
        if (makeText(font, candidate, size, sf::Color::White, bold).getLocalBounds().size.x <= maxWidth) return candidate;
    }
    return "...";
}

std::string wrapText(const sf::Font& font, const std::string& string, unsigned size, float maxWidth) {
    std::string wrapped, line, word;
    auto widthOf = [&](const std::string& text) {
        return makeText(font, text, size, sf::Color::White).getLocalBounds().size.x;
    };
    auto flushWord = [&] {
        if (word.empty()) return;
        const std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && widthOf(candidate) > maxWidth) {
            wrapped += line + "\n";
            line = word;
        } else {
            line = candidate;
        }
        word.clear();
    };
    for (char c : string) {
        if (c == ' ') flushWord();
        else word.push_back(c);
    }
    flushWord();
    return wrapped + line;
}

} // namespace bingo::draw
