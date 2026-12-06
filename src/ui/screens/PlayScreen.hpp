#pragma once
#include <optional>
#include <string>
#include <utility>

#include "../../core/ComputerPlayer.hpp"
#include "../../core/Game.hpp"
#include "../Confetti.hpp"
#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// The match itself: both boards side by side, the active player picks from theirs.
class PlayScreen : public Screen {
public:
    PlayScreen(AppContext& ctx, Game game);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) override;

private:
    enum class Mode { Playing, Paused, Finished };
    using Cell = std::pair<int, int>;   // row, column

    // --- input
    void handlePlayingEvent(const sf::Event& event);
    bool handleMouse(const sf::Event& event);
    bool handleKey(sf::Keyboard::Key key);
    void moveCursor(int dRow, int dCol);
    void tryPick(Cell cell);
    void applyPick(int number);
    void playComputerTurn();

    // --- flow
    void finishMatch();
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

    Cell  cursor_{0, 0};
    bool  cursorVisible_;

    float time_ = 0.f;
    float sincePick_ = 100.f;   // seconds since the last accepted pick (drives the pulse)
    float toastTimer_ = 0.f;
    float thinkTimer_ = 0.f;   // how long the computer has been "thinking"
    std::string toast_;

    std::optional<ComputerPlayer> computer_;

    ButtonGroup hud_;       // pause button, mouse only
    ButtonGroup pause_;
    ButtonGroup end_;
    Confetti    confetti_;
};

} // namespace bingo
