#pragma once
#include <memory>
#include <string>

#include "../../net/Session.hpp"
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// Connects to a host and waits for the match to arrive.
class JoinScreen : public Screen {
public:
    JoinScreen(AppContext& ctx, std::string playerName);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    enum Slot { AddressSlot, ConnectSlot, BackSlot, SlotCount };

    void focus(Slot slot);
    void activate(Slot slot);
    void connect();
    void goBack();
    bool busy() const { return session_ != nullptr; }

    AppContext& ctx_;
    std::string playerName_;
    std::shared_ptr<net::Session> session_;
    std::string status_;
    bool        statusIsError_ = false;
    bool        helloSent_ = false;
    TextInput   address_;
    Button      connect_;
    Button      back_;
    Slot        focus_ = AddressSlot;
    float       time_ = 0.f;
};

} // namespace bingo
