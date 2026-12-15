// audio.h — every sound in the game is synthesised here, at run time,
// plus one music track and the animals' spoken voices.
//
// ANIMAL VOICES — the call to add where an animal's bubble line is shown
// (see speech.h, which is SDL-free so the game layer and unit tests can use it):
//
//     #include "speech.h"
//     cv::audioSpeak(line, voice);   // voice: 0 Rat .. 11 Pig (zodiac order), 12 Mochi
//
//   offline grammar line: once when the line appears; Tryll streamed text: once
//   on "done" with the full line. Real ticks only, never in a lookahead fork.
//   cv::audioSpeaking() tells whether a voice is still talking.
//
// MUSIC TRACK — assets/audio/music.mp3 (decoded with minimp3, streamed in the
// audio callback) loops under the sound effects whenever the mood is not
// Silent, and replaces the generative music below. It ducks by about -10 dB
// while a voice speaks and comes back 400 ms after. When the file is missing,
// the generative music plays instead.
//
// Sound effects have no files. Sound effects are short presets built from a
// handful of voices (sine, triangle, square, saw, noise) with pitch slides,
// envelopes and a simple low-pass filter. Music is generative: a small
// sequencer, running in the audio callback, plays a mood (a scale, a chord
// progression, a tempo and which instruments play) with seeded randomness,
// so it never repeats exactly but always sounds like itself.
//
// Audio is render-side: nothing here feeds back into the simulation, so it is
// free to use floats, wall time and its own randomness.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "mathx.h"
#include "world_state.h"

namespace cv {

class Audio {
public:
    // Opens the default output device. Returns false (and the game carries on
    // silently) when there is none.
    bool init();
    void shutdown();
    bool ready() const { return device_ != 0; }

    // Start a sound. `listener` / `listenerRight` place positional cues: they
    // pan left/right and fade with distance.
    void play(const SoundCue& cue, Vec3 listener, Vec3 listenerRight);

    // Change the music; the switch happens at the next bar line.
    void setMood(Mood mood);

    void setMuted(bool muted);
    bool muted() const { return muted_; }

    // Tools and checks: synthesise without a device (stereo, interleaved).
    void renderOffline(float* out, int frames) { render(out, frames); }
    void playOffline(const SoundCue& cue) { cueNow(cue, 0.0f); }
    void setMoodOffline(Mood mood);
    // Recording: speak a line into the offline mix now (macOS `say`; no-op elsewhere).
    void speakOffline(const std::string& text, int voice);
    // Recording: restart the music track from its beginning.
    void restartMusicOffline();

private:
    static void callback(void* user, uint8_t* stream, int len);
    void cueNow(const SoundCue& cue, float pan);
    void render(float* out, int frames);

    uint32_t device_ = 0;
    bool muted_ = false;
};

const int AUDIO_SAMPLE_RATE = 44100;

// Between the mixer and the speech backends (speech.cpp).
void audioQueueVoicePcm(std::vector<float> stereo);  // 44.1 kHz stereo; replaces the current line
bool audioVoicePlaying();
bool audioIsMuted();
void speechInstall();                                // plugs the platform voice into speech.h
void speechStop();
bool speechExternalActive();                         // a voice the OS plays itself (browser, SAPI)
bool speechRenderPcm(const std::string& text, int voice, std::vector<float>& out);
// Decode a whole MP3 file (any rate, mono/stereo) to 44.1 kHz stereo; false if missing.
bool audioDecodeMp3File(const std::string& path, std::vector<float>& stereo);

} // namespace cv
