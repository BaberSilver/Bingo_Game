#pragma once
#include "../../core/Game.hpp"
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// Choose opponent, board size and player names before a new match.
class SetupScreen : public Screen {
public:
    explicit SetupScreen(AppContext& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    enum Slot { Name1, Name2, OpponentRow, SizeRow, Start, Back, SlotCount };

    void focus(Slot slot);
    void moveFocus(int step);
    void changeSize(int delta);
    void changeOpponent(int delta);
    void adjust(Slot slot, int delta);
    void activate(Slot slot);
    void startGame();
    void goBack();
    bool handleMouse(const sf::Event& event);
    bool handleKeyboard(const sf::Event& event);

    // A labelled row with "-" / "+" buttons on the right.
    void drawSelector(sf::RenderTarget& target, sf::FloatRect row, const std::string& label,
                      const std::string& value, bool focused) const;

    AppContext& ctx_;
    TextInput   name1_;
    TextInput   name2_;
    Button      start_;
    Button      back_;
    Slot        focus_ = Name1;
    int         boardSize_ = 5;
    Opponent    opponent_ = Opponent::Human;
    float       time_ = 0.f;
};

} // namespace bingo
