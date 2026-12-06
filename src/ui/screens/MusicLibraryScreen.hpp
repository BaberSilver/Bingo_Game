#pragma once
#include <filesystem>
#include <string>
#include <vector>

#include "../Screen.hpp"
#include "../Widgets.hpp"

namespace bingo {

// Add your own music: paste a file path, then play or remove the copies kept in the game's music folder.
class MusicLibraryScreen : public Screen {
public:
    explicit MusicLibraryScreen(AppContext& ctx);

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override { time_ += dt; }
    void draw(sf::RenderTarget& target) override;

private:
    enum Slot { InputSlot, AddSlot, ListSlot, FolderSlot, BackSlot, SlotCount };

    bool slotAvailable(int slot) const { return slot != ListSlot || !files_.empty(); }
    void focus(Slot slot);
    void moveFocus(int step);
    bool moveInList(int step);
    bool handleKey(const sf::Event::KeyPressed& key);
    void activate(Slot slot);
    Button& buttonFor(Slot slot);
    void addFile();
    void useTrack(size_t index);
    void removeTrack(size_t index);
    void refresh();

    sf::FloatRect rowBounds(size_t row) const;
    sf::FloatRect useButton(size_t row) const;
    sf::FloatRect removeButton(size_t row) const;

    AppContext& ctx_;
    TextInput   path_;
    Button      add_;
    Button      folder_;
    Button      back_;
    Slot        focus_ = InputSlot;

    std::vector<std::filesystem::path> files_;
    size_t      firstRow_ = 0;
    size_t      selected_ = 0;   // highlighted song while the list has keyboard focus
    std::string message_;
    bool        messageIsError_ = false;
    float       time_ = 0.f;
};

} // namespace bingo
