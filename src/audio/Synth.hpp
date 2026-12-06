#pragma once
#include <cstdint>
#include <vector>

namespace bingo::synth {

constexpr unsigned kSampleRate = 22050;

enum class Wave { Sine, Soft, Square };

struct Note {
    int   midi;       // MIDI note number, or -1 for a rest
    float beats;      // length in beats
};

// Mixes one voice of notes into `out` (extending it as needed), starting at `startSecond`.
void addVoice(std::vector<float>& out, const std::vector<Note>& notes, float bpm,
              Wave wave, float gain, float startSecond = 0.f);

// Plays a single tone with a quick fade, used for UI sounds.
std::vector<float> tone(float frequency, float seconds, Wave wave, float gain);

// Makes a loop exactly `seconds` long (padding with silence or trimming), so it repeats without a gap or click.
void fitLoop(std::vector<float>& samples, float seconds);

// Scales the loudest sample to `peak` so layered voices never clip.
void normalize(std::vector<float>& samples, float peak);

// Converts [-1, 1] floats to 16-bit PCM.
std::vector<std::int16_t> toPcm(const std::vector<float>& samples);

} // namespace bingo::synth
