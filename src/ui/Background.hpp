#pragma once
#include <vector>

#include <SFML/Graphics.hpp>

namespace bingo {

// Gradient backdrop with slowly drifting bingo balls, shared by every screen.
class Background {
public:
    explicit Background(const sf::Font& font);

    void update(float dt);
    void draw(sf::RenderTarget& target) const;

private:
    struct Ball {
        sf::Vector2f position;
        float        speed;
        float        radius;
        float        sway;
        int          number;
        sf::Color    color;
    };

    const sf::Font& font_;
    std::vector<Ball> balls_;
    float time_ = 0.f;
};

} // namespace bingo
