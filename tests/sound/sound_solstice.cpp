// sound_solstice.cpp (make test-sound-solstice) — no noise may ever kill the sound (src/stage/synth). An enemy that fell at the edge of the screen once did: a value
// that is not a number went into the hall, and stayed there. Every noise, everywhere, high and low; then one must still hear something.
#include "../../src/stage/synth.h"

#include <cmath>
#include <cstdio>
#include <vector>

int main() {
    const int TENTH = 4410; std::vector<float> o(2 * TENTH); int bad = 0, silent = 0, played = 0;
    for (int s = 0; s <= st::SFX_DOUSE; s++) for (float pan : {-9.f, -.9f, 0.f, .9f, 9.f}) for (float pitch : {.35f, 1.f, 2.8f}) {
        st::synthSfx(s, 1, pan, pitch); played++; float loud = 0;
        for (int k = 0; k < 3; k++) { st::synthRender(o.data(), TENTH); for (float x : o) { bad += !std::isfinite(x); loud = std::fmax(loud, std::fabs(x)); } }
        silent += !(loud > 1e-4f); }
    std::printf("solstice: %d noises, %d samples that are not a sound, %d noises unheard\n", played, bad, silent);
    return bad || silent;
}
