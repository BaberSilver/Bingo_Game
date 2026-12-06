#pragma once
#include <vector>

#include <SFML/Graphics.hpp>

namespace bingo {

// Falling paper pieces for the victory screen.
class Confetti {
public:
    void burst(int count);
    void update(float dt);
    void draw(sf::RenderTarget& target) const;
    bool active() const { return !pieces_.empty(); }
    void clear() { pieces_.clear(); }

private:
    struct Piece {
        sf::Vector2f position;
        sf::Vector2f velocity;
        sf::Color    color;
        float        angle;
        float        spin;
    };
    std::vector<Piece> pieces_;
};

} // namespace bingo
