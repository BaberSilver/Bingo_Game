#pragma once
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

class MainMenuScreen : public Screen {
public:
    explicit MainMenuScreen(AppContext& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    void drawLogo(sf::RenderTarget& target) const;

    AppContext&  ctx_;
    ButtonGroup  buttons_;
    float        time_ = 0.f;
};

} // namespace bingo
