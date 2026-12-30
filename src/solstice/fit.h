// A machine that cannot keep up gets fewer pixels, never fewer frames. If fewer
// pixels do not help (a throttled tab, a slow display, a computer busy with
// something else), the picture is given back, and it is tried again later: it
// used to give up for the whole session after two bad seconds.
#pragma once
#include <algorithm>
#include <cmath>
namespace sol {
struct Fit {
    static constexpr int LOOK = 50;                                       // so many pictures are looked at before anything is decided
    static constexpr float HELD = 1 / 55.f, WANTED = 1 / 62.f, STEP = .72f, HELPS = .94f, UP = 1.25f;
    static constexpr double PAUSE = 20, LONGEST = 600, JOLT = .1;         // seconds: before it tries again (twice as long each time); a jolt says nothing of the machine
    float quality = 1, sum = 0, before = 0; int n = 0, useless = 0; double rest = 0, wait = PAUSE; bool held = false;
    void full(float top) { quality = top; before = 0; sum = 0; n = 0; }
    // one picture took `dt` seconds; `top` and `low`: the most and the fewest pixels allowed. True: `quality` has changed
    bool feed(double dt, float top, float low) {
        if (rest > 0) { rest -= dt; return false; }
        if (dt > JOLT) { sum = 0; n = 0; return false; }
        sum += (float)dt; if (++n < LOOK) return false;
        const float mean = sum / n; sum = 0; n = 0; held = mean <= HELD;
        if (before > 0) { if (mean <= before * HELPS) { useless = 0; wait = PAUSE; } else if (++useless > 1) { rest = wait; wait = std::min(wait * 2, LONGEST); useless = 0; const bool changed = quality != top; full(top); return changed; } }
        before = 0;
        if (held || quality <= low) return false;
        before = mean; quality = std::max(low, quality * std::max(STEP, std::sqrt(WANTED / mean))); return true; }
    // behind the fade of a new place: what was only a busy moment must not leave the picture blurred until the end
    bool again(float top) { if (!held || quality >= top) return false; quality = std::min(top, quality * UP); before = 0; sum = 0; n = 0; return true; }
};
}  // namespace sol
