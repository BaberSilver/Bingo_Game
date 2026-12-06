#pragma once
#include <array>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include <SFML/Audio.hpp>

#include "../storage/Settings.hpp"

namespace bingo {

enum class Sfx { Click, Pick, Error, Win, Count };

// Owns every sound. By default all audio is generated in code. Files dropped
// into assets/music (background tracks) and assets/sounds (click, pick, error,
// win) are picked up automatically, see README. With no audio device the game
// simply stays silent.
class AudioManager {
public:
    AudioManager();
    AudioManager(const AudioManager&) = delete;
    AudioManager& operator=(const AudioManager&) = delete;

    // Re-reads volumes, music on/off and track choice. Call after Settings change.
    void apply(const Settings& settings);

    void play(Sfx sfx);

    // False when the machine has no sound device; everything below then does nothing.
    bool available() const { return available_; }

    int         trackCount() const { return static_cast<int>(tracks_.size()); }
    std::string trackName(int track) const;

private:
    struct Track {
        std::string           name;
        int                   generatedIndex = -1;   // built-in track, or
        std::filesystem::path file;                  // music file on disk
    };

    void buildEffects();
    void buildTracks();
    void findMusicFiles();
    void startMusic(int track);
    void stopMusic();
    void setMusicVolume(float volume);

    static constexpr int kGeneratedTracks = 3;

    std::array<sf::SoundBuffer, static_cast<size_t>(Sfx::Count)> effectBuffers_;
    std::array<std::optional<sf::Sound>, static_cast<size_t>(Sfx::Count)> effects_;
    std::array<sf::SoundBuffer, kGeneratedTracks> trackBuffers_;
    std::optional<sf::Sound> generatedMusic_;
    std::optional<sf::Music> fileMusic_;
    std::vector<Track>       tracks_;

    bool     available_ = false;
    Settings settings_;
    int      playingTrack_ = -1;
    float    musicVolume_ = 0.f;
};

} // namespace bingo
