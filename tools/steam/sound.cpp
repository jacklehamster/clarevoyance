// the sound of the trailer, played by the synth of the game: c++ -std=c++17 -O2 tools/steam/sound.cpp -o t $(sdl2-config --cflags --libs), run at the root
#include "../../src/stage/synth.cpp"
#include <algorithm>
using namespace st;   // t CUES OUT.raw SECONDS    a cue: TIME music N | mood A B | sfx N GAIN PAN PITCH | din N LEVEL | dread L | from TUNE BAR (that tune begins at this bar of the song) | hop TUNE BAR BAR (and goes from one bar straight to another)
int stepOf(int t, int bar) { const Band& b = BANDS[t - TUNE_KNIGHTS]; const int n = SONGS[b.song].beats * BEAT_STEPS; return (bar >= b.start ? bar - b.start : b.to - b.start + bar - b.from) * n; }
struct Hop { int tune, at, to; };
struct Cue { double t; char k[16]; float a[4]; };
int main(int, char** v) { synthSongs(); std::vector<Cue> q; FILE* f = fopen(v[1], "r"); char l[256]; while (fgets(l, 256, f)) { Cue c{0, "", {0, 1, 0, 1}}; if (sscanf(l, "%lf %15s %f %f %f %f", &c.t, c.k, c.a, c.a + 1, c.a + 2, c.a + 3) >= 3) q.push_back(c); } fclose(f); std::stable_sort(q.begin(), q.end(), [](const Cue& a, const Cue& b) { return a.t < b.t; });
    FILE* o = fopen(v[2], "wb"); const int N = 128; std::vector<Hop> hops; float b[N * 2], peak = 0; size_t i = 0; for (double t = 0; t < atof(v[3]); t += N / (double)SR) { for (; i < q.size() && q[i].t <= t; i++) { std::string k = q[i].k; float* a = q[i].a; if (k == "music") { synthMusic((int)a[0]); if (t < .01) tuneGain = 0; } else if (k == "mood") synthMood(a[0], a[1]); else if (k == "sfx") synthSfx((int)a[0], a[1], a[2], a[3]); else if (k == "din") synthDin((int)a[0], a[1]); else if (k == "from") hops.push_back({(int)a[0], 0, stepOf((int)a[0], (int)a[1])}); else if (k == "hop") hops.push_back({(int)a[0], stepOf((int)a[0], (int)a[1]), stepOf((int)a[0], (int)a[2])}); else if (k == "dread") synthDread(a[0]); }
        for (const Hop& h : hops) if (tune == h.tune && step == h.at) { step = h.to; break; }
        callback(nullptr, (Uint8*)b, sizeof b); for (float x : b) peak = std::max(peak, std::fabs(x)); fwrite(b, 4, N * 2, o); } fclose(o); printf("peak %.3f\n", peak); }
