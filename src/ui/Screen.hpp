#pragma once
#include <functional>
#include <memory>

#include <SFML/Graphics.hpp>

#include "../audio/AudioManager.hpp"
#include "../storage/Settings.hpp"

namespace bingo {

struct AppContext;

// One full-window page of the game (menu, play, settings, ...).
class Screen {
public:
    virtual ~Screen() = default;
    virtual void handleEvent(const sf::Event& event) = 0;
    virtual void update(float dt) { (void)dt; }
    virtual void draw(sf::RenderTarget& target) = 0;
};

// Screens ask for a switch; it happens between frames so a screen is never
// destroyed while one of its own methods is running.
class ScreenManager {
public:
    template <class T, class... Args>
    void goTo(Args... args) {
        pending_ = [=](AppContext& ctx) { return std::make_unique<T>(ctx, args...); };
    }

    void quit() { quitRequested_ = true; }
    bool quitRequested() const { return quitRequested_; }

    // Returns the new screen if a switch was requested.
    std::unique_ptr<Screen> takePending(AppContext& ctx) {
        if (!pending_) return nullptr;
        auto screen = pending_(ctx);
        pending_ = nullptr;
        return screen;
    }

private:
    std::function<std::unique_ptr<Screen>(AppContext&)> pending_;
    bool quitRequested_ = false;
};

// Everything a screen needs from the application.
struct AppContext {
    sf::RenderWindow& window;
    const sf::Font&   font;
    Settings&         settings;
    AudioManager&     audio;
    ScreenManager&    screens;

    // Mouse position in the 1280x720 logical canvas.
    sf::Vector2f toCanvas(sf::Vector2i pixel) const { return window.mapPixelToCoords(pixel); }

    void saveSettings() {
        settings.save();
        audio.apply(settings);
    }
};

} // namespace bingo
