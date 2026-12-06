#pragma once
#include <vector>

#include "../../storage/Records.hpp"
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

class HighScoreScreen : public Screen {
public:
    explicit HighScoreScreen(AppContext& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    AppContext& ctx_;
    std::vector<records::ScoreEntry> scores_;
    ButtonGroup back_;
    float time_ = 0.f;
};

} // namespace bingo
