#include "MusicLibraryScreen.hpp"

#include <algorithm>

#include "../../audio/MusicLibrary.hpp"
#include "../Draw.hpp"
#include "../Theme.hpp"
#include "SettingsScreen.hpp"

namespace bingo {
namespace {
constexpr float kPanelLeft = 240.f, kPanelWidth = 800.f;
constexpr float kListTop = 330.f, kRowHeight = 44.f;
constexpr size_t kVisibleRows = 5;
}

MusicLibraryScreen::MusicLibraryScreen(AppContext& ctx)
    : ctx_(ctx),
      path_("Paste or type the path of a music file", {{kPanelLeft + 30.f, 175.f}, {kPanelWidth - 190.f, 50.f}}, theme::kAccent, 400),
      add_("Add", {{kPanelLeft + kPanelWidth - 140.f, 175.f}, {110.f, 50.f}}, theme::kAccent),
      folder_("Open music folder", {{kPanelLeft + 30.f, 610.f}, {300.f, 50.f}}, theme::kPlayer1),
      back_("Back", {{kPanelLeft + kPanelWidth - 270.f, 610.f}, {240.f, 50.f}}, {120, 110, 170}) {
    refresh();
    focus(InputSlot);
}

void MusicLibraryScreen::refresh() {
    files_ = music::filesIn(music::userFolder());
    firstRow_ = std::min(firstRow_, files_.size() > kVisibleRows ? files_.size() - kVisibleRows : 0);
    selected_ = files_.empty() ? 0 : std::min(selected_, files_.size() - 1);
    if (!slotAvailable(focus_)) focus(AddSlot);
}

Button& MusicLibraryScreen::buttonFor(Slot slot) {
    return slot == AddSlot ? add_ : slot == FolderSlot ? folder_ : back_;
}

void MusicLibraryScreen::focus(Slot slot) {
    focus_ = slot;
    path_.setFocused(slot == InputSlot);
    add_.setFocused(slot == AddSlot);
    folder_.setFocused(slot == FolderSlot);
    back_.setFocused(slot == BackSlot);
}

sf::FloatRect MusicLibraryScreen::rowBounds(size_t row) const {
    return {{kPanelLeft + 30.f, kListTop + kRowHeight * static_cast<float>(row)}, {kPanelWidth - 60.f, kRowHeight - 6.f}};
}

sf::FloatRect MusicLibraryScreen::useButton(size_t row) const {
    const sf::FloatRect r = rowBounds(row);
    return {{r.position.x + r.size.x - 200.f, r.position.y + 4.f}, {90.f, r.size.y - 8.f}};
}

sf::FloatRect MusicLibraryScreen::removeButton(size_t row) const {
    const sf::FloatRect r = rowBounds(row);
    return {{r.position.x + r.size.x - 100.f, r.position.y + 4.f}, {90.f, r.size.y - 8.f}};
}

void MusicLibraryScreen::addFile() {
    const music::ImportResult result = music::importFile(path_.text());
    message_ = result.message;
    messageIsError_ = !result.ok;
    if (!result.ok) {
        ctx_.audio.play(Sfx::Error);
        return;
    }
    path_.setText("");
    ctx_.audio.reloadTracks();
    const int index = ctx_.audio.trackIndexOf(result.added);
    if (index >= 0) {   // start playing the new track right away
        ctx_.settings.musicTrack = index;
        ctx_.settings.musicEnabled = true;
    }
    ctx_.saveSettings();
    refresh();
}

void MusicLibraryScreen::useTrack(size_t index) {
    const int track = ctx_.audio.trackIndexOf(files_[index]);
    if (track < 0) return;
    ctx_.settings.musicTrack = track;
    ctx_.settings.musicEnabled = true;
    ctx_.saveSettings();
    message_ = "Now playing " + files_[index].stem().string();
    messageIsError_ = false;
}

void MusicLibraryScreen::removeTrack(size_t index) {
    const std::string name = files_[index].stem().string();
    ctx_.audio.stopMusic();   // release the file before deleting it
    music::removeFile(files_[index]);
    ctx_.audio.reloadTracks();
    ctx_.settings.musicTrack = std::clamp(ctx_.settings.musicTrack, 0, std::max(0, ctx_.audio.trackCount() - 1));
    ctx_.saveSettings();

    message_ = "Removed " + name + " (your original file is untouched)";
    messageIsError_ = false;
    refresh();
}

void MusicLibraryScreen::moveFocus(int step) {
    int next = focus_;
    do {
        next = (next + step + SlotCount) % SlotCount;
    } while (!slotAvailable(next));
    focus(static_cast<Slot>(next));
}

// Up/Down inside the song list. Returns false at either end so focus can leave the list.
bool MusicLibraryScreen::moveInList(int step) {
    if (step < 0 && selected_ == 0) return false;
    if (step > 0 && selected_ + 1 >= files_.size()) return false;
    selected_ = static_cast<size_t>(static_cast<int>(selected_) + step);

    if (selected_ < firstRow_) firstRow_ = selected_;                              // keep the highlight on screen
    if (selected_ >= firstRow_ + kVisibleRows) firstRow_ = selected_ + 1 - kVisibleRows;
    return true;
}

void MusicLibraryScreen::activate(Slot slot) {
    ctx_.audio.play(Sfx::Click);
    switch (slot) {
        case ListSlot: useTrack(selected_); break;
        case InputSlot: case AddSlot: addFile(); break;
        case FolderSlot: music::openUserFolder(); break;
        case BackSlot: ctx_.screens.goTo<SettingsScreen>(); break;
        default: break;
    }
}

void MusicLibraryScreen::handleEvent(const sf::Event& event) {
    path_.handleEvent(event);

    if (ctx_.settings.mouseAllowed()) {
        if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>();
            press && press->button == sf::Mouse::Button::Left) {
            const sf::Vector2f p = ctx_.toCanvas(press->position);
            if (path_.contains(p)) { focus(InputSlot); return; }
            for (Slot slot : {AddSlot, FolderSlot, BackSlot}) {
                if (buttonFor(slot).contains(p)) { focus(slot); activate(slot); return; }
            }
            const size_t shown = std::min(kVisibleRows, files_.size() - firstRow_);
            for (size_t row = 0; row < shown; ++row) {
                if (useButton(row).contains(p)) { ctx_.audio.play(Sfx::Click); useTrack(firstRow_ + row); return; }
                if (removeButton(row).contains(p)) { ctx_.audio.play(Sfx::Click); removeTrack(firstRow_ + row); return; }
            }
        } else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
            const size_t maxFirst = files_.size() > kVisibleRows ? files_.size() - kVisibleRows : 0;
            if (wheel->delta > 0 && firstRow_ > 0) --firstRow_;
            else if (wheel->delta < 0 && firstRow_ < maxFirst) ++firstRow_;
        }
    }
    if (!ctx_.settings.keyboardAllowed()) return;
    if (const auto* key = event.getIf<sf::Event::KeyPressed>()) handleKey(*key);
}

bool MusicLibraryScreen::handleKey(const sf::Event::KeyPressed& key) {
    using Key = sf::Keyboard::Key;
    const bool inList = focus_ == ListSlot;

    switch (key.code) {
        case Key::Escape: activate(BackSlot); return true;
        case Key::Tab:    moveFocus(key.shift ? -1 : 1); return true;
        case Key::Down:   if (!(inList && moveInList(1)))  moveFocus(1);  return true;
        case Key::Up:     if (!(inList && moveInList(-1))) moveFocus(-1); return true;
        case Key::Enter:  activate(focus_); return true;
        case Key::Delete:
            if (inList) { ctx_.audio.play(Sfx::Click); removeTrack(selected_); return true; }
            return false;
        default: return false;
    }
}

void MusicLibraryScreen::draw(sf::RenderTarget& target) {
    drawTitle(target, ctx_.font, "Your Music");
    drawPanel(target, {{kPanelLeft, 125.f}, {kPanelWidth, 560.f}});

    draw::textLeft(target, ctx_.font, "Add a song (.ogg  .wav  .flac  .mp3)", 16, theme::kAccent, {kPanelLeft + 34.f, 150.f}, true);
    path_.draw(target, ctx_.font, time_);
    add_.draw(target, ctx_.font, time_);

    if (!message_.empty()) {
        draw::textLeft(target, ctx_.font, draw::fitText(ctx_.font, message_, 16, kPanelWidth - 60.f), 16,
                       messageIsError_ ? theme::kDanger : theme::kSuccess, {kPanelLeft + 34.f, 252.f}, true);
    }
    draw::textLeft(target, ctx_.font, "Your songs are copied into the game's music folder.", 14, theme::kTextDim, {kPanelLeft + 34.f, 278.f});
    draw::textLeft(target, ctx_.font, "Your tracks", 18, theme::kAccent, {kPanelLeft + 34.f, 312.f}, true);

    if (files_.empty()) {
        draw::textCentered(target, ctx_.font, "Nothing added yet", 20, theme::kTextDim, {theme::kWidth / 2.f, 440.f});
    }
    const size_t shown = files_.empty() ? 0 : std::min(kVisibleRows, files_.size() - firstRow_);
    for (size_t row = 0; row < shown; ++row) {
        const sf::FloatRect r = rowBounds(row);
        const bool highlighted = focus_ == ListSlot && firstRow_ + row == selected_;
        target.draw(draw::roundedRect(r.position, r.size, 10.f, sf::Color(255, 255, 255, highlighted ? 45 : 18),
                                      highlighted ? theme::kAccent : sf::Color::Transparent, highlighted ? 2.f : 0.f));
        draw::textLeft(target, ctx_.font, draw::fitText(ctx_.font, files_[firstRow_ + row].stem().string(), 19, r.size.x - 240.f), 19,
                       theme::kText, r.position + sf::Vector2f(14.f, r.size.y / 2.f - 2.f), true);

        const sf::FloatRect use = useButton(row), remove = removeButton(row);
        target.draw(draw::roundedRect(use.position, use.size, 8.f, theme::kPlayer1));
        draw::textCentered(target, ctx_.font, "Play", 16, theme::kCellText, use.position + use.size / 2.f - sf::Vector2f(0.f, 2.f), true);
        target.draw(draw::roundedRect(remove.position, remove.size, 8.f, theme::kDanger));
        draw::textCentered(target, ctx_.font, "Remove", 16, theme::kCellText, remove.position + remove.size / 2.f - sf::Vector2f(0.f, 2.f), true);
    }
    if (focus_ == ListSlot) {
        draw::textLeft(target, ctx_.font, "Up/Down: choose    Enter: play    Delete: remove", 14, theme::kTextDim, {kPanelLeft + 34.f, 590.f});
    }
    if (files_.size() > kVisibleRows) {
        draw::textRight(target, ctx_.font, "scroll for more (" + std::to_string(files_.size()) + " songs)", 14, theme::kTextDim,
                        {kPanelLeft + kPanelWidth - 34.f, 312.f});
    }

    folder_.draw(target, ctx_.font, time_);
    back_.draw(target, ctx_.font, time_);
}

} // namespace bingo
