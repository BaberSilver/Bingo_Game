#pragma once
#include <memory>
#include <string>

#include "../../net/Discovery.hpp"
#include "../../net/Session.hpp"
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// Waits for a friend to join, then creates the match and starts it.
class HostScreen : public Screen {
public:
    HostScreen(AppContext& ctx, std::string hostName);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    void startListening();
    void startMatch(const net::Message& hello);
    void changeSize(int delta);
    void cancel();

    AppContext& ctx_;
    std::string hostName_;
    std::shared_ptr<net::Session> session_;
    net::Beacon beacon_;        // lets friends on the same network find this game
    std::string note_;          // last problem, shown under the status line
    std::string address_;
    Button      cancel_;
    int         boardSize_ = 5;
    float       time_ = 0.f;
};

} // namespace bingo
