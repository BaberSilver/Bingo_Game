#pragma once
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

class HowToPlayScreen : public Screen {
public:
    explicit HowToPlayScreen(AppContext& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    void drawExampleBoard(sf::RenderTarget& target, sf::Vector2f origin) const;

    AppContext& ctx_;
    ButtonGroup back_;
    float time_ = 0.f;
};

} // namespace bingo
