#pragma once

namespace bingo {

enum class InputMode { MouseAndKeyboard, MouseOnly, KeyboardOnly };

struct Settings {
    InputMode inputMode    = InputMode::MouseAndKeyboard;
    int       masterVolume = 80;   // 0..100
    int       musicVolume  = 60;
    int       sfxVolume    = 80;
    bool      musicEnabled = true;
    int       musicTrack   = 0;    // index into AudioManager's track list

    bool mouseAllowed() const { return inputMode != InputMode::KeyboardOnly; }
    bool keyboardAllowed() const { return inputMode != InputMode::MouseOnly; }

    static Settings load();
    void save() const;
};

} // namespace bingo
