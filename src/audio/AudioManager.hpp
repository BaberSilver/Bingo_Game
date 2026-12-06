#pragma once
#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <SFML/Audio.hpp>

#include "../storage/Settings.hpp"
#include "Tracks.hpp"

namespace bingo {

enum class Sfx { Click, Pick, Error, Win, Count };

// Owns every sound.
//   Music: three built-in tracks generated in code (no files needed), plus any
//   files in assets/music (shipped with the game) and in the player's own
//   music folder (see MusicLibrary). Sound effects can be replaced by files in
//   assets/sounds. With no sound device the game simply stays silent.
class AudioManager {
public:
    AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    // Re-reads volumes, music on/off and track choice. Call after Settings change.
    void apply(const Settings& settings);

    void play(Sfx sfx);

    // False when the machine has no sound device; everything else then does nothing.
    bool available() const { return available_; }

    int         trackCount() const { return static_cast<int>(tracks_.size()); }
    std::string trackName(int track) const;
    // Index of the track backed by `file`, or -1.
    int         trackIndexOf(const std::filesystem::path& file) const;

    // Call before deleting a music file, then reloadTracks() and apply().
    void stopMusic();
    void reloadTracks();

private:
    struct Track {
        std::string           name;
        int                   builtIn = -1;   // index into tracks::render, or
        std::filesystem::path file;           // music file on disk
    };

    void buildEffects();
    void buildBuiltInMusic();
    void collectTracks();
    void startMusic(int track);
    void setMusicVolume(float volume);

    std::array<sf::SoundBuffer, static_cast<size_t>(Sfx::Count)> effectBuffers_;
    std::array<std::optional<sf::Sound>, static_cast<size_t>(Sfx::Count)> effects_;
    std::array<sf::SoundBuffer, tracks::kBuiltInCount> builtInBuffers_;
    std::optional<sf::Sound> builtInMusic_;
    std::optional<sf::Music> fileMusic_;
    std::vector<Track>       tracks_;

    bool     available_ = false;
    Settings settings_;
    int      playingTrack_ = -1;
    float    musicVolume_ = 0.f;
};

} // namespace bingo
