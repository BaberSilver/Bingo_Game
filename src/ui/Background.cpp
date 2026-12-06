#include "Background.hpp"

#include <cmath>
#include <random>

#include "Draw.hpp"
#include "Theme.hpp"

namespace bingo {
namespace {
constexpr int kBallCount = 16;
}

Background::Background(const sf::Font& font) : font_(font) {
    std::mt19937 rng{std::random_device{}()};
    auto between = [&](float low, float high) { return std::uniform_real_distribution<float>(low, high)(rng); };
    const sf::Color palette[] = {theme::kPlayer1, theme::kPlayer2, theme::kAccent, {140, 120, 255}};

    for (int i = 0; i < kBallCount; ++i) {
        balls_.push_back({{between(0.f, theme::kWidth), between(0.f, theme::kHeight)},
                          between(10.f, 28.f), between(18.f, 44.f), between(0.f, 6.28f),
                          static_cast<int>(between(1.f, 75.f)), palette[i % 4]});
    }
}

void Background::update(float dt) {
    time_ += dt;
    for (Ball& ball : balls_) {
        ball.position.y -= ball.speed * dt;
        if (ball.position.y < -ball.radius * 2.f) ball.position.y = theme::kHeight + ball.radius * 2.f;
    }
}

void Background::draw(sf::RenderTarget& target) const {
    draw::verticalGradient(target, {{0.f, 0.f}, {theme::kWidth, theme::kHeight}},
                           theme::kBackgroundTop, theme::kBackgroundBottom);

    for (const Ball& ball : balls_) {
        const sf::Vector2f center{ball.position.x + std::sin(time_ * 0.6f + ball.sway) * 18.f, ball.position.y};

        sf::CircleShape disc(ball.radius);
        disc.setOrigin({ball.radius, ball.radius});
        disc.setPosition(center);
        disc.setFillColor(theme::withAlpha(ball.color, 38));
        target.draw(disc);

        sf::CircleShape label(ball.radius * 0.55f);
        label.setOrigin({ball.radius * 0.55f, ball.radius * 0.55f});
        label.setPosition(center);
        label.setFillColor(sf::Color(255, 255, 255, 30));
        target.draw(label);

        draw::textCentered(target, font_, std::to_string(ball.number),
                           static_cast<unsigned>(ball.radius * 0.6f), sf::Color(255, 255, 255, 60), center, true);
    }
}

} // namespace bingo
