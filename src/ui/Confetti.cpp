#include "Confetti.hpp"

#include <random>

#include "Theme.hpp"

namespace bingo {

void Confetti::burst(int count) {
    std::mt19937 rng{std::random_device{}()};
    auto between = [&](float low, float high) { return std::uniform_real_distribution<float>(low, high)(rng); };
    const sf::Color palette[] = {theme::kAccent, theme::kPlayer1, theme::kPlayer2, theme::kSuccess, {150, 130, 255}};

    for (int i = 0; i < count; ++i) {
        pieces_.push_back({{between(0.f, theme::kWidth), between(-300.f, -10.f)},
                           {between(-40.f, 40.f), between(120.f, 320.f)},
                           palette[i % 5], between(0.f, 360.f), between(-240.f, 240.f)});
    }
}

void Confetti::update(float dt) {
    for (Piece& p : pieces_) {
        p.position += p.velocity * dt;
        p.angle += p.spin * dt;
    }
    std::erase_if(pieces_, [](const Piece& p) { return p.position.y > theme::kHeight + 20.f; });
}

void Confetti::draw(sf::RenderTarget& target) const {
    sf::RectangleShape rect({12.f, 7.f});
    rect.setOrigin({6.f, 3.5f});
    for (const Piece& p : pieces_) {
        rect.setPosition(p.position);
        rect.setRotation(sf::degrees(p.angle));
        rect.setFillColor(p.color);
        target.draw(rect);
    }
}

} // namespace bingo
