#include "AudioManager.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

#include "../storage/Paths.hpp"
#include "MusicLibrary.hpp"
#include "Synth.hpp"

namespace bingo {
namespace {

using synth::Wave;

constexpr std::array<const char*, 4> kEffectNames = {"click", "pick", "error", "win"};
constexpr std::array<const char*, 4> kEffectExtensions = {".ogg", ".wav", ".flac", ".mp3"};

void load(sf::SoundBuffer& buffer, const std::vector<float>& samples) {
    const auto pcm = synth::toPcm(samples);
    // If loading fails (no audio backend) the buffer stays empty and playing it is a no-op.
    [[maybe_unused]] const bool loaded =
        buffer.loadFromSamples(pcm.data(), pcm.size(), 1, synth::kSampleRate, {sf::SoundChannel::Mono});
}

std::vector<float> chord(const std::vector<int>& midis, float seconds, Wave wave, float gain) {
    std::vector<float> out;
    for (int midi : midis) {
        const auto t = synth::tone(440.f * std::pow(2.f, (midi - 69) / 12.f), seconds, wave, gain);
        if (out.size() < t.size()) out.resize(t.size(), 0.f);
        for (size_t i = 0; i < t.size(); ++i) out[i] += t[i];
    }
    return out;
}

} // namespace

AudioManager::AudioManager() {
    // Without a playback device SFML sounds cannot work, so skip building them.
    available_ = sf::PlaybackDevice::getDefaultDevice().has_value();
    if (!available_) {
        std::cerr << "Bingo: no audio device found, running without sound.\n";
        tracks_.push_back({"No audio device", -1, {}});
        return;
    }
    buildEffects();
    buildBuiltInMusic();
    collectTracks();
}

// ------------------------------------------------------------------ effects

void AudioManager::buildEffects() {
    using synth::tone;
    load(effectBuffers_[static_cast<size_t>(Sfx::Click)], tone(900.f, 0.05f, Wave::Soft, 0.4f));
    load(effectBuffers_[static_cast<size_t>(Sfx::Pick)], chord({72, 79}, 0.18f, Wave::Soft, 0.3f));
    load(effectBuffers_[static_cast<size_t>(Sfx::Error)], tone(180.f, 0.18f, Wave::Square, 0.25f));

    std::vector<float> win;
    synth::addVoice(win, {{72, .5f}, {76, .5f}, {79, .5f}, {84, 1.5f}}, 150, Wave::Soft, 0.35f);
    load(effectBuffers_[static_cast<size_t>(Sfx::Win)], win);

    // A file such as assets/sounds/click.wav replaces the generated effect.
    if (const auto folder = paths::findAssetFolder("sounds"); !folder.empty()) {
        for (size_t i = 0; i < effectBuffers_.size(); ++i) {
            for (const char* extension : kEffectExtensions) {
                const auto file = folder / (std::string(kEffectNames[i]) + extension);
                std::error_code ec;
                if (std::filesystem::exists(file, ec) && effectBuffers_[i].loadFromFile(file)) break;
            }
        }
    }
    for (size_t i = 0; i < effects_.size(); ++i) effects_[i].emplace(effectBuffers_[i]);
}

void AudioManager::play(Sfx sfx) {
    if (!available_) return;
    effects_[static_cast<size_t>(sfx)]->play();
}

// -------------------------------------------------------------------- music

void AudioManager::buildBuiltInMusic() {
    for (int i = 0; i < tracks::kBuiltInCount; ++i) load(builtInBuffers_[static_cast<size_t>(i)], tracks::render(i));
    builtInMusic_.emplace(builtInBuffers_[0]);
}

// Built-in tracks first, then files shipped in assets/music, then the player's own.
void AudioManager::collectTracks() {
    tracks_.clear();
    for (int i = 0; i < tracks::kBuiltInCount; ++i) tracks_.push_back({tracks::name(i), i, {}});

    std::vector<std::filesystem::path> files;
    if (const auto shipped = paths::findAssetFolder("music"); !shipped.empty()) files = music::filesIn(shipped);
    const auto own = music::filesIn(music::userFolder());
    files.insert(files.end(), own.begin(), own.end());

    for (const auto& file : files) tracks_.push_back({file.stem().string(), -1, file});
}

void AudioManager::reloadTracks() {
    if (!available_) return;
    stopMusic();
    collectTracks();
}

std::string AudioManager::trackName(int track) const {
    if (tracks_.empty()) return "";
    return tracks_[static_cast<size_t>(track) % tracks_.size()].name;
}

int AudioManager::trackIndexOf(const std::filesystem::path& file) const {
    for (size_t i = 0; i < tracks_.size(); ++i) {
        if (!tracks_[i].file.empty() && tracks_[i].file == file) return static_cast<int>(i);
    }
    return -1;
}

void AudioManager::stopMusic() {
    if (!available_) return;
    builtInMusic_->stop();
    if (fileMusic_) {
        fileMusic_->stop();
        fileMusic_.reset();   // release the file so it can be deleted
    }
    playingTrack_ = -1;
}

void AudioManager::setMusicVolume(float volume) {
    musicVolume_ = volume;
    builtInMusic_->setVolume(volume);
    if (fileMusic_) fileMusic_->setVolume(volume);
}

void AudioManager::startMusic(int track) {
    stopMusic();
    const Track& chosen = tracks_[static_cast<size_t>(track)];

    if (chosen.builtIn >= 0) {
        builtInMusic_->setBuffer(builtInBuffers_[static_cast<size_t>(chosen.builtIn)]);
        builtInMusic_->setLooping(true);
        builtInMusic_->setVolume(musicVolume_);
        builtInMusic_->play();
    } else {
        fileMusic_.emplace();
        if (!fileMusic_->openFromFile(chosen.file)) {   // unreadable file: stay silent rather than crash
            fileMusic_.reset();
            return;
        }
        fileMusic_->setLooping(true);
        fileMusic_->setVolume(musicVolume_);
        fileMusic_->play();
    }
    playingTrack_ = track;
}

void AudioManager::apply(const Settings& settings) {
    settings_ = settings;
    if (!available_) return;
    settings_.musicTrack = std::clamp(settings.musicTrack, 0, trackCount() - 1);

    const float master = settings.masterVolume / 100.f;
    setMusicVolume(100.f * master * settings.musicVolume / 100.f);
    for (auto& effect : effects_) effect->setVolume(100.f * master * settings.sfxVolume / 100.f);

    if (!settings.musicEnabled) {
        stopMusic();
        return;
    }
    const bool stillPlaying = (fileMusic_ && fileMusic_->getStatus() == sf::SoundSource::Status::Playing) ||
                              builtInMusic_->getStatus() == sf::SoundSource::Status::Playing;
    if (playingTrack_ != settings_.musicTrack || !stillPlaying) startMusic(settings_.musicTrack);
}

} // namespace bingo
