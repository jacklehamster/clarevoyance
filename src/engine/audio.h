// audio.h — every sound in the game is synthesised here, at run time.
//
// There are no sound files. Sound effects are short presets built from a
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

private:
    static void callback(void* user, uint8_t* stream, int len);
    void cueNow(const SoundCue& cue, float pan);
    void render(float* out, int frames);

    uint32_t device_ = 0;
    bool muted_ = false;
};

} // namespace cv
