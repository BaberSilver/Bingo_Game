#include "MainMenuScreen.hpp"

#include <cmath>

#include "../../storage/SaveFile.hpp"
#include "../Draw.hpp"
#include "../Theme.hpp"
#include "HighScoreScreen.hpp"
#include "HistoryScreen.hpp"
#include "HowToPlayScreen.hpp"
#include "OnlineMenuScreen.hpp"
#include "PlayScreen.hpp"
#include "SettingsScreen.hpp"
#include "SetupScreen.hpp"

namespace bingo {

MainMenuScreen::MainMenuScreen(AppContext& ctx) : ctx_(ctx) {
    const std::optional<Game> saved = savefile::load();

    buttons_.addColumn(
        {{"New Game", [this] { ctx_.screens.goTo<SetupScreen>(); }},
         {"Continue Game", [this] {
              if (auto game = savefile::load()) ctx_.screens.goTo<PlayScreen>(*game);
          }},
         {"Play Online", [this] { ctx_.screens.goTo<OnlineMenuScreen>(); }},
         {"Game History", [this] { ctx_.screens.goTo<HistoryScreen>(); }},
         {"High Scores", [this] { ctx_.screens.goTo<HighScoreScreen>(); }},
         {"How to Play", [this] { ctx_.screens.goTo<HowToPlayScreen>(); }},
         {"Settings", [this] { ctx_.screens.goTo<SettingsScreen>(); }},
         {"Exit", [this] { ctx_.screens.quit(); }}},
        theme::kWidth / 2.f, 218.f, {340.f, 46.f}, 8.f, theme::kAccent);

    buttons_.button(1).setEnabled(saved.has_value());
}

void MainMenuScreen::handleEvent(const sf::Event& event) {
    buttons_.handleEvent(event, ctx_);
}

void MainMenuScreen::drawLogo(sf::RenderTarget& target) const {
    const char letters[] = {'B', 'I', 'N', 'G', 'O'};
    const sf::Color colors[] = {theme::kPlayer1, theme::kAccent, theme::kPlayer2, {150, 130, 255}, theme::kSuccess};
    const float radius = 40.f, gap = 100.f;
    const float startX = theme::kWidth / 2.f - gap * 2.f;

    for (int i = 0; i < 5; ++i) {
        const float bob = std::sin(time_ * 2.f + i * 0.9f) * 6.f;
        const sf::Vector2f center{startX + gap * i, 110.f + bob};

        draw::shadow(target, center - sf::Vector2f(radius, radius), {radius * 2.f, radius * 2.f}, radius, 10.f, 100);
        sf::CircleShape ball(radius);
        ball.setOrigin({radius, radius});
        ball.setPosition(center);
        ball.setFillColor(colors[i]);
        target.draw(ball);

        sf::CircleShape shine(radius * 0.7f);
        shine.setOrigin({radius * 0.7f, radius * 0.7f});
        shine.setPosition(center - sf::Vector2f(radius * 0.18f, radius * 0.22f));
        shine.setFillColor(sf::Color(255, 255, 255, 50));
        target.draw(shine);

        sf::CircleShape label(radius * 0.58f);
        label.setOrigin({radius * 0.58f, radius * 0.58f});
        label.setPosition(center);
        label.setFillColor(theme::kCell);
        target.draw(label);

        draw::textCentered(target, ctx_.font, std::string(1, letters[i]), 44, theme::kCellText, center, true);
    }
    draw::textCentered(target, ctx_.font, "Two players  |  one number at a time  |  first full line set wins",
                       17, theme::kTextDim, {theme::kWidth / 2.f, 190.f});
}

void MainMenuScreen::draw(sf::RenderTarget& target) {
    drawLogo(target);
    buttons_.draw(target, ctx_.font, time_);
}

} // namespace bingo
