#include "HowToPlayScreen.hpp"

#include <array>

#include "../Draw.hpp"
#include "../Theme.hpp"
#include "MainMenuScreen.hpp"

namespace bingo {
namespace {
const sf::FloatRect kPanel{{150.f, 135.f}, {980.f, 450.f}};

struct Step {
    const char* heading;
    const char* body;
};

const std::array<Step, 4> kSteps = {{
    {"1. Two cards", "Each player gets an N x N card holding the numbers 1 to N x N in a different random order."},
    {"2. Take turns", "On your turn pick any number on your own card. It is crossed out on BOTH cards."},
    {"3. Make lines", "A full row, column or diagonal of crossed-out numbers is one line."},
    {"4. Win", "The first card with N complete lines wins. A 5 x 5 card needs 5 lines."},
}};
} // namespace

HowToPlayScreen::HowToPlayScreen(AppContext& ctx) : ctx_(ctx) {
    back_.addColumn({{"Back", [this] { ctx_.screens.goTo<MainMenuScreen>(); }}},
                    theme::kWidth / 2.f, 610.f, {240.f, 50.f}, 0.f, theme::kAccent);
}

void HowToPlayScreen::handleEvent(const sf::Event& event) {
    if (back_.handleEvent(event, ctx_)) return;
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (key && key->code == sf::Keyboard::Key::Escape && ctx_.settings.keyboardAllowed()) {
        ctx_.screens.goTo<MainMenuScreen>();
    }
}

// A 3 x 3 card with the main diagonal crossed out.
// A 3 x 3 card with the main diagonal crossed out.
void HowToPlayScreen::drawExampleBoard(sf::RenderTarget& target, sf::Vector2f origin) const {
    const float cell = 62.f;
    const int numbers[3][3] = {{4, 9, 2}, {7, 1, 8}, {3, 6, 5}};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            const sf::Vector2f pos = origin + sf::Vector2f(c * cell, r * cell);
            const bool crossed = r == c;
            target.draw(draw::roundedRect(pos + sf::Vector2f(3.f, 3.f), {cell - 6.f, cell - 6.f}, 10.f,
                                          crossed ? theme::kCellMarked : theme::kCell,
                                          crossed ? theme::kAccent : sf::Color::Transparent, crossed ? 3.f : 0.f));
            const sf::Vector2f center = pos + sf::Vector2f(cell, cell) / 2.f;
            if (crossed) {
                sf::CircleShape stamp(18.f);
                stamp.setOrigin({18.f, 18.f});
                stamp.setPosition(center);
                stamp.setFillColor(theme::withAlpha(theme::kPlayer1, 90));
                stamp.setOutlineColor(theme::kPlayer1);
                stamp.setOutlineThickness(3.f);
                target.draw(stamp);
            }
            draw::textCentered(target, ctx_.font, std::to_string(numbers[r][c]), 24,
                               crossed ? sf::Color(255, 255, 255, 80) : theme::kCellText, center - sf::Vector2f(0.f, 2.f), true);
        }
    }
    draw::textCentered(target, ctx_.font, "One line (diagonal)", 15, theme::kTextDim, origin + sf::Vector2f(cell * 1.5f, cell * 3.f + 22.f));
}

void HowToPlayScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "How to Play");
    drawPanel(target, kPanel);

    float y = 185.f;
    for (const Step& step : kSteps) {
        draw::textLeft(target, ctx_.font, step.heading, 24, theme::kAccent, {kPanel.position.x + 40.f, y}, true);

        sf::Text body = draw::makeText(ctx_.font, draw::wrapText(ctx_.font, step.body, 18, 520.f), 18, theme::kText);
        body.setPosition({kPanel.position.x + 40.f, y + 22.f});
        target.draw(body);
        y += 98.f;
    }
    drawExampleBoard(target, {kPanel.position.x + 650.f, 230.f});
    back_.draw(target, ctx_.font, time_);
}

} // namespace bingo
