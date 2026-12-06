#include "PlayScreen.hpp"

#include <algorithm>
#include <cmath>

#include "../../storage/Records.hpp"
#include "../../storage/SaveFile.hpp"
#include "../Draw.hpp"
#include "../Theme.hpp"
#include "MainMenuScreen.hpp"
#include "SetupScreen.hpp"

namespace bingo {
namespace {

constexpr float kBoardOuter = 460.f;
constexpr float kBoardPad   = 12.f;
constexpr float kBoardTop   = 150.f;
constexpr float kToastSeconds = 2.0f;
constexpr float kPulseSeconds = 1.6f;
constexpr float kThinkSeconds = 0.9f;   // pause so the human can follow the computer's move

} // namespace

PlayScreen::PlayScreen(AppContext& ctx, Game game, std::optional<OnlineLink> online)
    : ctx_(ctx), game_(std::move(game)), cursorVisible_(ctx.settings.keyboardAllowed()) {
    const sf::Vector2f wide{300.f, 52.f};
    const float cx = theme::kWidth / 2.f;

    if (online) online_.emplace(online->session, online->seat);

    hud_.add(Button("Pause", {{theme::kWidth - 150.f, 22.f}, {110.f, 42.f}}, {120, 110, 170}), [this] { mode_ = Mode::Paused; });
    if (online_) hud_.add(Button("Chat", {{theme::kWidth - 270.f, 22.f}, {110.f, 42.f}}, {120, 110, 170}), [this] { online_->chat().open(); });
    hud_.setKeyboardNavigation(false);

    if (online_) {
        pause_.addColumn({{"Resume", [this] { mode_ = Mode::Playing; }},
                          {"Leave Game", [this] { leaveOnlineGame(); }}},
                         cx, 320.f, wide, 14.f, theme::kAccent);
        end_.addColumn({{"Rematch", [this] { requestRematch(); }},
                        {"Main Menu", [this] { leaveOnlineGame(); }}},
                       cx, 360.f, wide, 14.f, theme::kAccent);
        lost_.addColumn({{"Leave Game", [this] { leaveOnlineGame(); }}}, cx, 400.f, wide, 14.f, theme::kAccent);
    } else {
        pause_.addColumn({{"Resume", [this] { mode_ = Mode::Playing; }},
                          {"Save & Exit", [this] { saveAndExit(); }},
                          {"Give Up (no winner)", [this] { giveUp(); }}},
                         cx, 300.f, wide, 14.f, theme::kAccent);
        end_.addColumn({{"Rematch", [this] { requestRematch(); }},
                        {"New Game", [this] { ctx_.screens.goTo<SetupScreen>(); }},
                        {"Main Menu", [this] { ctx_.screens.goTo<MainMenuScreen>(); }}},
                       cx, 345.f, wide, 12.f, theme::kAccent);
    }

    if (game_.opponent() != Opponent::Human) computer_.emplace(game_.opponent());
    if (game_.isOver()) mode_ = Mode::Finished;
}

// ----------------------------------------------------------------- geometry

float PlayScreen::cellSize() const { return (kBoardOuter - 2.f * kBoardPad) / game_.boardSize(); }

sf::Vector2f PlayScreen::boardOrigin(int player) const { return {player == 0 ? 90.f : 730.f, kBoardTop}; }

sf::FloatRect PlayScreen::cellBounds(int player, Cell cell) const {
    const float size = cellSize();
    const sf::Vector2f origin = boardOrigin(player) + sf::Vector2f(kBoardPad, kBoardPad);
    return {origin + sf::Vector2f(cell.second * size, cell.first * size), {size, size}};
}

std::optional<PlayScreen::Cell> PlayScreen::cellAt(int player, sf::Vector2f point) const {
    const sf::Vector2f local = point - boardOrigin(player) - sf::Vector2f(kBoardPad, kBoardPad);
    if (local.x < 0.f || local.y < 0.f) return std::nullopt;
    const int col = static_cast<int>(local.x / cellSize());
    const int row = static_cast<int>(local.y / cellSize());
    if (row >= game_.boardSize() || col >= game_.boardSize()) return std::nullopt;
    return Cell{row, col};
}

sf::Color PlayScreen::playerColor(int player) const { return player == 0 ? theme::kPlayer1 : theme::kPlayer2; }

// -------------------------------------------------------------------- input

// Chat takes over the keyboard while the player is typing. Returns true if it used the event.
bool PlayScreen::handleChatEvent(const sf::Event& event) {
    if (!online_ || opponentLeft_ || mode_ == Mode::Paused || mode_ == Mode::Reconnecting) return false;

    if (online_->chat().typing()) {
        if (const auto text = online_->chat().handleEvent(event)) online_->sendChat(*text, game_);
        return true;
    }
    const auto* key = event.getIf<sf::Event::KeyPressed>();
    if (key && key->code == sf::Keyboard::Key::Tab && ctx_.settings.keyboardAllowed()) {
        online_->chat().open();
        return true;
    }
    return false;
}

void PlayScreen::handleEvent(const sf::Event& event) {
    if (handleChatEvent(event)) return;

    switch (mode_) {
        case Mode::Finished:
            (opponentLeft_ ? lost_ : end_).handleEvent(event, ctx_);
            break;
        case Mode::Reconnecting:
            lost_.handleEvent(event, ctx_);
            break;
        case Mode::Paused:
            if (const auto* key = event.getIf<sf::Event::KeyPressed>();
                key && key->code == sf::Keyboard::Key::Escape && ctx_.settings.keyboardAllowed()) {
                mode_ = Mode::Playing;
                break;
            }
            pause_.handleEvent(event, ctx_);
            break;
        case Mode::Playing:
            handlePlayingEvent(event);
            break;
    }
}

void PlayScreen::handlePlayingEvent(const sf::Event& event) {
    if (hud_.handleEvent(event, ctx_)) return;   // pause button clicked
    if (inputBlocked()) {
        // Only Esc works while waiting for the computer or the other player.
        const auto* key = event.getIf<sf::Event::KeyPressed>();
        if (key && key->code == sf::Keyboard::Key::Escape && ctx_.settings.keyboardAllowed()) mode_ = Mode::Paused;
        return;
    }

    if (ctx_.settings.mouseAllowed() && handleMouse(event)) return;
    if (ctx_.settings.keyboardAllowed()) {
        if (const auto* key = event.getIf<sf::Event::KeyPressed>()) handleKey(key->code);
    }
}

bool PlayScreen::handleMouse(const sf::Event& event) {
    const int player = game_.currentPlayer();
    if (const auto* moved = event.getIf<sf::Event::MouseMoved>()) {
        if (const auto cell = cellAt(player, ctx_.toCanvas(moved->position))) {
            cursor_ = *cell;
            cursorVisible_ = true;
        } else {
            cursorVisible_ = ctx_.settings.keyboardAllowed();
        }
    } else if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>()) {
        if (press->button != sf::Mouse::Button::Left) return false;
        if (const auto cell = cellAt(player, ctx_.toCanvas(press->position))) {
            cursor_ = *cell;
            tryPick(*cell);
            return true;
        }
    }
    return false;
}

bool PlayScreen::handleKey(sf::Keyboard::Key key) {
    using Key = sf::Keyboard::Key;
    switch (key) {
        case Key::Escape: mode_ = Mode::Paused; return true;
        case Key::Up:    case Key::W: moveCursor(-1, 0); return true;
        case Key::Down:  case Key::S: moveCursor(1, 0);  return true;
        case Key::Left:  case Key::A: moveCursor(0, -1); return true;
        case Key::Right: case Key::D: moveCursor(0, 1);  return true;
        case Key::Enter: case Key::Space: tryPick(cursor_); return true;
        default: return false;
    }
}

void PlayScreen::moveCursor(int dRow, int dCol) {
    const int n = game_.boardSize();
    cursor_.first  = (cursor_.first + dRow + n) % n;
    cursor_.second = (cursor_.second + dCol + n) % n;
    cursorVisible_ = true;
    ctx_.audio.play(Sfx::Click);
}

void PlayScreen::tryPick(Cell cell) {
    const Board& board = game_.board(game_.currentPlayer());
    if (board.isMarked(cell.first, cell.second)) {
        ctx_.audio.play(Sfx::Error);
        showToast("That number is already crossed out");
        return;
    }
    applyPick(board.numberAt(cell.first, cell.second));
}

void PlayScreen::applyPick(int number, bool fromRemote) {
    if (game_.pick(number) != PickResult::Accepted) {
        ctx_.audio.play(Sfx::Error);
        return;
    }
    ctx_.audio.play(Sfx::Pick);
    sincePick_ = 0.f;

    if (online_ && !fromRemote) online_->sendPick(number);
    if (game_.isOver()) finishMatch();
    else if (!online_) savefile::store(game_);
}

void PlayScreen::pollOnline() {
    OnlineMatch::Incoming incoming = online_->poll(game_);

    for (int number : incoming.picks) {
        if (isRemoteTurn()) applyPick(number, true);
    }
    if (incoming.state) {   // the host's copy after a reconnect is the truth
        game_ = std::move(*incoming.state);
        if (game_.isOver() && mode_ != Mode::Finished) finishMatch();
    }
    if (incoming.rematch) resetTo(std::move(*incoming.rematch));

    if (incoming.left && !game_.isOver()) {
        opponentLeft_ = true;
    } else if (incoming.left && end_.button(0).enabled()) {   // match already over: no rematch possible
        end_.button(0).setLabel("Opponent left");
        end_.button(0).setEnabled(false);
    }
    if (opponentLeft_) {
        mode_ = Mode::Finished;
    } else if (online_->reconnecting() && !game_.isOver()) {
        mode_ = Mode::Reconnecting;
    } else if (mode_ == Mode::Reconnecting) {
        mode_ = Mode::Playing;
    }
}

void PlayScreen::leaveOnlineGame() {
    online_->leave();
    ctx_.screens.goTo<MainMenuScreen>();
}

// Start a new match on this screen (rematch), keeping the same players.
void PlayScreen::resetTo(Game fresh) {
    game_ = std::move(fresh);
    mode_ = Mode::Playing;
    sincePick_ = 100.f;
    thinkTimer_ = 0.f;
    cursor_ = {0, 0};
    confetti_.clear();
    end_.button(0).setLabel("Rematch");
    end_.button(0).setEnabled(true);
    if (online_) online_->resetRematch();
    else savefile::store(game_);
}

void PlayScreen::requestRematch() {
    if (!online_) {
        resetTo(Game::create(game_.boardSize(), game_.name(0), game_.name(1), game_.opponent()));
        return;
    }
    if (auto fresh = online_->requestRematch(game_)) {
        resetTo(std::move(*fresh));
        return;
    }
    end_.button(0).setLabel("Waiting for " + draw::fitText(ctx_.font, game_.name(1 - online_->seat()), 16, 150.f) + "...");
    end_.button(0).setEnabled(false);
}

void PlayScreen::playComputerTurn() {
    thinkTimer_ = 0.f;
    applyPick(computer_->choosePick(game_, game_.currentPlayer()));
}

// --------------------------------------------------------------------- flow

void PlayScreen::finishMatch() {
    const int winner = *game_.winner();
    savefile::remove();
    records::addHistory({game_.name(0), game_.name(1), game_.name(winner),
                         static_cast<int>(game_.picked().size()), game_.boardSize()});
    records::addWin(game_.name(winner));

    ctx_.audio.play(Sfx::Win);
    confetti_.burst(180);
    mode_ = Mode::Finished;
}

void PlayScreen::saveAndExit() {
    savefile::store(game_);
    ctx_.screens.goTo<MainMenuScreen>();
}

void PlayScreen::giveUp() {
    savefile::remove();
    records::addHistory({game_.name(0), game_.name(1), "", static_cast<int>(game_.picked().size()), game_.boardSize()});
    ctx_.screens.goTo<MainMenuScreen>();
}

void PlayScreen::showToast(const std::string& message) {
    toast_ = message;
    toastTimer_ = kToastSeconds;
}

void PlayScreen::update(float dt) {
    time_ += dt;
    sincePick_ += dt;
    toastTimer_ = std::max(0.f, toastTimer_ - dt);
    confetti_.update(dt);
    if (online_) {
        online_->chat().update(dt);
        pollOnline();
    }

    if (mode_ == Mode::Playing && computer_ && game_.isComputerTurn()) {
        thinkTimer_ += dt;
        if (thinkTimer_ >= kThinkSeconds) playComputerTurn();
    }
}

// ------------------------------------------------------------------ drawing

void PlayScreen::drawHeader(sf::RenderTarget& target) const {
    const int player = game_.currentPlayer();
    const std::string dots(static_cast<size_t>(1 + static_cast<int>(time_ * 3.f) % 3), '.');
    const std::string title = game_.isOver()
        ? draw::fitText(ctx_.font, game_.name(*game_.winner()), 34, 620.f, true) + " wins!"
        : draw::fitText(ctx_.font, game_.name(player), 34, 620.f, true) +
              (game_.isComputerTurn() || isRemoteTurn() ? " is thinking" + dots
               : online_ ? " (you): your turn" : "'s turn");
    const sf::Color color = playerColor(game_.isOver() ? *game_.winner() : player);

    draw::textCentered(target, ctx_.font, title, 34, color, {theme::kWidth / 2.f, 40.f}, true);
    draw::textCentered(target, ctx_.font,
                       "Game #" + std::to_string(game_.id()) + "   |   Turn " + std::to_string(game_.turn()) +
                           "   |   " + std::to_string(game_.boardSize()) + " x " + std::to_string(game_.boardSize()),
                       16, theme::kTextDim, {theme::kWidth / 2.f, 78.f});
}

void PlayScreen::drawCell(sf::RenderTarget& target, int player, Cell cell) const {
    const Board& board = game_.board(player);
    const sf::FloatRect bounds = cellBounds(player, cell);
    const float size = bounds.size.x;
    const sf::Vector2f pos = bounds.position + sf::Vector2f(3.f, 3.f);
    const sf::Vector2f inner{size - 6.f, size - 6.f};
    const sf::Vector2f center = bounds.position + bounds.size / 2.f;
    const int number = board.numberAt(cell.first, cell.second);
    const bool marked = board.isMarked(cell.first, cell.second);
    const bool active = player == game_.currentPlayer() && mode_ == Mode::Playing;
    const bool selected = active && !inputBlocked() && cursorVisible_ && cursor_ == cell && !marked;
    const unsigned fontSize = static_cast<unsigned>(size * 0.38f);

    if (!marked) {
        const sf::Color fill = selected ? theme::lighten(playerColor(player), 90) : theme::kCell;
        target.draw(draw::roundedRect(pos, inner, size * 0.18f, fill));
        draw::textCentered(target, ctx_.font, std::to_string(number), fontSize, theme::kCellText, center - sf::Vector2f(0.f, 2.f), true);
    } else {
        target.draw(draw::roundedRect(pos, inner, size * 0.18f, theme::kCellMarked));
        draw::textCentered(target, ctx_.font, std::to_string(number), fontSize, sf::Color(255, 255, 255, 60), center - sf::Vector2f(0.f, 2.f), true);

        // Dauber stamp.
        const float radius = size * 0.34f;
        sf::CircleShape stamp(radius);
        stamp.setOrigin({radius, radius});
        stamp.setPosition(center);
        stamp.setFillColor(theme::withAlpha(playerColor(player), 90));
        stamp.setOutlineColor(playerColor(player));
        stamp.setOutlineThickness(std::max(2.f, size * 0.05f));
        target.draw(stamp);
    }

    if (board.inCompletedLine(cell.first, cell.second)) {
        target.draw(draw::roundedRect(pos, inner, size * 0.18f, theme::withAlpha(theme::kAccent, 70), theme::kAccent, 3.f));
    }
    if (marked && number == game_.lastPicked() && sincePick_ < kPulseSeconds) {
        const float pulse = 0.5f + 0.5f * std::sin(sincePick_ * 14.f);
        target.draw(draw::roundedRect(pos - sf::Vector2f(2.f, 2.f), inner + sf::Vector2f(4.f, 4.f), size * 0.2f, sf::Color::Transparent,
                                      theme::withAlpha(theme::kText, static_cast<std::uint8_t>(120 + 135 * pulse)), 3.f));
    }
    if (selected) {
        target.draw(draw::roundedRect(pos - sf::Vector2f(2.f, 2.f), inner + sf::Vector2f(4.f, 4.f), size * 0.2f,
                                      sf::Color::Transparent, theme::kAccent, 3.f));
    }
}

void PlayScreen::drawBoard(sf::RenderTarget& target, int player) const {
    const sf::Vector2f origin = boardOrigin(player);
    const sf::Vector2f size{kBoardOuter, kBoardOuter};
    const bool active = player == game_.currentPlayer() && mode_ != Mode::Finished;
    const sf::Color color = playerColor(player);
    const float glow = active ? 0.5f + 0.5f * std::sin(time_ * 4.f) : 0.f;

    draw::shadow(target, origin, size, 24.f, 16.f, 110);
    target.draw(draw::roundedRect(origin, size, 24.f, sf::Color(255, 255, 255, 18),
                                  active ? theme::withAlpha(color, static_cast<std::uint8_t>(190 + 65 * glow)) : theme::kPanelBorder,
                                  active ? 4.f : 2.f));

    for (int row = 0; row < game_.boardSize(); ++row) {
        for (int col = 0; col < game_.boardSize(); ++col) drawCell(target, player, {row, col});
    }
    if (!active) target.draw(draw::roundedRect(origin, size, 24.f, sf::Color(10, 6, 30, 110)));

    // Name plate above the board.
    const std::string lines = std::to_string(game_.board(player).completedLines()) + "/" + std::to_string(game_.boardSize()) + " lines";
    const std::string plateName = game_.name(player) + (online_ && online_->seat() == player ? " (you)" : "");
    draw::textLeft(target, ctx_.font, draw::fitText(ctx_.font, plateName, 24, 290.f, true), 24, color,
                   origin + sf::Vector2f(8.f, -22.f), true);
    draw::textRight(target, ctx_.font, lines, 18, theme::kTextDim, origin + sf::Vector2f(kBoardOuter - 8.f, -20.f));
}

void PlayScreen::drawCenterColumn(sf::RenderTarget& target) const {
    const float cx = theme::kWidth / 2.f;
    const int total = game_.boardSize() * game_.boardSize();
    const float radius = 58.f;

    draw::textCentered(target, ctx_.font, "LAST PICK", 15, theme::kTextDim, {cx, 232.f}, true);

    const float pop = sincePick_ < 0.35f ? 1.f + 0.25f * std::sin(sincePick_ / 0.35f * 3.14159f) : 1.f;
    const sf::Vector2f center{cx, 305.f};
    draw::shadow(target, center - sf::Vector2f(radius, radius), {radius * 2.f, radius * 2.f}, radius, 12.f, 110);

    sf::CircleShape ball(radius * pop);
    ball.setOrigin({radius * pop, radius * pop});
    ball.setPosition(center);
    ball.setFillColor(theme::kAccent);
    target.draw(ball);

    sf::CircleShape face(radius * 0.72f * pop);
    face.setOrigin({radius * 0.72f * pop, radius * 0.72f * pop});
    face.setPosition(center);
    face.setFillColor(theme::kCell);
    target.draw(face);

    const std::string last = game_.lastPicked() == 0 ? "-" : std::to_string(game_.lastPicked());
    draw::textCentered(target, ctx_.font, last, 40, theme::kCellText, center - sf::Vector2f(0.f, 3.f), true);

    draw::textCentered(target, ctx_.font, "Picked " + std::to_string(game_.picked().size()) + " of " + std::to_string(total),
                       18, theme::kText, {cx, 400.f});
    draw::textCentered(target, ctx_.font, "Complete " + std::to_string(game_.boardSize()) + " lines to win",
                       15, theme::kTextDim, {cx, 428.f});

    if (toastTimer_ > 0.f) {
        const std::uint8_t alpha = static_cast<std::uint8_t>(255 * std::min(1.f, toastTimer_ / 0.5f));
        draw::textCentered(target, ctx_.font, toast_, 16, theme::withAlpha(theme::kDanger, alpha), {cx, 497.f}, true);
    }

    // Arrow pointing at the board whose turn it is.
    if (mode_ == Mode::Playing) {
        const bool left = game_.currentPlayer() == 0;
        const float dir = left ? -1.f : 1.f;
        const float nudge = std::sin(time_ * 6.f) * 5.f * dir;
        sf::ConvexShape arrow(3);
        arrow.setPoint(0, {cx + dir * 40.f + nudge, 462.f});
        arrow.setPoint(1, {cx + dir * 10.f + nudge, 446.f});
        arrow.setPoint(2, {cx + dir * 10.f + nudge, 478.f});
        arrow.setFillColor(playerColor(game_.currentPlayer()));
        target.draw(arrow);
    }
    if (online_) online_->chat().drawLog(target, ctx_.font, {{cx - 84.f, 515.f}, {168.f, 95.f}});
}

void PlayScreen::drawOverlay(sf::RenderTarget& target, const std::string& title, const std::string& subtitle,
                             sf::Color accent, const ButtonGroup& buttons) const {
    sf::RectangleShape dim({theme::kWidth, theme::kHeight});
    dim.setFillColor(sf::Color(8, 4, 24, 190));
    target.draw(dim);

    drawPanel(target, {{theme::kWidth / 2.f - 250.f, 150.f}, {500.f, 400.f}}, 26.f);
    draw::textCentered(target, ctx_.font, title, 42, accent, {theme::kWidth / 2.f, 215.f}, true);
    draw::textCentered(target, ctx_.font, subtitle, 18, theme::kTextDim, {theme::kWidth / 2.f, 265.f});
    buttons.draw(target, ctx_.font, time_);
}

void PlayScreen::draw(sf::RenderTarget& target) {
    drawHeader(target);
    drawBoard(target, 0);
    drawBoard(target, 1);
    drawCenterColumn(target);

    if (mode_ == Mode::Playing) {
        hud_.draw(target, ctx_.font, time_);
        if (online_ && online_->chat().typing()) {
            // the chat box takes this spot
        } else if (ctx_.settings.keyboardAllowed()) {
            draw::textCentered(target, ctx_.font,
                               online_ ? "Arrows / WASD: move    Enter: pick    Tab: chat    Esc: pause"
                                       : "Arrows / WASD: move    Enter: pick    Esc: pause",
                               15, theme::kTextDim, {theme::kWidth / 2.f, 660.f});
        } else {
            draw::textCentered(target, ctx_.font, "Click a number on the highlighted board",
                               15, theme::kTextDim, {theme::kWidth / 2.f, 660.f});
        }
    }
    if (mode_ == Mode::Paused) {
        drawOverlay(target, "Paused", "Game #" + std::to_string(game_.id()) + " is saved after every pick", theme::kAccent, pause_);
    }
    if (mode_ == Mode::Reconnecting) {
        drawOverlay(target, "Connection lost",
                    "Trying to reconnect... " + std::to_string(online_->reconnectSecondsLeft()) + " s left", theme::kAccent, lost_);
    } else if (mode_ == Mode::Finished && opponentLeft_) {
        const int other = 1 - online_->seat();
        drawOverlay(target, "Opponent left", draw::fitText(ctx_.font, game_.name(other), 20, 440.f) + " disconnected, so the match ended",
                    theme::kDanger, lost_);
    } else if (mode_ == Mode::Finished) {
        const int winner = *game_.winner();
        std::string subtitle = "after " + std::to_string(game_.picked().size()) + " picks";
        if (online_ && online_->opponentWantsRematch()) {
            subtitle = draw::fitText(ctx_.font, game_.name(1 - online_->seat()), 20, 300.f) + " wants a rematch";
        }
        drawOverlay(target, draw::fitText(ctx_.font, game_.name(winner), 42, 440.f, true) + " wins!", subtitle, playerColor(winner), end_);
    }
    if (online_) {
        online_->chat().drawInput(target, ctx_.font, time_);
    }
    confetti_.draw(target);
}

} // namespace bingo
