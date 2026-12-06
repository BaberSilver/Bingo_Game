#include "HistoryScreen.hpp"

#include <algorithm>

#include "../Draw.hpp"
#include "../Theme.hpp"
#include "MainMenuScreen.hpp"

namespace bingo {
namespace {
constexpr int   kVisibleRows = 9;
constexpr float kRowHeight   = 40.f;
const sf::FloatRect kPanel{{190.f, 135.f}, {900.f, 440.f}};
constexpr float kColumnX[] = {225.f, 290.f, 500.f, 710.f, 920.f, 1010.f};
}

HistoryScreen::HistoryScreen(AppContext& ctx) : ctx_(ctx), entries_(records::loadHistory()) {
    back_.addColumn({{"Back", [this] { ctx_.screens.goTo<MainMenuScreen>(); }}},
                    theme::kWidth / 2.f, 610.f, {240.f, 50.f}, 0.f, theme::kAccent);
}

void HistoryScreen::scroll(int rows) {
    const int maxFirst = std::max(0, static_cast<int>(entries_.size()) - kVisibleRows);
    firstRow_ = std::clamp(firstRow_ + rows, 0, maxFirst);
}

void HistoryScreen::handleEvent(const sf::Event& event) {
    if (back_.handleEvent(event, ctx_)) return;

    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        if (ctx_.settings.mouseAllowed()) scroll(wheel->delta > 0 ? -1 : 1);
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && ctx_.settings.keyboardAllowed()) {
        if (key->code == sf::Keyboard::Key::Escape) ctx_.screens.goTo<MainMenuScreen>();
        else if (key->code == sf::Keyboard::Key::PageDown) scroll(kVisibleRows);
        else if (key->code == sf::Keyboard::Key::PageUp) scroll(-kVisibleRows);
    }
}

void HistoryScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "Game History");
    drawPanel(target, kPanel);

    if (entries_.empty()) {
        draw::textCentered(target, ctx_.font, "No games played yet", 26, theme::kTextDim, {theme::kWidth / 2.f, 355.f});
        back_.draw(target, ctx_.font, time_);
        return;
    }

    const float headerY = 170.f;
    const char* headers[] = {"#", "Player 1", "Player 2", "Winner", "Picks", "Board"};
    for (int i = 0; i < 6; ++i) draw::textLeft(target, ctx_.font, headers[i], 16, theme::kAccent, {kColumnX[i], headerY}, true);

    const int count = std::min(kVisibleRows, static_cast<int>(entries_.size()) - firstRow_);
    for (int i = 0; i < count; ++i) {
        const int index = firstRow_ + i;
        const records::HistoryEntry& e = entries_[static_cast<size_t>(index)];
        const float y = 215.f + i * kRowHeight;

        if (i % 2 == 0) {
            target.draw(draw::roundedRect({kPanel.position.x + 14.f, y - kRowHeight / 2.f + 2.f},
                                          {kPanel.size.x - 28.f, kRowHeight - 4.f}, 8.f, sf::Color(255, 255, 255, 14)));
        }
        const bool noWinner = e.winner.empty();
        draw::textLeft(target, ctx_.font, std::to_string(index + 1), 18, theme::kTextDim, {kColumnX[0], y});
        draw::textLeft(target, ctx_.font, draw::fitText(ctx_.font, e.player1, 19, 190.f), 19,
                       e.winner == e.player1 && !noWinner ? theme::kPlayer1 : theme::kText, {kColumnX[1], y});
        draw::textLeft(target, ctx_.font, draw::fitText(ctx_.font, e.player2, 19, 190.f), 19,
                       e.winner == e.player2 && !noWinner ? theme::kPlayer2 : theme::kText, {kColumnX[2], y});
        draw::textLeft(target, ctx_.font, noWinner ? "no winner" : draw::fitText(ctx_.font, e.winner, 19, 190.f), 19,
                       noWinner ? theme::kTextDim : theme::kAccent, {kColumnX[3], y}, !noWinner);
        draw::textLeft(target, ctx_.font, std::to_string(e.turns), 19, theme::kText, {kColumnX[4], y});
        draw::textLeft(target, ctx_.font, std::to_string(e.boardSize) + "x" + std::to_string(e.boardSize), 19, theme::kText, {kColumnX[5], y});
    }

    if (entries_.size() > static_cast<size_t>(kVisibleRows)) {
        draw::textRight(target, ctx_.font,
                        std::to_string(firstRow_ + 1) + "-" + std::to_string(firstRow_ + count) + " of " + std::to_string(entries_.size()),
                        14, theme::kTextDim, {kPanel.position.x + kPanel.size.x - 20.f, kPanel.position.y + kPanel.size.y - 14.f});
    }
    back_.draw(target, ctx_.font, time_);
}

} // namespace bingo
