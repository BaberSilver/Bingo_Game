#include "App.hpp"

#include <algorithm>
#include <iostream>

#include "../storage/Paths.hpp"
#include "Theme.hpp"
#include "screens/MainMenuScreen.hpp"

namespace bingo {
namespace {

// Fonts tried when the bundled one is missing, one list for every OS.
const char* const kFallbackFonts[] = {
    "C:/Windows/Fonts/arial.ttf",
    "/System/Library/Fonts/Helvetica.ttc",
    "/Library/Fonts/Arial.ttf",
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    "/usr/share/fonts/TTF/DejaVuSans.ttf",
};

constexpr unsigned kFrameRate = 60;

} // namespace

App::App()
    : settings_(Settings::load()),
      context_{window_, font_, settings_, audio_, screens_},
      background_(font_) {
    if (!loadFont()) {
        std::cerr << "Could not find a font. Expected assets/arial.ttf next to the game.\n";
        std::exit(1);
    }
    createWindow(false);
    audio_.apply(settings_);
    screen_ = std::make_unique<MainMenuScreen>(context_);
}

bool App::loadFont() {
    if (const auto bundled = paths::findAsset("arial.ttf"); !bundled.empty() && font_.openFromFile(bundled)) {
        return true;
    }
    return std::any_of(std::begin(kFallbackFonts), std::end(kFallbackFonts),
                       [this](const char* path) { return font_.openFromFile(path); });
}

void App::createWindow(bool fullscreen) {
    fullscreen_ = fullscreen;

    // Ask for smooth edges first, then fall back to plain rendering on drivers without it.
    for (unsigned antialiasing : {4u, 2u, 0u}) {
        sf::ContextSettings gl;
        gl.antiAliasingLevel = antialiasing;

        if (fullscreen) {
            window_.create(sf::VideoMode::getDesktopMode(), "Bingo", sf::Style::None, sf::State::Fullscreen, gl);
        } else {
            // Never open larger than the desktop.
            const sf::Vector2u desktop = sf::VideoMode::getDesktopMode().size;
            const float scale = std::min({1.f, desktop.x * 0.9f / theme::kWidth, desktop.y * 0.9f / theme::kHeight});
            const sf::Vector2u size{static_cast<unsigned>(theme::kWidth * scale), static_cast<unsigned>(theme::kHeight * scale)};
            window_.create(sf::VideoMode(size), "Bingo", sf::Style::Default, sf::State::Windowed, gl);
        }
        if (window_.isOpen()) break;
        std::cerr << "Bingo: could not open a window with antialiasing " << antialiasing << ", retrying.\n";
    }
    if (!window_.isOpen()) {
        std::cerr << "Bingo: no window could be created. Is a display available (DISPLAY / Wayland session)?\n";
        std::exit(1);
    }
    window_.setFramerateLimit(kFrameRate);
    fitViewToWindow();
}

// Keeps the 1280x720 canvas centered with black bars instead of stretching it.
void App::fitViewToWindow() {
    sf::View view(sf::FloatRect({0.f, 0.f}, {theme::kWidth, theme::kHeight}));
    const sf::Vector2u size = window_.getSize();
    const float windowRatio = static_cast<float>(size.x) / static_cast<float>(size.y);
    const float canvasRatio = theme::kWidth / theme::kHeight;

    sf::Vector2f viewportSize{1.f, 1.f}, viewportPos{0.f, 0.f};
    if (windowRatio > canvasRatio) {
        viewportSize.x = canvasRatio / windowRatio;
        viewportPos.x = (1.f - viewportSize.x) / 2.f;
    } else {
        viewportSize.y = windowRatio / canvasRatio;
        viewportPos.y = (1.f - viewportSize.y) / 2.f;
    }
    view.setViewport(sf::FloatRect(viewportPos, viewportSize));
    window_.setView(view);
}

void App::handleEvent(const sf::Event& event) {
    if (event.is<sf::Event::Closed>()) {
        window_.close();
    } else if (event.is<sf::Event::Resized>()) {
        fitViewToWindow();
    } else if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::F11) {
        createWindow(!fullscreen_);
    } else {
        screen_->handleEvent(event);
    }
}

int App::run() {
    sf::Clock clock;
    while (window_.isOpen()) {
        while (const std::optional<sf::Event> event = window_.pollEvent()) handleEvent(*event);

        const float dt = std::min(clock.restart().asSeconds(), 0.1f);   // cap after window drags/pauses
        background_.update(dt);
        screen_->update(dt);

        window_.clear(sf::Color::Black);
        background_.draw(window_);
        screen_->draw(window_);
        window_.display();

        if (auto next = screens_.takePending(context_)) screen_ = std::move(next);
        if (screens_.quitRequested()) window_.close();
    }
    return 0;
}

} // namespace bingo
