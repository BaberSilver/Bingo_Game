#include "SetupScreen.hpp"

#include <algorithm>

#include "../../storage/SaveFile.hpp"
#include "../Draw.hpp"
#include "../Theme.hpp"
#include "MainMenuScreen.hpp"
#include "PlayScreen.hpp"

namespace bingo {
namespace {

constexpr float kPanelLeft = 330.f, kPanelWidth = 620.f;
constexpr float kFieldHeight = 50.f;
const float kFieldLeft = kPanelLeft + 40.f, kFieldWidth = kPanelWidth - 80.f;

const sf::FloatRect kNameRow1{{kFieldLeft, 190.f}, {kFieldWidth, kFieldHeight}};
const sf::FloatRect kNameRow2{{kFieldLeft, 270.f}, {kFieldWidth, kFieldHeight}};
const sf::FloatRect kOpponentRow{{kFieldLeft, 345.f}, {kFieldWidth, kFieldHeight}};
const sf::FloatRect kSizeRow{{kFieldLeft, 405.f}, {kFieldWidth, kFieldHeight}};

const char* opponentName(Opponent opponent) {
    switch (opponent) {
        case Opponent::Human:  return "Friend";
        case Opponent::Easy:   return "Computer: Easy";
        case Opponent::Normal: return "Computer: Normal";
        case Opponent::Hard:   return "Computer: Hard";
    }
    return "";
}

} // namespace

SetupScreen::SetupScreen(AppContext& ctx)
    : ctx_(ctx),
      name1_("Player 1", kNameRow1, theme::kPlayer1),
      name2_("Player 2", kNameRow2, theme::kPlayer2),
      start_("Start Game", {{kFieldLeft, 500.f}, {kPanelWidth / 2.f - 50.f, 54.f}}, theme::kAccent),
      back_("Back", {{kPanelLeft + kPanelWidth / 2.f + 10.f, 500.f}, {kPanelWidth / 2.f - 50.f, 54.f}}, {120, 110, 170}) {
    focus(Name1);
}

void SetupScreen::focus(Slot slot) {
    focus_ = slot;
    name1_.setFocused(slot == Name1);
    name2_.setFocused(slot == Name2);
    start_.setFocused(slot == Start);
    back_.setFocused(slot == Back);
}

void SetupScreen::moveFocus(int step) {
    focus(static_cast<Slot>((focus_ + step + SlotCount) % SlotCount));
}

void SetupScreen::changeSize(int delta) {
    const int next = std::clamp(boardSize_ + delta, kMinBoardSize, kMaxBoardSize);
    ctx_.audio.play(next == boardSize_ ? Sfx::Error : Sfx::Click);
    boardSize_ = next;
}

void SetupScreen::changeOpponent(int delta) {
    const int next = std::clamp(static_cast<int>(opponent_) + delta, 0, 3);
    ctx_.audio.play(next == static_cast<int>(opponent_) ? Sfx::Error : Sfx::Click);
    opponent_ = static_cast<Opponent>(next);
}

void SetupScreen::adjust(Slot slot, int delta) {
    if (slot == SizeRow) changeSize(delta);
    else if (slot == OpponentRow) changeOpponent(delta);
}

void SetupScreen::startGame() {
    const std::string secondName = opponent_ == Opponent::Human ? name2_.valueOrPlaceholder()
                                                                 : (name2_.text().empty() ? "Computer" : name2_.text());
    const Game game = Game::create(boardSize_, name1_.valueOrPlaceholder(), secondName, opponent_);
    savefile::store(game);
    ctx_.screens.goTo<PlayScreen>(game);
}

void SetupScreen::goBack() { ctx_.screens.goTo<MainMenuScreen>(); }

void SetupScreen::activate(Slot slot) {
    ctx_.audio.play(Sfx::Click);
    switch (slot) {
        case Name1:       focus(Name2); break;
        case Name2:       focus(OpponentRow); break;
        case OpponentRow: focus(SizeRow); break;
        case SizeRow:     focus(Start); break;
        case Start:       startGame(); break;
        case Back:        goBack(); break;
        default: break;
    }
}

bool SetupScreen::handleMouse(const sf::Event& event) {
    if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (press->button != sf::Mouse::Button::Left) return false;
        const sf::Vector2f p = ctx_.toCanvas(press->position);

        if (name1_.contains(p))                          focus(Name1);
        else if (name2_.contains(p))                     focus(Name2);
        else if (selectorMinus(kOpponentRow).contains(p)) { focus(OpponentRow); changeOpponent(-1); }
        else if (selectorPlus(kOpponentRow).contains(p))  { focus(OpponentRow); changeOpponent(+1); }
        else if (selectorMinus(kSizeRow).contains(p))     { focus(SizeRow); changeSize(-1); }
        else if (selectorPlus(kSizeRow).contains(p))      { focus(SizeRow); changeSize(+1); }
        else if (start_.contains(p))                   { focus(Start); activate(Start); }
        else if (back_.contains(p))                    { focus(Back); activate(Back); }
        else return false;
        return true;
    }
    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        const sf::Vector2f p = ctx_.toCanvas(wheel->position);
        const int delta = wheel->delta > 0 ? 1 : -1;
        if (kSizeRow.contains(p))     { changeSize(delta); return true; }
        if (kOpponentRow.contains(p)) { changeOpponent(delta); return true; }
    }
    return false;
}

bool SetupScreen::handleKeyboard(const sf::Event& event) {
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (!key) return false;

    switch (key->code) {
        case sf::Keyboard::Key::Escape: goBack(); return true;
        case sf::Keyboard::Key::Tab:    moveFocus(key->shift ? -1 : 1); return true;
        case sf::Keyboard::Key::Down:   moveFocus(1); return true;
        case sf::Keyboard::Key::Up:     moveFocus(-1); return true;
        case sf::Keyboard::Key::Enter:  activate(focus_); return true;
        case sf::Keyboard::Key::Left:
            if (focus_ == Start || focus_ == Back) focus(Start);
            else adjust(focus_, -1);
            return true;
        case sf::Keyboard::Key::Right:
            if (focus_ == Start || focus_ == Back) focus(Back);
            else adjust(focus_, +1);
            return true;
        default: return false;
    }
}

void SetupScreen::handleEvent(const sf::Event& event) {
    name1_.handleEvent(event);   // typing works in every input mode
    name2_.handleEvent(event);
    if (ctx_.settings.mouseAllowed() && handleMouse(event)) return;
    if (ctx_.settings.keyboardAllowed()) handleKeyboard(event);
}

void SetupScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "New Game");
    drawPanel(target, {{kPanelLeft, 140.f}, {kPanelWidth, 450.f}});

    const bool vsComputer = opponent_ != Opponent::Human;
    draw::textLeft(target, ctx_.font, "Player 1", 16, theme::kPlayer1, {kFieldLeft + 4.f, 174.f}, true);
    draw::textLeft(target, ctx_.font, vsComputer ? "Computer name" : "Player 2", 16, theme::kPlayer2, {kFieldLeft + 4.f, 254.f}, true);
    name1_.draw(target, ctx_.font, time_);
    name2_.draw(target, ctx_.font, time_);

    drawSelectorRow(target, ctx_.font, kOpponentRow, "Play against", opponentName(opponent_), focus_ == OpponentRow);
    drawSelectorRow(target, ctx_.font, kSizeRow, "Board size", std::to_string(boardSize_) + " x " + std::to_string(boardSize_), focus_ == SizeRow);

    draw::textCentered(target, ctx_.font,
                       "Numbers 1 to " + std::to_string(boardSize_ * boardSize_) + "  |  complete " + std::to_string(boardSize_) + " lines to win",
                       15, theme::kTextDim, {theme::kWidth / 2.f, 477.f});

    start_.draw(target, ctx_.font, time_);
    back_.draw(target, ctx_.font, time_);

    if (ctx_.settings.keyboardAllowed()) {
        draw::textCentered(target, ctx_.font, "Tab / arrows: move    Left / Right: change    Enter: next    Esc: back",
                           15, theme::kTextDim, {theme::kWidth / 2.f, 625.f});
    }
}

} // namespace bingo
