// speech.h — the animals' spoken voices (text to speech), seen from the game.
//
// HOW TO HOOK IT UP (game layer, where an animal's bubble line is shown):
//
//     #include "speech.h"
//     cv::audioSpeak(line, voice);   // voice: 0 Rat .. 11 Pig (zodiac order), 12 Mochi
//
//   - offline grammar line: call it once when the line appears;
//   - Tryll streamed text:  call it once on "done", with the full line.
//   Call it from the real tick only — never from a lookahead / forked sim
//   (the shim pass would speak the future out loud).
//
// It is audio only, outside the deterministic simulation: nothing here feeds
// back into the sim, and with no audio (unit tests, headless) it does nothing.
// This header is self-contained (no SDL) so the game layer and the unit tests
// can include it without linking the engine; src/engine/speech.cpp plugs the
// platform voice in at start-up:
//   browser  — speechSynthesis (Web Speech API), one voice character per animal
//   Windows  — SAPI (ISpVoice), rate and pitch per animal
//   macOS    — `say` rendered to a WAV and played through the mixer
// While a voice speaks, the music ducks (about -10 dB) and comes back after.
#pragma once

#include <string>
#include <vector>

namespace cv {

enum SpeechVoice {
    VOICE_RAT, VOICE_OX, VOICE_TIGER, VOICE_RABBIT, VOICE_DRAGON, VOICE_SNAKE,
    VOICE_HORSE, VOICE_GOAT, VOICE_MONKEY, VOICE_ROOSTER, VOICE_DOG, VOICE_PIG,
    VOICE_MOCHI,
    VOICE_COUNT
};

struct SpokenLine {
    std::string text;
    int voice = 0;
};

struct SpeechHooks {
    void (*speak)(const std::string& text, int voice) = nullptr;   // set by speech.cpp
    bool (*speaking)() = nullptr;
    // Playtest recording: lines are also kept here, for the video's sound track.
    bool record = false;
    std::vector<SpokenLine> recorded;
};

inline SpeechHooks& speechHooks() {
    static SpeechHooks hooks;
    return hooks;
}

// Say `text` in the voice of animal `voice` (a new line cuts the previous one).
inline void audioSpeak(const std::string& text, int voice) {
    SpeechHooks& h = speechHooks();
    if (text.empty()) return;
    if (h.record) h.recorded.push_back({text, voice});
    if (h.speak) h.speak(text, voice);
}

// True while a line is being synthesised or spoken.
inline bool audioSpeaking() {
    SpeechHooks& h = speechHooks();
    return h.speaking ? h.speaking() : false;
}

} // namespace cv
