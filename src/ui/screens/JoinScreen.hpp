#pragma once
#include <memory>
#include <string>

#include "../../net/Discovery.hpp"
#include "../../net/Session.hpp"
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// Connects to a host (typed address, or picked from games found on the network)
// and waits for the match to arrive.
class JoinScreen : public Screen {
public:
    JoinScreen(AppContext& ctx, std::string playerName);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    static constexpr int kVisibleHosts = 4;
    enum Slot { AddressSlot, ConnectSlot, SearchSlot, HostRow0, HostRow1, HostRow2, HostRow3, BackSlot, SlotCount };

    bool slotAvailable(int slot) const;
    void focus(Slot slot);
    void moveFocus(int step);
    void activate(Slot slot);
    void connectTo(const std::string& host, std::uint16_t port);
    void connectFromField();
    void search();
    void goBack();
    bool busy() const { return session_ != nullptr; }
    sf::FloatRect hostRow(int index) const;
    void handleSession();

    AppContext& ctx_;
    std::string playerName_;
    std::shared_ptr<net::Session> session_;
    net::Scanner scanner_;
    std::string status_;
    bool        statusIsError_ = false;
    bool        helloSent_ = false;
    TextInput   address_;
    Button      connect_;
    Button      search_;
    Button      back_;
    Slot        focus_ = AddressSlot;
    float       time_ = 0.f;
};

} // namespace bingo
