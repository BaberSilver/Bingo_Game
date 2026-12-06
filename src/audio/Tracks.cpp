#include "Tracks.hpp"

#include "Synth.hpp"

namespace bingo::tracks {
namespace {

using synth::Note;
using synth::Wave;

struct Chord {
    int  root;    // MIDI note
    bool minor;
};

// Everything that makes one built-in track sound different from another.
struct Style {
    const char*        name;
    float              bpm;
    std::vector<Chord> chords;       // one bar (4 beats) per chord; played twice, second time an octave higher
    std::vector<int>   pattern;      // lead notes per bar: 0..2 chord tones, 3 = root one octave up
    float              noteBeats;    // pattern.size() * noteBeats must be 4
    Wave               lead, bass, pad;
    float              leadGain, bassGain, padGain;
    bool               pulsingBass;  // short bass notes on the beat instead of one long note
};

const Style kStyles[kBuiltInCount] = {
    {"Calm Garden", 84.f, {{60, false}, {57, true}, {53, false}, {55, false}},
     {0, 1, 2, 3, 2, 1, 2, 1}, 0.5f, Wave::Soft, Wave::Sine, Wave::Sine, 0.20f, 0.26f, 0.07f, false},
    {"Lucky Rush", 132.f, {{60, false}, {55, false}, {57, true}, {53, false}},
     {0, 2, 1, 2, 3, 2, 1, 2}, 0.5f, Wave::Square, Wave::Soft, Wave::Soft, 0.07f, 0.24f, 0.0f, true},
    {"Midnight", 70.f, {{57, true}, {53, false}, {60, false}, {55, false}},
     {2, 1, 0, 1}, 1.0f, Wave::Soft, Wave::Sine, Wave::Sine, 0.22f, 0.28f, 0.08f, false},
};

int toneOffset(const Chord& chord, int index) {
    const int tones[3] = {0, chord.minor ? 3 : 4, 7};
    return index == 3 ? 12 : tones[index];
}

} // namespace

const char* name(int index) { return kStyles[index].name; }

std::vector<float> render(int index) {
    const Style& style = kStyles[index];
    std::vector<Note> lead, bass;
    std::vector<Note> padVoices[3];

    for (int pass = 0; pass < 2; ++pass) {
        const int octave = pass == 0 ? 12 : 24;
        for (const Chord& chord : style.chords) {
            for (int step : style.pattern) lead.push_back({chord.root + octave + toneOffset(chord, step), style.noteBeats});

            if (style.pulsingBass) {
                for (int beat = 0; beat < 4; ++beat) {
                    bass.push_back({chord.root - 12, 0.5f});
                    bass.push_back({-1, 0.5f});
                }
            } else {
                bass.push_back({chord.root - 12, 4.f});
            }
            for (int voice = 0; voice < 3; ++voice) padVoices[voice].push_back({chord.root + toneOffset(chord, voice), 4.f});
        }
    }

    std::vector<float> out;
    synth::addVoice(out, lead, style.bpm, style.lead, style.leadGain);
    synth::addVoice(out, bass, style.bpm, style.bass, style.bassGain);
    if (style.padGain > 0.f) {
        for (const auto& voice : padVoices) synth::addVoice(out, voice, style.bpm, style.pad, style.padGain);
    }

    const float bars = static_cast<float>(style.chords.size()) * 2.f;
    synth::fitLoop(out, bars * 4.f * 60.f / style.bpm);
    synth::normalize(out, 0.8f);
    return out;
}

} // namespace bingo::tracks
