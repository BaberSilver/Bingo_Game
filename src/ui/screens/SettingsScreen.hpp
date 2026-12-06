#pragma once
#include <functional>
#include <string>
#include <vector>

#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// Input mode, volumes and music choice. Changes apply and save immediately.
class SettingsScreen : public Screen {
public:
    explicit SettingsScreen(AppContext& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    struct Row {
        std::string                label;
        bool                       isSlider;
        bool                       isAction = false;      // one wide button instead of < value >
        std::function<std::string()> valueText;
        std::function<int()>       sliderValue;           // sliders only, 0..100
        std::function<void(int)>   setSlider;             // sliders only
        std::function<void(int)>   step;                  // -1 / +1
    };

    void buildRows();
    sf::FloatRect rowBounds(size_t row) const;
    sf::FloatRect leftArrow(size_t row) const;
    sf::FloatRect rightArrow(size_t row) const;
    sf::FloatRect bar(size_t row) const;

    void changeRow(size_t row, int direction);
    void dragSlider(size_t row, float mouseX);
    void select(size_t row);
    void goBack();

    bool handleMouse(const sf::Event& event);
    bool handleKeyboard(const sf::Event& event);

    AppContext&      ctx_;
    std::vector<Row> rows_;
    Button           back_;
    size_t           selected_ = 0;       // rows_.size() means the Back button
    int              dragging_ = -1;
    float            time_ = 0.f;
};

} // namespace bingo
