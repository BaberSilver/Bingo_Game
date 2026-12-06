#include "Synth.hpp"

#include <algorithm>
#include <cmath>

namespace bingo::synth {
namespace {

constexpr float kPi = 3.14159265358979f;

float midiToFrequency(int midi) { return 440.f * std::pow(2.f, (midi - 69) / 12.f); }

float oscillator(Wave wave, float phase) {
    const float s = std::sin(2.f * kPi * phase);
    switch (wave) {
        case Wave::Sine:   return s;
        case Wave::Soft:   return 0.7f * s + 0.2f * std::sin(4.f * kPi * phase) + 0.1f * std::sin(6.f * kPi * phase);
        case Wave::Square: return s >= 0.f ? 0.5f : -0.5f;
    }
    return s;
}

// Attack/release envelope so notes never click.
float envelope(float t, float length) {
    const float attack = 0.01f, release = std::min(0.12f, length * 0.5f);
    if (t < attack) return t / attack;
    if (t > length - release) return std::max(0.f, (length - t) / release);
    return 1.f;
}

void addTone(std::vector<float>& out, size_t startSample, float frequency, float length,
             Wave wave, float gain) {
    const size_t count = static_cast<size_t>(length * kSampleRate);
    if (out.size() < startSample + count) out.resize(startSample + count, 0.f);
    for (size_t i = 0; i < count; ++i) {
        const float t = static_cast<float>(i) / kSampleRate;
        const float phase = std::fmod(frequency * t, 1.f);
        out[startSample + i] += gain * envelope(t, length) * oscillator(wave, phase);
    }
}

} // namespace

void addVoice(std::vector<float>& out, const std::vector<Note>& notes, float bpm,
              Wave wave, float gain, float startSecond) {
    const float secondsPerBeat = 60.f / bpm;
    float cursor = startSecond;
    for (const Note& note : notes) {
        const float length = note.beats * secondsPerBeat;
        if (note.midi >= 0) {
            addTone(out, static_cast<size_t>(cursor * kSampleRate), midiToFrequency(note.midi),
                    length, wave, gain);
        }
        cursor += length;
    }
}

std::vector<float> tone(float frequency, float seconds, Wave wave, float gain) {
    std::vector<float> out;
    addTone(out, 0, frequency, seconds, wave, gain);
    return out;
}

void fitLoop(std::vector<float>& samples, float seconds) {
    samples.resize(static_cast<size_t>(seconds * kSampleRate), 0.f);
}

void normalize(std::vector<float>& samples, float peak) {
    float loudest = 0.f;
    for (float v : samples) loudest = std::max(loudest, std::fabs(v));
    if (loudest <= 0.f) return;
    const float scale = peak / loudest;
    for (float& v : samples) v *= scale;
}

std::vector<std::int16_t> toPcm(const std::vector<float>& samples) {
    std::vector<std::int16_t> pcm(samples.size());
    for (size_t i = 0; i < samples.size(); ++i) {
        pcm[i] = static_cast<std::int16_t>(std::clamp(samples[i], -1.f, 1.f) * 32000.f);
    }
    return pcm;
}

} // namespace bingo::synth
