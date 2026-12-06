#include "HighScoreScreen.hpp"

#include <algorithm>

#include "../Draw.hpp"
#include "../Theme.hpp"
#include "MainMenuScreen.hpp"

namespace bingo {
namespace {
const sf::FloatRect kPanel{{340.f, 135.f}, {600.f, 450.f}};
constexpr float kRowHeight = 38.f;
}

HighScoreScreen::HighScoreScreen(AppContext& ctx) : ctx_(ctx), scores_(records::loadScores()) {
    back_.addColumn({{"Back", [this] { ctx_.screens.goTo<MainMenuScreen>(); }}},
                    theme::kWidth / 2.f, 610.f, {240.f, 50.f}, 0.f, theme::kAccent);
}

void HighScoreScreen::handleEvent(const sf::Event& event) {
    if (back_.handleEvent(event, ctx_)) return;
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (key && key->code == sf::Keyboard::Key::Escape && ctx_.settings.keyboardAllowed()) {
        ctx_.screens.goTo<MainMenuScreen>();
    }
}

void HighScoreScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "High Scores");
    drawPanel(target, kPanel);

    if (scores_.empty()) {
        draw::textCentered(target, ctx_.font, "Win a game to get on the board", 24, theme::kTextDim, {theme::kWidth / 2.f, 360.f});
        back_.draw(target, ctx_.font, time_);
        return;
    }

    const sf::Color medals[] = {{255, 200, 40}, {200, 205, 220}, {205, 127, 50}};
    const int best = scores_.front().wins;
    const float left = kPanel.position.x + 30.f, barLeft = kPanel.position.x + 270.f, barWidth = 220.f;

    draw::textLeft(target, ctx_.font, "Player", 16, theme::kAccent, {left + 50.f, 172.f}, true);
    draw::textRight(target, ctx_.font, "Wins", 16, theme::kAccent, {kPanel.position.x + kPanel.size.x - 30.f, 172.f}, true);

    for (size_t i = 0; i < scores_.size(); ++i) {
        const float y = 212.f + static_cast<float>(i) * kRowHeight;
        const records::ScoreEntry& s = scores_[i];

        const sf::Color badge = i < 3 ? medals[i] : sf::Color(255, 255, 255, 40);
        sf::CircleShape medal(14.f);
        medal.setOrigin({14.f, 14.f});
        medal.setPosition({left + 14.f, y});
        medal.setFillColor(badge);
        target.draw(medal);
        draw::textCentered(target, ctx_.font, std::to_string(i + 1), 16, i < 3 ? theme::kCellText : theme::kText, {left + 14.f, y - 2.f}, true);

        draw::textLeft(target, ctx_.font, draw::fitText(ctx_.font, s.name, 20, 190.f, true), 20, theme::kText, {left + 50.f, y}, true);

        const float width = barWidth * static_cast<float>(s.wins) / static_cast<float>(best);
        target.draw(draw::roundedRect({barLeft, y - 7.f}, {barWidth, 14.f}, 7.f, sf::Color(255, 255, 255, 20)));
        target.draw(draw::roundedRect({barLeft, y - 7.f}, {std::max(14.f, width), 14.f}, 7.f, i < 3 ? medals[i] : theme::kPlayer1));
        draw::textRight(target, ctx_.font, std::to_string(s.wins), 20, theme::kText, {kPanel.position.x + kPanel.size.x - 30.f, y}, true);
    }
    back_.draw(target, ctx_.font, time_);
}

} // namespace bingo
