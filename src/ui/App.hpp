#pragma once
#include <memory>

#include <SFML/Graphics.hpp>

#include "../audio/AudioManager.hpp"
#include "../storage/Settings.hpp"
#include "Background.hpp"
#include "Screen.hpp"

namespace bingo {

// Owns the window, shared services and the active screen, and runs the main loop.
class App {
public:
    App();
    int run();

private:
    bool loadFont();
    void createWindow(bool fullscreen);
    void fitViewToWindow();
    void handleEvent(const sf::Event& event);

    sf::RenderWindow window_;
    sf::Font         font_;
    Settings         settings_;
    AudioManager     audio_;
    ScreenManager    screens_;
    AppContext       context_;
    Background       background_;
    std::unique_ptr<Screen> screen_;
    bool             fullscreen_ = false;
};

} // namespace bingo
