#include "AudioManager.hpp"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <iostream>
#include <vector>

#include "../storage/Paths.hpp"
#include "Synth.hpp"

namespace bingo {
namespace {

using synth::Note;
using synth::Wave;

constexpr std::array<const char*, 3> kGeneratedNames = {"Calm Garden", "Lucky Rush", "Midnight"};
constexpr std::array<const char*, 4> kAudioExtensions = {".ogg", ".wav", ".flac", ".mp3"};
constexpr const char* kSfxNames[] = {"click", "pick", "error", "win"};

bool isAudioFile(const std::filesystem::path& path) {
    std::string extension = path.extension().string();
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return std::find(kAudioExtensions.begin(), kAudioExtensions.end(), extension) != kAudioExtensions.end();
}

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

// Repeats a bar pattern `times` times.
std::vector<Note> repeat(const std::vector<Note>& bar, int times) {
    std::vector<Note> out;
    for (int i = 0; i < times; ++i) out.insert(out.end(), bar.begin(), bar.end());
    return out;
}

// Calm Garden: slow pentatonic arpeggio over a low pedal.
std::vector<float> calmTrack() {
    std::vector<float> out;
    const std::vector<Note> melody = {{64, 1}, {67, 1}, {72, 1}, {67, 1}, {62, 1}, {65, 1}, {69, 1}, {65, 1},
                                      {60, 1}, {64, 1}, {67, 1}, {64, 1}, {62, 1}, {67, 1}, {71, 1}, {67, 1}};
    const std::vector<Note> bass   = {{48, 4}, {53, 4}, {48, 4}, {55, 4}};
    synth::addVoice(out, melody, 84, Wave::Soft, 0.22f);
    synth::addVoice(out, bass, 84, Wave::Sine, 0.25f);
    return out;
}

// Lucky Rush: quick, bright square-wave hook.
std::vector<float> rushTrack() {
    std::vector<float> out;
    const std::vector<Note> hook = {{72, .5f}, {76, .5f}, {79, .5f}, {76, .5f}, {74, .5f}, {77, .5f}, {81, .5f}, {77, .5f},
                                    {72, .5f}, {79, .5f}, {84, .5f}, {79, .5f}, {79, .5f}, {76, .5f}, {74, .5f}, {71, .5f}};
    const std::vector<Note> bass = repeat({{48, 1}, {-1, 1}, {55, 1}, {-1, 1}}, 4);
    synth::addVoice(out, repeat(hook, 2), 132, Wave::Square, 0.09f);
    synth::addVoice(out, bass, 132, Wave::Soft, 0.22f);
    return out;
}

// Midnight: sparse minor melody, long notes.
std::vector<float> midnightTrack() {
    std::vector<float> out;
    const std::vector<Note> melody = {{69, 2}, {72, 1}, {71, 1}, {67, 2}, {64, 2}, {65, 2}, {69, 1}, {67, 1},
                                      {64, 4}, {62, 2}, {64, 2}, {60, 2}, {57, 2}, {64, 4}};
    const std::vector<Note> pad = {{45, 4}, {41, 4}, {48, 4}, {43, 4}};
    synth::addVoice(out, melody, 70, Wave::Soft, 0.2f);
    synth::addVoice(out, pad, 70, Wave::Sine, 0.28f);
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
    buildTracks();
}

std::string AudioManager::trackName(int track) const {
    if (tracks_.empty()) return "";
    return tracks_[static_cast<size_t>(track) % tracks_.size()].name;
}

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
            for (const char* extension : kAudioExtensions) {
                const auto file = folder / (std::string(kSfxNames[i]) + extension);
                std::error_code ec;
                if (std::filesystem::exists(file, ec) && effectBuffers_[i].loadFromFile(file)) break;
            }
        }
    }
    for (size_t i = 0; i < effects_.size(); ++i) effects_[i].emplace(effectBuffers_[i]);
}

void AudioManager::buildTracks() {
    load(trackBuffers_[0], calmTrack());
    load(trackBuffers_[1], rushTrack());
    load(trackBuffers_[2], midnightTrack());
    generatedMusic_.emplace(trackBuffers_[0]);

    for (int i = 0; i < kGeneratedTracks; ++i) tracks_.push_back({kGeneratedNames[static_cast<size_t>(i)], i, {}});
    findMusicFiles();
}

void AudioManager::findMusicFiles() {
    const auto folder = paths::findAssetFolder("music");
    if (folder.empty()) return;

    std::vector<std::filesystem::path> files;
    std::error_code ec;
    for (const auto& entry : std::filesystem::directory_iterator(folder, ec)) {
        if (entry.is_regular_file() && isAudioFile(entry.path())) files.push_back(entry.path());
    }
    std::sort(files.begin(), files.end());
    for (const auto& file : files) tracks_.push_back({file.stem().string(), -1, file});
}

void AudioManager::stopMusic() {
    generatedMusic_->stop();
    if (fileMusic_) fileMusic_->stop();
    playingTrack_ = -1;
}

void AudioManager::setMusicVolume(float volume) {
    musicVolume_ = volume;
    generatedMusic_->setVolume(volume);
    if (fileMusic_) fileMusic_->setVolume(volume);
}

void AudioManager::startMusic(int track) {
    stopMusic();
    const Track& chosen = tracks_[static_cast<size_t>(track)];

    if (chosen.generatedIndex >= 0) {
        generatedMusic_->setBuffer(trackBuffers_[static_cast<size_t>(chosen.generatedIndex)]);
        generatedMusic_->setLooping(true);
        generatedMusic_->setVolume(musicVolume_);
        generatedMusic_->play();
    } else {
        fileMusic_.emplace();
        if (!fileMusic_->openFromFile(chosen.file)) {   // unreadable file: leave music off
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
                              generatedMusic_->getStatus() == sf::SoundSource::Status::Playing;
    if (playingTrack_ != settings_.musicTrack || !stillPlaying) startMusic(settings_.musicTrack);
}

void AudioManager::play(Sfx sfx) {
    if (!available_) return;
    effects_[static_cast<size_t>(sfx)]->play();
}

} // namespace bingo
