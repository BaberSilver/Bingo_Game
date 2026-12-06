#pragma once
#include <vector>

#include "../../storage/Records.hpp"
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// Recent matches, newest first. Scroll with the wheel or Up/Down.
class HistoryScreen : public Screen {
public:
    explicit HistoryScreen(AppContext& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    void scroll(int rows);

    AppContext& ctx_;
    std::vector<records::HistoryEntry> entries_;
    ButtonGroup back_;
    int   firstRow_ = 0;
    float time_ = 0.f;
};

} // namespace bingo
