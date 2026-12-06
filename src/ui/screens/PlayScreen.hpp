#pragma once
#include <memory>
#include <optional>
#include <string>
#include <utility>

#include "../../core/ComputerPlayer.hpp"
#include "../../core/Game.hpp"
#include "../../net/Session.hpp"
#include "../Confetti.hpp"
#include "../OnlineMatch.hpp"
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// A match played against someone on another machine.
struct OnlineLink {
    std::shared_ptr<net::Session> session;
    int                           seat = 0;   // which player this machine controls (0 = host, 1 = joiner)
};

// The match itself: both boards side by side, the active player picks from theirs.
class PlayScreen : public Screen {
public:
    PlayScreen(AppContext& ctx, Game game, std::optional<OnlineLink> online = std::nullopt);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    enum class Mode { Playing, Paused, Finished, Reconnecting };
    using Cell = std::pair<int, int>;   // row, column

    // --- input
    void handlePlayingEvent(const sf::Event& event);
    bool handleMouse(const sf::Event& event);
    bool handleKey(sf::Keyboard::Key key);
    void moveCursor(int dRow, int dCol);
    void tryPick(Cell cell);
    void applyPick(int number, bool fromRemote = false);
    void pollOnline();
    void leaveOnlineGame();
    bool handleChatEvent(const sf::Event& event);
    bool isRemoteTurn() const { return online_ && !game_.isOver() && game_.currentPlayer() != online_->seat(); }
    // True while it is not this player's turn to act (computer or remote player thinking, or opponent gone).
    bool inputBlocked() const { return game_.isComputerTurn() || isRemoteTurn() || opponentLeft_; }
    void playComputerTurn();

    // --- flow
    void finishMatch();
    void resetTo(Game fresh);
    void requestRematch();
    void saveAndExit();
    void giveUp();
    void showToast(const std::string& message);

    // --- geometry
    float          cellSize() const;
    sf::Vector2f   boardOrigin(int player) const;
    sf::FloatRect  cellBounds(int player, Cell cell) const;
    std::optional<Cell> cellAt(int player, sf::Vector2f point) const;

    // --- drawing
    void drawHeader(sf::RenderTarget& target) const;
    void drawBoard(sf::RenderTarget& target, int player) const;
    void drawCell(sf::RenderTarget& target, int player, Cell cell) const;
    void drawCenterColumn(sf::RenderTarget& target) const;
    void drawOverlay(sf::RenderTarget& target, const std::string& title, const std::string& subtitle,
                     sf::Color accent, const ButtonGroup& buttons) const;
    sf::Color playerColor(int player) const;

    AppContext& ctx_;
    Game        game_;
    Mode        mode_ = Mode::Playing;
    std::optional<OnlineMatch> online_;
    bool        opponentLeft_ = false;

    Cell  cursor_{0, 0};
    bool  cursorVisible_;

    float time_ = 0.f;
    float sincePick_ = 100.f;   // seconds since the last accepted pick (drives the pulse)
    float toastTimer_ = 0.f;
    float thinkTimer_ = 0.f;   // how long the computer has been "thinking"
    std::string toast_;

    std::optional<ComputerPlayer> computer_;

    ButtonGroup hud_;       // pause (and chat) buttons, mouse only
    ButtonGroup lost_;      // shown while the connection is being restored
    ButtonGroup pause_;
    ButtonGroup end_;
    Confetti    confetti_;
};

} // namespace bingo
