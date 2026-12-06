#pragma once
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// Entry point for two-machine play: pick a name, then host or join.
class OnlineMenuScreen : public Screen {
public:
    explicit OnlineMenuScreen(AppContext& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    enum Slot { NameSlot, HostSlot, JoinSlot, BackSlot, SlotCount };

    void focus(Slot slot);
    void activate(Slot slot);
    Button& buttonFor(Slot slot);
    std::string playerName() const;

    AppContext& ctx_;
    TextInput   name_;
    Button      host_;
    Button      join_;
    Button      back_;
    Slot        focus_ = NameSlot;
    float       time_ = 0.f;
};

} // namespace bingo
