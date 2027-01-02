// synth.cpp — see synth.h.
#include <algorithm>
#include "synth.h"
#include "songs.h"
#include "midi.h"
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_ONLY_MP3
#define MINIMP3_NO_STDIO
#include "../engine/third_party/minimp3/minimp3.h"
#include <SDL.h>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>
namespace st {
namespace {
const int SR = 44100; const float TAU = 6.2831853f;
uint32_t rs = 7; float rnd() { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (rs & 0xffffff) / 8388608.f - 1; }
enum Inst { I_PLUCK, I_BELL, I_PAD, I_BASS, I_DRUM, I_NOISE, I_CHOIR, I_TONE, I_TICK, I_BOW, I_KEYS };
struct Voice { bool on = false, box = false; int inst = 0; float f = 220, g = .3f, pan = 0, len = 1, a = 0, b = 0, c = 0; float t = 0, ph[4] = {0, 0, 0, 0}, lp = 0, lp2 = 0; std::vector<float> ks; int kp = 0; float send = .4f; };
Voice voices[72]; SDL_AudioDeviceID dev = 0; bool muted = false; bool paused = false; float aside = 1;   // aside: how loud everything is, less in a pause
const float PAUSED = .22f, PAUSE_EASE = .00012f;
int telly = 0; bool boxed = false; float boxGain = 0;   // the television of relay.cpp: who is calling; what begins now comes out of it
float farther = 1;   // the music, when the night takes it away (night(), below)
Voice* play(int inst, float f, float g, float pan, float len, float a = 0, float b = 0, float send = .4f) { g *= farther; pan = std::max(-1.f, std::min(1.f, pan));   // beyond the edge the root of a negative number is not a sound, and the hall would keep it for ever
    Voice* v = nullptr; float old = -1e9f; for (Voice& x : voices) { if (!x.on) { v = &x; break; } if (x.t / x.len > old) { old = x.t / x.len; v = &x; } }
    std::vector<float> ks = std::move(v->ks); *v = Voice(); v->ks = std::move(ks); v->on = true; v->box = boxed; v->inst = inst; v->f = f; v->g = g; v->pan = pan; v->len = len; v->a = a; v->b = b; v->send = send;
    if (inst == I_PLUCK) { const float period = SR / f + .5f; int n = std::max(8, (int)(period - .3f)); const float d = std::max(.1f, period - n); v->c = (1 - d) / (1 + d);   // the loop: n samples, less half a one for the average (it looks ahead), and a fraction in the all-pass
         v->ks.assign(n, 0); float p = 0; for (int i = 0; i < n; i++) { float w = rnd(); p += (w - p) * (.35f + .5f * a); v->ks[i] = p * (i < n * .5f ? 1.f : .8f); } float mean = 0; for (float x : v->ks) mean += x / n; for (float& x : v->ks) x -= mean; } return v; }   // no still air in the string: unheard, it would only eat the volume
float hz(float semi) { return 220.f * std::pow(2.f, semi / 12.f); }

// ---- reverb: four combs feeding two all-passes, per side
struct Hall { float c[2][4][2600] = {}, ap[2][2][700] = {}, lp[2][4] = {}; int ci[2][4] = {}, ai[2][2] = {};
    float run(int s, float x) { static const int L[4] = {1557, 1809, 2137, 2473}, A[2] = {347, 613}; float y = 0; for (int k = 0; k < 4; k++) { int n = L[k] + s * 37; float& r = c[s][k][ci[s][k]]; float o = r; lp[s][k] += (o - lp[s][k]) * .42f; r = x + lp[s][k] * .885f; if (++ci[s][k] >= n) ci[s][k] = 0; y += o; } y *= .25f; for (int k = 0; k < 2; k++) { int n = A[k] + s * 13; float& r = ap[s][k][ai[s][k]]; float o = r; r = y + o * .5f; y = o - r * .5f; if (++ai[s][k] >= n) ai[s][k] = 0; } return y; } } hall;

// ---- the score. One bar = 8 steps. Digits are degrees of the scale, letters go
// on above it (a = 10), '.' rests, '-' an octave down for the next digit.
struct Score { float bpm; int scale; float root; const char* chords; const char* mel; const char* mel2; int drums; float swing; };
const int SCALES[4][7] = {{0, 2, 3, 7, 8, 12, 14}, {0, 1, 5, 7, 8, 12, 13}, {0, 2, 3, 5, 7, 8, 10}, {0, 2, 4, 7, 9, 12, 14}}; const int SCALE_N[4] = {5, 5, 7, 5};
const Score SCORES[TUNE_KNIGHTS] = {
    {60, 0, 0, "0", "", "", 0, 0},
    {52, 0, -3, "0 3 0 4", "7...5...|4.......|5...3...|2.......", "a.......|........|9...7...|........", 0, 0},
    {84, 0, -5, "0 0 3 4 0 0 2 1", "5..7..4.|5.......|3..5..2.|3...4...|5..7..9.|7...5...|4..3..2.|1.......", "........|a...9.7.|........|7.5.4...|........|a.c.a.9.|........|5...6...", 1, .08f},
    {96, 1, -4, "0 0 1 0 3 3 1 0", "5...6.5.|3.......|6...5.3.|2...3...|5.5.8...|6.5.3...|2.3.2.1.|0.......", "0.0.0.0.|........|1.1.1.1.|........|0.0.0.0.|........|1.1.3.1.|........", 2, 0},
    {112, 2, 0, "0 5 3 4 0 5 6 4", "7.9.b.9.|c...b...|9.7.9...|8.......|7.9.b.d.|e...d...|c.b.9.8.|7.......", "0.4.7.4.|5.9.c.9.|3.7.a.7.|4.8.b.8.|0.4.7.4.|5.9.c.9.|6.a.d.a.|4.8.b.8.", 3, 0},
    {92, 1, -7, "0 0 1 0 0 0 3 1", "0.0.1.0.|........|0.0.3.1.|........|5.5.6.5.|3.......|8.6.5.3.|1.......", "a...a.a.|........|8...8.8.|........|a...a.a.|........|b.a.8.6.|5.......", 4, .16f},
    {76, 2, -2, "0 5 0 6 3 4 0 4", "7..8..9.|b.......|7..8..6.|4.......|a..9..8.|7...8...|9..7..4.|........", "c..b..9.|........|c..b..d.|........|........|b.......|c.......|........", 1, 0},
    {126, 2, -4, "0 0 5 6 0 0 3 4", "7.7.9.7.|b...a.9.|8.8.a.8.|6.......|7.7.9.7.|e...c.b.|a.9.8.7.|8...6...", "0.0.7.0.|0.0.7.0.|5.5.c.5.|6.6.d.6.|0.0.7.0.|0.0.7.0.|3.3.a.3.|4.4.b.4.", 5, 0},
    {66, 3, 0, "0 3 0 4 0 3 1 0", "5...7...|9.......|7...5...|4.......|5...7...|a...9...|7.5.4...|5.......", "........|c.a.9...|........|7.......|........|c.e.c...|........|........", 0, 0},
    {120, 2, -5, "0 0 5 5 3 3 4 4", "7.7.b.7.|9.7.b.9.|7.7.c.7.|9.7.c.9.|7.7.a.7.|8.7.a.8.|6.6.b.6.|8.6.d.b.", "0.....0.|........|5.....5.|....c...|3.....3.|........|4.....4.|b.9.8.6.", 6, 0}};
int tune = 0, nextTune = 0; float tuneGain = 1, mood = 0, moodTo = 0, muffle = 0, muffleTo = 0; double stepAt = 0; int step = 0; double now = 0; float mlp[2] = {0, 0}, mlp2[2] = {0, 0}; float duck = 1;
float degree(const Score& s, int d) { int n = SCALE_N[s.scale]; int o = d >= 0 ? d / n : -1 - (-d - 1) / n; return s.root + SCALES[s.scale][d - o * n] + 12 * o; }
int noteAt(const char* m, int st) { int bars = 1; for (const char* p = m; *p; p++) if (*p == '|') bars++; int i = (st / 8 % bars) * 9 + st % 8; char c = m[i]; if (c >= '0' && c <= '9') return c - '0'; if (c >= 'a' && c <= 'g') return 10 + c - 'a'; return -99; }
// ---- the songs: the notes of their files, played by the band of the place
static_assert(TUNE_TAKES - TUNE_KNIGHTS == BAND_COUNT, "one band for each tune of the songs"); static_assert(TUNE_COUNT - TUNE_TAKES == TAKE_COUNT, "one tune for each recording");
struct Score2 { std::vector<std::vector<MidiNote>> at; std::vector<char> beaten; int ticks = 96; } songs[SONG_COUNT];   // the notes that begin at each sixteenth; the bars where the bass, hence the drums, play
void part(const Part& p, float semi, float pan, float len, float hum) {
    const float f = hz(semi), g = p.gain * hum;
    switch (p.who) {
    case PL_STRING: play(I_PLUCK, f, g, pan, std::min(2.6f, len + 1.0f), .6f, 0, .5f); break;
    case PL_BELL: play(I_BELL, f, g, pan, std::min(2.4f, len + 1.3f), 0, 1, .8f); break;
    case PL_CHOIR: play(I_CHOIR, f, g, pan, len + .15f, 0, 0, .8f); break;
    case PL_VIOLIN: play(I_BOW, f, g, pan, len + .08f, 0, 0, .6f); break;
    case PL_PAD: play(I_PAD, f, g, pan, len + .5f, .5f, 0, .7f); break;
    case PL_BASS: play(I_BASS, f, g * .5f, 0, len + .2f, 0, 0, .1f); play(I_PLUCK, f, g, pan, std::min(1.8f, len + .5f), .4f, 0, .3f); break;
    case PL_KEYS: play(I_KEYS, f, g, pan, len + .9f, .25f, 0, .5f); break;
    default: break; } }
int songStep(const Band& b, int n) { const int bar = SONGS[b.song].beats * BEAT_STEPS, first = (b.to - b.start) * bar, round = (b.to - b.from) * bar; return n < first ? b.start * bar + n : b.from * bar + (n - first) % round; }
void drum(char what, float g) {
    if (what == 'x') play(I_DRUM, 58, g, -.1f, .7f, 1, 0, .3f); if (what == 'o') play(I_DRUM, 116, g * .52f, .25f, .35f, .6f, 0, .35f);
    if (what == 'h') play(I_TICK, 5200, g * .12f, .4f, .06f, 0, 0, .15f); }
void seqSong(const Band& b) {
    static const float PAN[V_COUNT] = {-.15f, .10f, .40f, -.35f, .30f, .05f}; const Song& song = SONGS[b.song]; const Score2& s = songs[b.song]; const int steps = song.beats * BEAT_STEPS, at = songStep(b, step), bar = at / steps, st = at % steps; const float tick = 60 / b.bpm / s.ticks;
    const float m = mood < .2f ? mood : std::max(mood, .5f), g = b.drum * m * (1 + rnd() * .10f);
    if (at < (int)s.at.size()) for (const MidiNote& n : s.at[at]) {
        if (n.track == song.drums) { if (b.drum > 0) for (const Hit& h : song.kit) if (h.what && h.key == n.key) drum(h.what, g); continue; }
        if (n.track >= 1 && n.track <= V_COUNT) { const int v = n.track - 1; part(b.part[v], n.key - 57.f, b.mirror && v != V_BASS ? (bar % 2 ? .5f : -.5f) : PAN[v], n.len * tick, (st ? 1 : 1.08f) * (1 + rnd() * .05f)); } }   // hz() counts from A3, key 57
    if (b.twin.who != PL_NONE && b.late <= at && at - b.late < (int)s.at.size()) for (const MidiNote& n : s.at[at - b.late]) if (n.track == 1) part(b.twin, n.key - 57.f + b.up, bar % 2 ? -.6f : .6f, n.len * tick, 1 + rnd() * .05f);
    if (song.drums || b.drum <= 0 || st % 2 || bar >= (int)s.beaten.size() || !s.beaten[bar]) return;
    const int two = (bar % 2) * steps / 2 + st / 2; drum(b.skin[two], g); drum(b.tick[two], g); }   // drum lines are two bars of eighths
// ---- the recordings, decoded as they play
struct Reel { std::vector<unsigned char> d; } reels[TAKE_COUNT]; mp3dec_t dec; int reelOn = -1; size_t reelAt = 0; mp3d_sample_t pcm[MINIMP3_MAX_SAMPLES_PER_FRAME]; int pcmN = 0, pcmCh = 1, pcmHz = SR; double pcmAt = 0; float reelLast[2] = {0, 0};
void reel(int k, float* o) {     // the next moment of recording k; from its beginning again once it is over
    o[0] = o[1] = 0; Reel& r = reels[k]; if (r.d.empty()) return; if (k != reelOn) { mp3dec_init(&dec); reelOn = k; reelAt = 0; pcmN = 0; pcmAt = 0; reelLast[0] = reelLast[1] = 0; }
    for (int tries = 0; pcmAt >= pcmN && tries < 64; tries++) {
        if (pcmN > 0) { for (int c = 0; c < 2; c++) reelLast[c] = pcm[(pcmN - 1) * pcmCh + (pcmCh > 1 ? c : 0)] / 32768.f; pcmAt -= pcmN; pcmN = 0; }
        mp3dec_frame_info_t f{}; const int n = mp3dec_decode_frame(&dec, r.d.data() + reelAt, (int)(r.d.size() - reelAt), pcm, &f); if (!f.frame_bytes) { mp3dec_init(&dec); reelAt = 0; continue; } reelAt += f.frame_bytes; if (n > 0) { pcmN = n; pcmCh = f.channels; pcmHz = f.hz; } }
    if (pcmAt >= pcmN) return; const int i = (int)pcmAt; const float u = (float)(pcmAt - i);
    for (int c = 0; c < 2; c++) { const int q = pcmCh > 1 ? c : 0; const float a = i ? pcm[(i - 1) * pcmCh + q] / 32768.f : reelLast[c], b = pcm[i * pcmCh + q] / 32768.f; o[c] = (a + (b - a) * u) * TAKES[k].gain; }
    pcmAt += TAKES[k].speed * pcmHz / (double)SR; }
struct Said { std::vector<float> pcm; double at = 0; int hz = SR; float gl = 0, gr = 0, k = 1; bool leaves = false, box = false; } said; const float VOICE_GAIN = 1.6f, VOICE_ROOM = .10f, VOICE_OFF = .06f;   // VOICE_OFF: seconds to fall silent
float saying() { if (said.at + 1 >= said.pcm.size()) return 0; if (said.leaves && (said.k -= 1 / (VOICE_OFF * SR)) <= 0) { said.pcm.clear(); return 0; } const size_t i = (size_t)said.at; const float u = (float)(said.at - i), y = said.pcm[i] + (said.pcm[i + 1] - said.pcm[i]) * u; said.at += said.hz / (double)SR; return y * said.k; }
void seq() {
    if (tune >= TUNE_TAKES) return; if (tune >= TUNE_KNIGHTS) return seqSong(BANDS[tune - TUNE_KNIGHTS]);
    const Score& s = SCORES[tune]; if (!tune || !*s.mel) return; int st = step % 8, bar = step / 8; int nb = ((int)strlen(s.chords) + 1) / 2; int ch = s.chords[(bar % nb) * 2] - '0'; float beat = 60 / s.bpm / 2; float hum = 1 + rnd() * .12f;
    if (st == 0) { for (int k = 0; k < 3; k++) play(I_PAD, hz(degree(s, ch + k * 2) - (k == 0 ? 12 : 0)), .050f, (k - 1) * .5f, beat * 9.5f, tune == TUNE_LAKE ? .5f : .25f, 0, .7f); if (mood > .25f || tune == TUNE_KING || tune == TUNE_BRIDGE) play(I_BASS, hz(degree(s, ch) - 24), .20f, 0, beat * 5, 0, 0, .1f); }
    bool rest = (bar / 8) % 3 == 2 && mood < .3f;                       // the tune breathes: one round in three without melody
    int n = noteAt(s.mel, step); if (n != -99 && !rest) play(I_PLUCK, hz(degree(s, n)), .23f * hum, -.18f, 2.6f, .55f, 0, .55f);
    int n2 = noteAt(s.mel2, step); if (n2 != -99 && (mood > .35f || (bar / 4) % 2 == 1)) { if (tune == TUNE_LAKE || tune == TUNE_KING || tune == TUNE_COURT) play(I_PLUCK, hz(degree(s, n2)), .12f * hum, .35f, 1.5f, .85f, 0, .5f); else play(I_BELL, hz(degree(s, n2) + 12), .045f * hum, .4f, 2.8f, 0, 0, .8f); }
    if (tune == TUNE_BRIDGE) { if (st % 2 == 0 && n == -99) play(I_BELL, hz(degree(s, ch + (st == 4 ? 2 : 4)) + 24), .018f, st ? .5f : -.5f, 1.2f, 1, 0, .7f); }
    if (st % 2 == 0 && tune != TUNE_BRIDGE && tune != TUNE_COURT) play(I_PLUCK, hz(degree(s, ch + (st / 2) * 2) - (st == 0 ? 12 : 0)), .075f * hum, .25f - st * .06f, 2.2f, .2f, 0, .6f);
    float m = mood; if (s.drums && m > .2f) { static const char* P[7] = {"........", "x...o.x.", "x.o.x.oo", "x..xo.x.", "x..x..o.", "x.xoo.xo", "x.x.x.xo"}; static const char* H[7] = {"........", "..h...h.", ".h.h.h.h", "h.h.h.h.", "..h..h.h", "h.hhh.hh", "hhhhhhhh"}; char c = P[s.drums][st]; if (c == 'x') play(I_DRUM, 62, .50f * m * hum, -.1f, .7f, 1, 0, .3f); if (c == 'o') play(I_DRUM, 118, .26f * m * hum, .25f, .35f, .6f, 0, .35f); if (H[s.drums][st] == 'h' && m > .5f) play(I_TICK, 5200, .05f * m, .4f, .06f, 0, 0, .15f); if (bar % 4 == 3 && st >= 5 && m > .6f) play(I_DRUM, 90 + st * 9, .22f * m, (st - 6) * .4f, .3f, .7f, 0, .35f); }
    if (tune == TUNE_KING && m > .6f && st % 4 == 0) play(I_CHOIR, hz(degree(s, ch + 2)), .035f, 0, beat * 4.4f, 0, 0, .8f);
}
float voice(Voice& v) {
    float dt = 1.f / SR, t = v.t; v.t += dt; if (v.t >= v.len) { v.on = false; return 0; } if (t < 0) return 0; float rel = std::min(1.f, (v.len - t) * 18), y = 0;
    switch (v.inst) {
    case I_PLUCK: { int n = (int)v.ks.size(); float x = v.ks[v.kp]; int nx = v.kp + 1 < n ? v.kp + 1 : 0; const float in = (x * .5f + v.ks[nx] * .5f) * (.9965f - std::min(.006f, v.f * .0000045f)); v.ph[1] = v.c * in + v.ph[0] - v.c * v.ph[1]; v.ph[0] = in; v.ks[v.kp] = v.ph[1]; v.kp = nx; y = x * 1.5f; break; }
    case I_BELL: { float mod = std::sin(TAU * v.ph[1]) * 2.2f * std::exp(-t * (v.a > 0 ? 9 : 4)); y = std::sin(TAU * v.ph[0] + mod) * std::exp(-t * (v.a > 0 ? 4 : 1.7f)); v.ph[0] += v.f * dt; v.ph[1] += v.f * (v.b > 0 ? 4 : 3.51f) * dt; break; }   // b: a music box, whose overtones agree with the tune
    case I_PAD: { float e = std::min(1.f, t * 1.6f) * std::min(1.f, (v.len - t) * 1.3f); float s = 0; for (int k = 0; k < 3; k++) { v.ph[k] += v.f * (1 + (k - 1) * .0045f) * dt; v.ph[k] -= std::floor(v.ph[k]); s += v.ph[k] * 2 - 1; } float cut = .03f + v.a * .10f * (.6f + .4f * std::sin(t * 1.1f)); v.lp += (s - v.lp) * cut; v.lp2 += (v.lp - v.lp2) * cut; y = v.lp2 * e * 1.5f; break; }
    case I_CHOIR: { float e = std::min(1.f, t * 3) * std::min(1.f, (v.len - t) * 3); float vib = 1 + .006f * std::sin(t * 32); float s = 0; for (int k = 0; k < 3; k++) { v.ph[k] += v.f * vib * (k == 2 ? 2 : 1 + k * .006f) * dt; s += std::sin(TAU * v.ph[k]) * (k == 2 ? .35f : 1); } y = s * e; break; }
    case I_KEYS: { const float d = std::pow(v.f / 220, .45f); y = (std::sin(TAU * v.ph[0] + (.55f + 1.1f * v.a) * std::exp(-t * 3.2f * d) * std::sin(TAU * v.ph[1])) + .13f * std::exp(-t * 15) * std::sin(TAU * v.ph[2])) * std::exp(-t * 1.25f * d) * std::min(1.f, t * 400) * std::min(1.f, (v.len - t) * 7) * (1 + .10f * std::sin(t * 29)); v.ph[0] += v.f * dt; v.ph[1] += v.f * 1.001f * dt; v.ph[2] += v.f * 7.02f * dt; for (int k = 0; k < 3; k++) v.ph[k] -= std::floor(v.ph[k]); break; }   // the keys of an electric piano, which tremble a little
    case I_BOW: { float e = std::min(1.f, t * 16) * std::min(1.f, (v.len - t) * 9), vib = 1 + .0045f * std::min(1.f, t * 4) * std::sin(t * 36), s = 0; for (int k = 0; k < 2; k++) { v.ph[k] += v.f * vib * (1 + k * .003f) * dt; v.ph[k] -= std::floor(v.ph[k]); s += v.ph[k] * 2 - 1; } v.lp += (s - v.lp) * std::min(.6f, v.f * .0006f); v.lp2 += (v.lp - v.lp2) * .35f; y = v.lp2 * e * (1 + .06f * rnd()); break; }   // a violin: two saws, a wooden box, a little breath
    case I_BASS: { v.ph[0] += v.f * dt; v.ph[0] -= std::floor(v.ph[0]); float s = v.ph[0] < .5f ? 1.f : -1.f; v.lp += (s - v.lp) * .05f; y = v.lp * std::exp(-t * 1.5f) + std::sin(TAU * v.ph[0]) * .5f * std::exp(-t * 1.2f); break; }
    case I_DRUM: { v.ph[0] += v.f * (1 + 1.8f * std::exp(-t * 38)) * dt; y = std::sin(TAU * v.ph[0]) * std::exp(-t * (6 + v.f * .03f)); float nz = rnd(); v.lp += (nz - v.lp) * .25f; y += v.lp * std::exp(-t * 60) * v.a; break; }
    case I_TICK: { float nz = rnd(); v.lp += (nz - v.lp) * .5f; y = (nz - v.lp) * std::exp(-t * 70); break; }
    case I_NOISE: { float k = t / v.len; float fc = v.f * std::pow(std::max(.01f, v.a), k); float c = std::min(.95f, TAU * fc / SR); float nz = rnd(); v.lp += (nz - v.lp) * c; v.lp2 += (v.lp - v.lp2) * c; float env = v.b > 0 ? std::pow(k, v.b) * (k > .97f ? (1 - k) * 33 : 1) : std::pow(1 - k, 2.2f); y = (v.lp - v.lp2) * 2.6f * env; break; }
    default: { float k = t / v.len; v.ph[0] += v.f * std::pow(std::max(.01f, v.a), k) * dt; y = (std::sin(TAU * v.ph[0]) + .3f * std::sin(TAU * v.ph[0] * 2.01f)) * (v.b > 0 ? std::pow(k, v.b) : std::pow(1 - k, 1.8f)); } }
    return y * v.g * rel; }
// ---- the din of the other world: nothing in it is a note, nothing keeps time with her
struct Band2 { float a = 0, b = 0; float run(float x, float lo, float hi) { a += (x - a) * std::min(.95f, TAU * hi / SR); b += (a - b) * std::min(.95f, TAU * lo / SR); return a - b; } };   // the noise between two pitches
struct Pass { bool on = false; float t = 0, len = 4, way = 1, g = 0, f = 1; };   // a car, in the next street
float ease = 0, easeTo = 0; const float EASE_SLOW = 5.f;   // how much at home one is there (synthEase): 0, the town hums and mutters behind everything; 1, only birds, coins and people. It takes seconds
int din = 0, dinTo = 0; float dinGain = 0, dinLevel = 1, rollTo = 0, roll = 0, rollPh = 0; double dinT = 0; Pass pass[3]; float passIn = 1.5f, chirpIn = 2, hornIn = 14; Band2 air2[2], low[2], hiss[3], wheel, rub; float breathPh = 0, beatIn = 0, hum[4] = {0, 0, 0, 0}, wob = 0, lub = 0;
// People who talk, too far away to be understood: three throats, each with its own pitch and its own silences.
struct Babble { float ph[3] = {0, 0, 0}, lv[3] = {0, 0, 0}, to[3] = {0, 0, 0}, in[3] = {0, .4f, .9f}, f[3] = {118, 176, 212}, mouth[3] = {600, 800, 700}; int left[3] = {0, 0, 0}; Band2 b[3];
    void run(float dt, float& l, float& r, float g) { static const float PAN[3] = {-.7f, .55f, .05f}; for (int k = 0; k < 3; k++) { if ((in[k] -= dt) <= 0) { if (left[k]-- > 0) { to[k] = .35f + .65f * std::fabs(rnd()); in[k] = .10f + .07f * std::fabs(rnd()); f[k] = (k ? (k == 1 ? 182.f : 214.f) : 116.f) * (1 + .13f * rnd()); mouth[k] = 520 + 700 * std::fabs(rnd()); } else { to[k] = 0; in[k] = .5f + 1.8f * std::fabs(rnd()); left[k] = 5 + (int)(13 * std::fabs(rnd())); } }
            lv[k] += (to[k] - lv[k]) * dt * 26; ph[k] += f[k] * dt; ph[k] -= std::floor(ph[k]); const float y = b[k].run((ph[k] * 2 - 1) * .8f + rnd() * .35f, mouth[k] * .55f, mouth[k] * 1.5f) * lv[k] * lv[k] * g; l += y * std::sqrt(.5f * (1 - PAN[k])); r += y * std::sqrt(.5f * (1 + PAN[k])); } } } crowd;
const float BOX_LOW = 210, BOX_HIGH = 3900, BOX_LEVEL = .50f, BOX_ROOM = .10f, BOX_TALK = 1.15f, BOX_GAME = .34f, BOX_EASE = .00012f; Band2 speaker;   // the loudspeaker of a television: whoever plays is heard well, his game is not loud (the user)
Band2 pane2[2], snow, needle; float motorT = -1, motorPh = 0, motorWay = 1, motorIn = 9, brakeIn = 17, bikeIn = 7, dovesIn = 4, steamIn = 5, cupIn = 1, gameIn = 1; bool gameBeat = false;
const float DIN_FADE = .7f, ROLL_FALL = .10f, BEEP_EVERY = 1.13f, TOCK_EVERY = .92f;   // seconds
// Somebody plays for coins. The guitar has "Knights", alone and slowly (the user asked for it: Desiris knows that tune, and it is counted one, two, three); the violin, a tune of nobody's.
struct Busk { float gain = 0, to = 0, pan = 0, t = 0; int step = 0; } busks[3]; const float BUSK_BEAT[3] = {.150f, .41f, .125f}, BUSK_FALL = .4f;   // a sixteenth of the guitar, a quarter of the violin, a sixteenth of the piano (a little slower than it was written, 140: she plays for herself)
const int BUSK_FROM = 16, BUSK_TO = 84, PHRASE = 4; const float BUSK_SLOWS = .30f, BUSK_STRUM = .022f, BUSK_GAY = .18f;   // the bars that go round; how much the end of a phrase slows down; from one string to the next
// Deborah, at home: "Your Corner of the Galaxy", from its first bar each time she begins again (the user's choice). Two hands: the two voices of the tune in the right one, the bass in the left; nobody drums.
const float PIANO_GAIN[3] = {.105f, .105f, .115f};   // tracks 1 and 2 of the file, then its bass
void piano(Busk& q) {
    const Song& song = SONGS[SONG_CORNER]; const Score2& s = songs[SONG_CORNER]; const int bar = song.beats * BEAT_STEPS, all = (int)s.at.size(); if (q.gain < .01f || !all) { q.step = 0; q.t = .1f; return; } const int at = q.step++ % ((all + bar - 1) / bar * bar), in = at % (PHRASE * bar); q.t += BUSK_BEAT[2] * (1 + BUSK_SLOWS * std::max(0.f, (in - (PHRASE - .5f) * bar) / (.5f * bar))) * (1 + .03f * rnd()); if (at >= all) return;
    const float held = BUSK_BEAT[2] * BEAT_STEPS / s.ticks; for (const MidiNote& n : s.at[at]) { const int v = n.track - 1; if (v < 0 || v > 2) continue; const bool left = v == 2; play(I_KEYS, hz(n.key - 57.f), PIANO_GAIN[v] * q.gain * (1 + rnd() * .10f), q.pan + (left ? -.06f : .06f), std::max(left ? 1.2f : .7f, n.len * held + .5f), left ? .1f : .4f, 0, .35f); } }
void guitar(Busk& q) {
    const Song& song = SONGS[SONG_KNIGHTS]; const Score2& s = songs[SONG_KNIGHTS]; const int bar = song.beats * BEAT_STEPS, at = BUSK_FROM * bar + q.step++ % ((BUSK_TO - BUSK_FROM) * bar), in = at % (PHRASE * bar); q.t += BUSK_BEAT[0] * (1 + BUSK_SLOWS * std::max(0.f, (in - (PHRASE - .5f) * bar) / (.5f * bar))) * (1 - BUSK_GAY * ease); if (q.gain < .01f || at >= (int)s.at.size()) return;
    int string = 0; for (const MidiNote& n : s.at[at]) { const int v = n.track - 1; if (v < 0 || v > V_BASS || v == V_CHORD) continue; const float g = v == V_THEME || v == V_LEAD ? .21f : v == V_BASS ? .15f : in % bar ? .13f : .17f; if (Voice* o = play(I_PLUCK, hz(n.key - 57.f), g * q.gain * (1 + rnd() * .10f), q.pan, v == V_BASS ? 2.4f : 1.7f, v == V_BASS ? .35f : .5f, 0, .3f - .18f * ease)) o->t = -BUSK_STRUM * string++; } }
void busker(float dt) {
    static const int AIR[32] = {12, 99, 15, 14, 12, 99, 7, 99, 8, 99, 12, 10, 8, 99, 5, 99, 7, 99, 10, 12, 15, 99, 14, 12, 10, 99, 14, 10, 7, 99, 99, 99};
    for (int k = 0; k < 3; k++) { Busk& q = busks[k]; q.to -= q.to * dt / BUSK_FALL; q.gain += (q.to - q.gain) * dt * 4; if ((q.t -= dt) > 0) continue; if (k == 0) { guitar(q); continue; } if (k == 2) { piano(q); continue; } q.t += BUSK_BEAT[k]; const int s = q.step++ % 32; if (q.gain < .01f) continue; if (AIR[s] != 99) play(I_BOW, hz((float)AIR[s]), .055f * q.gain, q.pan, BUSK_BEAT[k] * (AIR[(s + 1) % 32] == 99 ? 1.9f : 1.05f), 0, 0, .5f); } }
float flat = 0, flatTo = 0, flatAt = 0; const float FLAT_LOUD = .050f, PIP_T = .13f, PIP_EDGE = .006f; struct Pip { float left = 0, len = 1, hz = 988, g = 0, pan = 0, at = 0; } pip;   // the long note, and the short ones: the same voice, that of a machine
void ambience(float* o) {
    if (din != dinTo) { dinGain -= 1.f / (SR * DIN_FADE); if (dinGain <= 0) { dinGain = 0; din = dinTo; dinT = 0; passIn = .6f; chirpIn = 1.5f; hornIn = 11; motorT = -1; motorIn = 8; brakeIn = 15; bikeIn = 6; dovesIn = 3.5f; steamIn = 4; cupIn = .8f; gameIn = 1; for (Pass& p : pass) p.on = false; } } else if (din && dinGain < 1) dinGain = std::min(1.f, dinGain + 1.f / (SR * DIN_FADE));
    ease += (easeTo - ease) / (SR * EASE_SLOW); roll += (rollTo - roll) * .0009f; rollTo -= rollTo / (SR * ROLL_FALL);
    const float dt = 1.f / SR; float g = dinGain * dinLevel, n0 = rnd(), n1 = rnd(), l = 0, r = 0; const double was = dinT; dinT += dt; auto due = [&](double every, double at) { return std::floor((dinT - at) / every) > std::floor((was - at) / every) && dinT > at; };
    flat += (flatTo - flat) * .004f; if (flat > .0005f) { flatAt += 988 * dt; flatAt -= std::floor(flatAt); const float y = (std::sin(TAU * flatAt) + .22f * std::sin(TAU * 2 * flatAt) + .08f * std::sin(TAU * 3 * flatAt)) * FLAT_LOUD * flat; l += y * .8f; r += y; }
    if (pip.left > 0) { pip.left -= dt; pip.at += pip.hz * dt; pip.at -= std::floor(pip.at); const float e = std::min(1.f, std::min(pip.left, pip.len - pip.left) / PIP_EDGE), y = (std::sin(TAU * pip.at) + .22f * std::sin(TAU * 2 * pip.at) + .08f * std::sin(TAU * 3 * pip.at)) * FLAT_LOUD * pip.g * std::max(0.f, e); l += y * std::sqrt(.5f * (1 - pip.pan)) * 1.3f; r += y * std::sqrt(.5f * (1 + pip.pan)) * 1.3f; }
    if (din == DIN_ROOM || din == DIN_LATE) {
        for (int k = 0; k < 3; k++) { hum[k] += 50.f * (k + 1) * dt; hum[k] -= std::floor(hum[k]); } float tube = std::sin(TAU * hum[1]) * .010f + std::sin(TAU * hum[0]) * .006f + std::pow(std::fabs(std::sin(TAU * hum[1])), 24.f) * .008f;   // the neon tubes
        float slow = .8f + .2f * std::sin((float)dinT * .37f); l += low[0].run(n0, 60, 340) * .20f * slow + tube; r += low[1].run(n1, 60, 340) * .20f * slow + tube; l += air2[0].run(n1, 900, 2400) * .010f; r += air2[1].run(n0, 900, 2400) * .010f;   // the air that is pumped in
        if (din == DIN_ROOM && due(BEEP_EVERY, .5)) { play(I_CHOIR, 988, .016f * g, .55f, .13f, 0, 0, .5f); }                                      // a heart, somewhere, on a screen
        if (due(2.7, 1.1)) play(I_TONE, 1250, .020f * g, -.5f, .05f, 1.7f, 0, .7f);                                              // a tap that drips
        if (due(17, 6)) { play(I_NOISE, 260, .16f * g, .75f, .5f, .5f, 0, .9f); play(I_DRUM, 74, .10f * g, .75f, .4f, .8f, 0, .9f); } // a door, two corridors away
    } else if (din == DIN_STREET) {
        float slow = (.75f + .25f * std::sin((float)dinT * .23f)) * (1 - .8f * ease); l += low[0].run(n0, 30, 170) * .62f * slow; r += low[1].run(n1, 30, 170) * .62f * slow; l += air2[0].run(n1, 300, 1500) * .022f; r += air2[1].run(n0, 300, 1500) * .022f;   // the town
        lub += (24.f + .7f * wob) * dt; if (lub > 1) { lub -= 1; wob = rnd(); } float idle = std::exp(-lub * 5) * std::sin(TAU * 62 * lub * .04f * 24) * .032f; l += idle * .45f; r += idle;   // the engines that wait at the red lamp
        if ((passIn -= dt) <= 0) { passIn = 3.6f + 2.6f * (rnd() + 1); for (Pass& p : pass) if (!p.on) { p.on = true; p.t = 0; p.len = 3.6f + rnd() * .9f; p.way = rnd() > 0 ? 1 : -1; p.g = .16f + .06f * rnd(); p.f = 1 + .2f * rnd(); break; } }
        for (int k = 0; k < 3; k++) { Pass& p = pass[k]; if (!p.on) continue; p.t += dt; float u = p.t / p.len * 2 - 1; if (u >= 1) { p.on = false; continue; } float e = std::pow(1 - u * u, 2.f) / (1 + 5 * u * u), y = hiss[k].run(k ? n0 : n1, 140 * p.f, (u < 0 ? 1050 : 820) * p.f) * e * p.g * 2.2f, pan = .85f * p.way * u / (.35f + std::fabs(u)); l += y * std::sqrt(.5f * (1 - pan)); r += y * std::sqrt(.5f * (1 + pan)); }
        if ((chirpIn -= dt) <= 0) { chirpIn = 1.6f + 2.4f * (rnd() + 1); float f = 3300 + 700 * rnd(), pan = .8f * rnd(); int n = 2 + (int)(1.5f * (rnd() + 1)); for (int k = 0; k < n; k++) if (Voice* v = play(I_TONE, f * (1 + .07f * k), .013f * g, pan, .07f, k % 2 ? .72f : 1.3f, 0, .25f)) v->t = -.11f * k; }   // sparrows
        if ((hornIn -= dt) <= 0) { hornIn = 19 + 8 * rnd(); const int n = rnd() > .3f ? 2 : 1; const float pan = rnd() > 0 ? .7f : -.7f, f = 1 + .12f * rnd(); for (int k = 0; k < n; k++) for (float h : {370.f, 440.f}) if (Voice* v = play(I_BOW, h * f, .030f * g, pan, n == 2 && k == 0 ? .13f : .38f, 0, 0, .8f)) v->t = -.22f * k; }
        crowd.run(dt, l, r, .085f);                                                                                              // the town talks
        if (motorT < 0 && (motorIn -= dt) <= 0) { motorT = 0; motorWay = rnd() > 0 ? 1 : -1; }                                    // a motorbike, one street away: it climbs through its gears
        if (motorT >= 0) { motorT += dt; const float u = motorT / 5.2f * 2 - 1; if (u >= 1) { motorT = -1; motorIn = 24 + 10 * rnd(); } else { const float gear = std::fmod(motorT, 1.7f) / 1.7f; motorPh += (62 + 74 * gear) * (u < 0 ? 1.05f : .94f) * dt; motorPh -= std::floor(motorPh); const float e = std::pow(1 - u * u, 2.f) / (1 + 6 * u * u), y = pane2[0].run((motorPh < .32f ? 1.f : -.4f) + .3f * n0, 70, 900) * e * .13f, pn = .85f * motorWay * u / (.4f + std::fabs(u)); l += y * std::sqrt(.5f * (1 - pn)); r += y * std::sqrt(.5f * (1 + pn)); } }
        if ((brakeIn -= dt) <= 0) { brakeIn = 27 + 9 * rnd(); play(I_TONE, 2350, .011f * g, .5f, .9f, .82f, 0, .6f); if (Voice* v = play(I_NOISE, 2600, .13f * g, .5f, .55f, .6f, 0, .5f)) v->t = -1.0f; }      // a bus stops, and breathes out
        if ((bikeIn -= dt) <= 0) { bikeIn = 21 + 9 * rnd(); const float pan = .6f * rnd(); for (int k = 0; k < 5; k++) if (Voice* v = play(I_BELL, 2480, .022f * g, pan, .35f, 1, 0, .3f)) v->t = -.055f * k - (k > 2 ? .22f : 0); }    // a bicycle
        if ((dovesIn -= dt) <= 0) { dovesIn = 9 + 5 * rnd(); const float pan = .7f * rnd(); for (int k = 0; k < 3; k++) if (Voice* v = play(I_CHOIR, k == 1 ? 432 : 372, .020f * g, pan, k == 1 ? .42f : .22f, 0, 0, .5f)) v->t = k == 0 ? 0 : k == 1 ? -.26f : -.74f; }   // pigeons, on a ledge
        if (due(53, 20)) for (int k = 0; k < 10; k++) if (Voice* v = play(I_CHOIR, k & 1 ? 580 : 435, .0085f * g, -.8f + k * .12f, .62f, 0, 0, .95f)) v->t = -.62f * k;   // somebody is being taken to hospital, on the other side of the town
        if (due(TOCK_EVERY, .3)) play(I_TICK, 900, .05f * g, .6f, .05f, 0, 0, .15f);                                              // the lamp ticks, for those who cannot see it
    }
    if (din == DIN_CAFE || din == DIN_STUDIO || din == DIN_HIFI) {   // inside a shop: the same town, behind a pane of glass
        l += low[0].run(n0, 30, 130) * .34f; r += low[1].run(n1, 30, 130) * .34f; if ((passIn -= dt) <= 0) { passIn = 6 + 3 * rnd(); play(I_NOISE, 170, .16f * g, .7f, 3.2f, .8f, .9f, .2f); }
        if (due(41, 13)) { play(I_BOW, 300, .010f * g, .8f, .3f, 0, 0, .8f); play(I_BOW, 356, .009f * g, .8f, .3f, 0, 0, .8f); }
        if (din == DIN_CAFE) { crowd.run(dt, l, r, .19f); hum[2] += 50 * dt; hum[2] -= std::floor(hum[2]); const float fridge = std::sin(TAU * hum[2]) * .012f; l += fridge; r += fridge * .5f;
            if ((cupIn -= dt) <= 0) { cupIn = 1.3f + 1.1f * rnd(); const float f = 2900 + 900 * rnd(), pan = .8f * rnd(); const int n = 1 + (int)(1.4f * std::fabs(rnd()) + .5f); for (int k = 0; k < n; k++) if (Voice* v = play(I_BELL, f * (1 + .08f * k), .016f * g, pan, .16f, 1, 0, .4f)) v->t = -.13f * k; }   // cups, spoons
            if ((steamIn -= dt) <= 0) { steamIn = 15 + 5 * rnd(); play(I_NOISE, 4200, .13f * g, -.5f, 2.3f, .7f, 0, .35f); play(I_DRUM, 120, .10f * g, -.5f, .12f, .9f, 0, .3f); } }                  // the machine
        else if (din == DIN_STUDIO) { if (due(1, .2)) play(I_TICK, 2100, .055f * g, -.55f, .035f, 0, 0, .3f); if (due(1, .7)) play(I_TICK, 1500, .045f * g, -.55f, .035f, 0, 0, .3f); hum[3] += (6800.f + 500 * std::sin((float)dinT * .5f)) * dt; hum[3] -= std::floor(hum[3]); const float lamp = std::sin(TAU * hum[3]) * .0016f; l += lamp; r += lamp; }   // a clock that works; two lamps that sing
        else { for (int k = 0; k < 2; k++) { hum[k] += 50.f * (k + 1) * dt; hum[k] -= std::floor(hum[k]); } const float set_ = std::sin(TAU * hum[1]) * .012f, hiss_ = snow.run(n0, 1800, 7000) * .050f * (.9f + .1f * std::sin((float)dinT * 7)); l += set_ + hiss_; r += set_ + hiss_ * .7f; crowd.run(dt, l, r, .035f);     // ten sets, and one of them plays a game: a blade in the air, a leap, feet, very small
            if ((gameIn -= dt) <= 0) { gameBeat = !gameBeat; gameIn = gameBeat ? .34f : .9f + .5f * rnd(); const float w = rnd(); if (w > .35f) play(I_NOISE, 3300, .050f * g, -.2f, .13f, .5f, 0, .1f); else if (w > -.2f) play(I_TONE, 900, .012f * g, -.2f, .16f, 1.9f, 0, .1f); else for (int k = 0; k < 3; k++) if (Voice* v = play(I_TICK, 1900, .06f * g, -.2f, .03f, 0, 0, .1f)) v->t = -.12f * k; } } }
    if (din == DIN_MARKET || din == DIN_PARK) {   // out of doors, and no engine near
        const bool park = din == DIN_PARK; const float slow = (.75f + .25f * std::sin((float)dinT * .23f)) * (1 - .88f * ease); l += low[0].run(n0, 30, 150) * (park ? .20f : .34f) * slow; r += low[1].run(n1, 30, 150) * (park ? .20f : .34f) * slow; const float leaf = (park ? .050f : .014f) * (.6f + .4f * std::sin((float)dinT * .41f) * std::sin((float)dinT * .17f)); l += air2[0].run(n1, 1400, 5200) * leaf; r += air2[1].run(n0, 1400, 5200) * leaf; crowd.run(dt, l, r, (park ? .045f : .20f) * (1 - .82f * ease));
        if ((chirpIn -= dt) <= 0) { chirpIn = (park ? .7f : 2.2f - 1.2f * ease) + 1.4f * (rnd() + 1); const float f = 3100 + 900 * rnd(), pan = .8f * rnd(); const int n = 2 + (int)(2 * (rnd() + 1)); for (int k = 0; k < n; k++) if (Voice* v = play(I_TONE, f * (1 + .07f * (k % 3)), .013f * g, pan, .07f, k % 2 ? .72f : 1.3f, 0, .3f)) v->t = -.10f * k; }
        if ((dovesIn -= dt) <= 0) { dovesIn = 7 + 4 * rnd(); const float pan = .7f * rnd(); for (int k = 0; k < 3; k++) if (Voice* v = play(I_CHOIR, k == 1 ? 432 : 372, .018f * g * (1 - .8f * ease), pan, k == 1 ? .42f : .22f, 0, 0, .5f)) v->t = k == 0 ? 0 : k == 1 ? -.26f : -.74f; }
        if (park && (brakeIn -= dt) <= 0) { brakeIn = 9 + 5 * rnd(); const float pan = .8f * rnd(); const int n = 1 + (int)(1.5f * (rnd() + 1)); for (int k = 0; k < n; k++) { if (Voice* v = play(I_NOISE, 620, .16f * g, pan, .10f, .6f, 0, .5f)) v->t = -.30f * k; if (Voice* v = play(I_BOW, 260, .020f * g, pan, .09f, 0, 0, .5f)) v->t = -.30f * k; } }      // a dog
        if (!park && (cupIn -= dt) <= 0) { cupIn = 2.4f + 1.6f * rnd(); play(I_BELL, 2300 + 700 * rnd(), .012f * g, .8f * rnd(), .12f, 1, 0, .3f); } }   // coins
    if (din == DIN_SEA) {   // three waves that never come together, and gulls
        static const float LONG[3] = {7.1f, 9.7f, 12.9f}, SIDE[3] = {-.5f, .45f, 0}; for (int k = 0; k < 3; k++) { const float u = std::fmod((float)dinT + k * 2.9f, LONG[k]) / LONG[k], e = u < .42f ? std::pow(u / .42f, 2.2f) : std::pow(1 - (u - .42f) / .58f, 1.8f), y = hiss[k].run(k & 1 ? n1 : n0, u < .42f ? 90 : 420, 420 + 2600 * (u < .42f ? u : .42f)) * e * .34f; l += y * std::sqrt(.5f * (1 - SIDE[k])); r += y * std::sqrt(.5f * (1 + SIDE[k])); } l += low[0].run(n0, 30, 110) * .30f; r += low[1].run(n1, 30, 110) * .30f;
        if ((dovesIn -= dt) <= 0) { dovesIn = 6 + 4 * rnd(); const float pan = .9f * rnd(), f = 1250 + 200 * rnd(); const int n = 2 + (int)(1.5f * (rnd() + 1)); for (int k = 0; k < n; k++) if (Voice* v = play(I_TONE, f * (1 - .03f * k), .015f * g, pan, .26f, .74f, 0, .7f)) v->t = -.34f * k; } }
    if (din == DIN_WIND) {   // high up, or far from everything
        const float a = .55f + .45f * std::sin((float)dinT * .31f) * std::sin((float)dinT * .13f + 1), c = 300 + 260 * a; l += hiss[0].run(n0, c * .5f, c * 1.6f) * .20f * a; r += hiss[1].run(n1, c * .55f, c * 1.7f) * .20f * a; l += low[0].run(n0, 30, 120) * .34f; r += low[1].run(n1, 30, 120) * .34f; if ((hornIn -= dt) <= 0) { hornIn = 17 + 7 * rnd(); play(I_BOW, 370, .007f * g, .7f * rnd(), .4f, 0, 0, .95f); } }
    if (din == DIN_HALL) {   // a building that hums: air, a lift that travels, a bell for each floor
        const float slow = (.8f + .2f * std::sin((float)dinT * .37f)) * (1 - .7f * ease); l += low[0].run(n0, 50, 260) * .16f * slow; r += low[1].run(n1, 50, 260) * .16f * slow; hum[1] += 62 * dt; hum[1] -= std::floor(hum[1]); const float motor = std::sin(TAU * hum[1]) * .012f * std::max(0.f, std::sin((float)dinT * .45f)); l += motor; r += motor * .6f; crowd.run(dt, l, r, .030f); if (due(14, 5)) { play(I_BELL, 1318, .030f * g, .3f, .8f, 1, 0, .6f); if (Voice* v = play(I_BELL, 1046, .026f * g, .3f, 1.0f, 1, 0, .6f)) v->t = -.38f; } }
    if (din == DIN_WASH) {   // nine drums that turn, each at its own pace, and buttons that knock against the glass
        for (int k = 0; k < 3; k++) { hum[k] += (47.f + 5 * k) * dt; hum[k] -= std::floor(hum[k]); const float turn_ = .55f + .45f * std::sin((float)dinT * (4.1f + .7f * k) + k), y = (std::sin(TAU * hum[k]) * .016f + low[k & 1].run(k & 1 ? n1 : n0, 50, 210) * .10f) * turn_; l += y * (k == 2 ? .4f : 1); r += y * (k == 0 ? .4f : 1); } const float slosh = hiss[0].run(n0, 500, 2400) * .045f * std::pow(.5f + .5f * std::sin((float)dinT * 4.1f), 3.f); l += slosh; r += slosh * .7f;
        if ((cupIn -= dt) <= 0) { cupIn = .5f + .5f * std::fabs(rnd()); play(I_TICK, 1500 + 700 * rnd(), .040f * g, .8f * rnd(), .03f, 0, 0, .3f); } if ((passIn -= dt) <= 0) { passIn = 9 + 4 * rnd(); play(I_NOISE, 170, .11f * g, .7f, 3.2f, .8f, .9f, .2f); } if (due(33, 12)) for (int k = 0; k < 3; k++) if (Voice* v = play(I_BELL, 1760, .024f * g, -.4f, .5f, 1, 0, .4f)) v->t = -.42f * k; }      // one of them is done
    if (din == DIN_ARCADE) {   // nine machines that call at the same time, and nobody listens to them
        crowd.run(dt, l, r, .07f); hum[0] += 60 * dt; hum[0] -= std::floor(hum[0]); const float buzz = std::sin(TAU * hum[0]) * .010f; l += buzz; r += buzz; static const int8_t CALLS[4][8] = {{0, 4, 7, 12, 7, 12, 16, 19}, {12, 11, 9, 7, 5, 4, 2, 0}, {0, 0, 12, 0, 3, 3, 15, 3}, {7, 12, 7, 14, 7, 16, 7, 19}}; static int who = 0, at = 8; if ((gameIn -= dt) <= 0) { gameIn = .085f; if (at < 8) { play(I_TONE, hz((float)CALLS[who][at] + 12 + 5 * (who & 1)), .016f * g, -.8f + .5f * who, .10f, 0, 0, .25f); at++; } }
        if ((cupIn -= dt) <= 0) { cupIn = 1.5f + 1.1f * rnd(); who = (who + 1 + (int)(std::fabs(rnd()) * 2)) % 4; at = 0; } if ((passIn -= dt) <= 0) { passIn = 5 + 3 * rnd(); const float pan = .8f * rnd(); for (int k = 0; k < 4; k++) if (Voice* v = play(I_BELL, 2300 + 300 * k, .012f * g, pan, .25f, 1, 0, .2f)) v->t = -.07f * k; } }      // and coins
    if (din == DIN_FILM) {   // the machine behind the wall, the sea in the loudspeakers, somebody's paper bag
        if ((gameIn -= dt) <= 0) { gameIn = 1 / 24.f * 2; play(I_TICK, 1150, .010f * g, 0, .012f, 0, 0, .5f); } l += low[0].run(n0, 40, 160) * .16f; r += low[1].run(n1, 40, 160) * .16f; const float u = std::fmod((float)dinT, 8.3f) / 8.3f, e = u < .4f ? std::pow(u / .4f, 2.f) : std::pow(1 - (u - .4f) / .6f, 1.7f); l += hiss[0].run(n0, 300, 2300) * .22f * e; r += hiss[1].run(n1, 300, 2300) * .22f * e;
        if ((cupIn -= dt) <= 0) { cupIn = 4 + 3 * rnd(); const float pan = .7f * rnd(); for (int k = 0; k < 4; k++) if (Voice* v = play(I_NOISE, 4200, .018f * g, pan, .05f, .5f, 0, .2f)) v->t = -.09f * k; } }
    if (din == DIN_HOME) {   // somebody's home: a clock, a fridge that starts and stops, the town far below; and what a needle hears in an old record
        l += low[0].run(n0, 30, 130) * .16f; r += low[1].run(n1, 30, 130) * .16f; if (due(1, .2)) play(I_TICK, 1700, .040f * g, .35f, .035f, 0, 0, .3f); if (due(1, .7)) play(I_TICK, 1250, .034f * g, .35f, .035f, 0, 0, .3f); hum[2] += 50 * dt; hum[2] -= std::floor(hum[2]); const float fr = std::sin(TAU * hum[2]) * .014f * std::min(1.f, std::max(0.f, 3 * std::sin((float)dinT * .21f))); l += fr; r += fr * .3f;
        if ((passIn -= dt) <= 0) { passIn = 9 + 4 * rnd(); play(I_NOISE, 170, .09f * g, .2f, 3.2f, .8f, .9f, .2f); }
        if (tune >= TUNE_TAKES) { const float sc = hiss[0].run(n0, 1500, 6000) * .010f * (.8f + .2f * std::sin((float)dinT * 3.49f)); l += sc; r += sc; if ((cupIn -= dt) <= 0) { cupIn = .05f + .22f * std::fabs(rnd()); play(I_TICK, 2600, (.02f + .05f * std::fabs(rnd())) * g, .3f, .012f, 0, 0, 0); } } }
    if (din == DIN_WIRE) {   // nothing there; it hums, like a set that has been left on
        for (int k = 0; k < 3; k++) { hum[k] += (k == 2 ? 15734.f * .5f : 60.f * (k + 1)) * dt; hum[k] -= std::floor(hum[k]); } const float y = std::sin(TAU * hum[0]) * .030f + (hum[1] < .5f ? 1 : -1) * .006f + std::sin(TAU * hum[2]) * .0022f, w = .8f + .2f * std::sin((float)dinT * .9f); l += y * w; r += y * w; if (due(3.1, 1)) play(I_TICK, 2600, .03f * g, .8f * rnd(), .02f, 0, 0, .8f); }
    if (din == DIN_WAKE) {   // blood, breath that gets shorter, and a whistle in the ears; the room comes through, from very far
        const float fast = std::min(1.f, (float)dinT * .16f); breathPh += dt / (1.5f - .75f * fast); breathPh -= std::floor(breathPh); const float e = breathPh < .42f ? std::sin(3.14159f * breathPh / .42f) : breathPh < .55f ? 0 : std::sin(3.14159f * (breathPh - .55f) / .45f) * .7f, in = breathPh < .5f ? 1.f : .62f;
        l += hiss[0].run(n0, 500 * in, 2100 * in) * .30f * e; r += hiss[1].run(n1, 500 * in, 2100 * in) * .30f * e; l += low[0].run(n0, 30, 120) * .55f; r += low[1].run(n1, 30, 120) * .55f; hum[3] += 5200.f * dt; hum[3] -= std::floor(hum[3]); const float ring = std::sin(TAU * hum[3]) * .012f * std::min(1.f, (float)dinT); l += ring; r += ring;
        const double beat = .78 - .28 * fast; if ((beatIn -= dt) <= 0) { beatIn = (float)beat; play(I_DRUM, 46, .75f * g, 0, .35f, .1f, 0, .1f); if (Voice* v = play(I_DRUM, 40, .5f * g, 0, .3f, .1f, 0, .1f)) v->t = -.17f; play(I_CHOIR, 988, .020f * g, .5f, .12f, 0, 0, .6f); } }
    o[0] = l * g; o[1] = r * g;
    if (roll > .02f) { float v = std::min(1.f, roll / 4), y = wheel.run(n0, 90, 260 + 500 * v) * .30f * v + rub.run(n1, 1800, 4200) * .012f * v; rollPh += roll * .52f * dt; if (rollPh > 1) { rollPh -= 1; play(I_TONE, 1480 + 60 * rnd(), .012f, .05f, .16f, 1.25f, 0, .2f); } o[0] += y; o[1] += y; }   // rubber, and one hub that wants oil
}
// The night: two low strings that never quite agree, air that comes and goes, wood that creaks at no regular time, a bow drawn far away.
float dread = 0, dreadTo = 0, deep[3] = {0, 0, 0}, creakIn = 6, moanIn = 15; double dreadT = 0; Band2 breath[2];
const float DREAD_LOUD = .050f, DREAD_AWAY = .52f;   // how loud; how much of the music it takes away
void night(float* o) {
    const float dt = 1.f / SR; dread += (dreadTo - dread) * .00004f; o[0] = o[1] = 0; if (dread < .003f) return; dreadT += dt; const float F[3] = {41.2f, 43.0f, 61.1f}, slow = .55f + .45f * std::sin((float)dreadT * .19f), n0 = rnd(), n1 = rnd(); float y = 0;
    for (int k = 0; k < 3; k++) { deep[k] += F[k] * dt; deep[k] -= std::floor(deep[k]); y += (std::sin(TAU * deep[k]) + .45f * std::sin(TAU * 2 * deep[k]) + .20f * std::sin(TAU * 3 * deep[k])) * (k == 2 ? .35f * slow : .6f); }
    const float a = std::pow(.5f + .5f * std::sin((float)dreadT * .43f), 3.f), b = std::pow(.5f + .5f * std::sin((float)dreadT * .31f + 2), 3.f); o[0] = (y * DREAD_LOUD + breath[0].run(n0, 240, 700) * .10f * a) * dread; o[1] = (y * DREAD_LOUD + breath[1].run(n1, 240, 700) * .10f * b) * dread;
    if ((creakIn -= dt) <= 0) { creakIn = 7 + 6 * (rnd() + 1); const float pan = .9f * rnd(), f = 150 + 50 * rnd(); const int n = 4 + (int)(2.5f * (rnd() + 1)); for (int k = 0; k < n; k++) if (Voice* v = play(I_TICK, f * (1 + .06f * k), .09f * dread, pan, .05f, .6f, 0, .8f)) v->t = -(.05f * k + .016f * k * k * .5f); }
    if ((moanIn -= dt) <= 0) { moanIn = 21 + 12 * (rnd() + 1); play(I_BOW, 92.5f * (1 + .01f * rnd()), .035f * dread, .8f * rnd(), 2.6f, 0, 0, .95f); play(I_BOW, 98.f, .024f * dread, .8f * rnd(), 2.2f, 0, 0, .95f); }
}
void callback(void*, Uint8* s, int n) { synthRender((float*)s, n / 8); }
struct Lock { Lock() { if (dev) SDL_LockAudioDevice(dev); } ~Lock() { if (dev) SDL_UnlockAudioDevice(dev); } };
}  // namespace

void synthRender(float* out, int frames) {
    for (int i = 0; i < frames; i++) {
        if (nextTune != tune) { tuneGain -= 1.f / (SR * 1.1f); if (tuneGain <= 0) { tune = nextTune; step = 0; stepAt = now + .15; reelOn = -1; } } else if (tuneGain < 1) tuneGain = std::min(1.f, tuneGain + 1.f / (SR * .4f));
        mood += (moodTo - mood) * .00003f; muffle += (muffleTo - muffle) * .0004f; duck += (1 - duck) * .00008f;
        if (tune && now >= stepAt) { farther = 1 - DREAD_AWAY * dread; seq(); farther = 1; if (tune >= TUNE_TAKES) stepAt += 1; else if (tune >= TUNE_KNIGHTS) stepAt += 60 / BANDS[tune - TUNE_KNIGHTS].bpm / BEAT_STEPS; else { const Score& s = SCORES[tune]; stepAt += 60 / s.bpm / 2 * (step % 2 ? 1 - s.swing : 1 + s.swing); } step++; }
        float l = 0, r = 0, sl = 0, sr = 0, bx = 0; int k = 0; for (Voice& v : voices) { if (!v.on) { k++; continue; } float y = voice(v); if (v.box) { bx += y * BOX_GAME; k++; continue; } float gl = std::sqrt(.5f * (1 - v.pan)), gr = std::sqrt(.5f * (1 + v.pan)); l += y * gl; r += y * gr; sl += y * gl * v.send; sr += y * gr * v.send; k++; } { float d[2]; night(d); l += d[0]; r += d[1]; }
        { busker(1.f / SR); float d[2]; ambience(d); l += d[0]; r += d[1]; }
        { float y = saying(); if (said.box) { bx += y * (said.gl + said.gr) * BOX_TALK; y = 0; } boxGain += ((telly ? 1 : 0) - boxGain) * BOX_EASE; const float b = std::tanh(speaker.run(bx, BOX_LOW, BOX_HIGH) * 1.5f) * BOX_LEVEL * boxGain; l += b; r += b; sl += b * BOX_ROOM; sr += b * BOX_ROOM; l += y * said.gl; r += y * said.gr; sl += y * said.gl * VOICE_ROOM; sr += y * said.gr * VOICE_ROOM; }
        if (!std::isfinite(l + r + sl + sr)) { for (Voice& v : voices) v.on = false; l = r = sl = sr = 0; }   // whatever the cause: one click, never the silence
        if (tune >= TUNE_TAKES) { float d[2]; reel(tune - TUNE_TAKES, d); if (din == DIN_HOME) { const float m = needle.run((d[0] + d[1]) * .5f, 140, 4200) * .62f; d[0] = m * .75f; d[1] = m; }   /* two small boxes in a corner */ const float g = std::max(0.f, tuneGain) * (1 - DREAD_AWAY * dread); l += d[0] * g; r += d[1] * g; }
        float o[2] = {l + hall.run(0, sl) * .85f, r + hall.run(1, sr) * .85f}; if (!std::isfinite(o[0] + o[1] + mlp2[0] + mlp2[1])) { hall = Hall(); o[0] = l; o[1] = r; mlp[0] = mlp[1] = mlp2[0] = mlp2[1] = 0; } float c = 1 - muffle * .965f; for (int s = 0; s < 2; s++) { mlp[s] += (o[s] - mlp[s]) * c; mlp2[s] += (mlp[s] - mlp2[s]) * std::min(1.f, c * 1.4f); float y = muffle > .01f ? mlp2[s] * (1 + muffle * .5f) : o[s]; out[i * 2 + s] = muted ? 0 : std::tanh(y * 1.15f) * .82f * aside; }
        aside += ((paused ? PAUSED : 1) - aside) * PAUSE_EASE; now += 1.0 / SR; } }
bool slurp(const char* path, std::vector<unsigned char>& d) { FILE* f = std::fopen(path, "rb"); if (!f) return false; unsigned char b[4096]; size_t n; while ((n = std::fread(b, 1, sizeof b, f)) > 0) d.insert(d.end(), b, b + n); std::fclose(f); return !d.empty(); }
static bool deaf = false;
// ---- the mouth of whoever is heard, read from the recording itself: the more sound between 450 and 1300 Hz, the more it is open (an A has much of it, an I or
// an M hardly any); against it, what is above 1700 Hz says whether the lips are drawn wide (I, E) or rounded (O, OU). Known in advance, so nothing lags behind.
struct Lip { float open, wide; }; static std::vector<Lip> lips; static const float LIPS_HZ = 100, LIPS_AHEAD = .03f, LIPS_SOFT = 2.2f;   // so many times a second; the mouth is ready a little before the sound; how soft it moves, in those steps
static void readLips(const std::vector<float>& pcm, int hz) {
    const size_t n = (size_t)(pcm.size() * LIPS_HZ / hz) + 1; std::vector<float> a(n, 0.f), i(n, 0.f), all(n, 0.f); auto k = [&](float f) { return 1 - std::exp(-6.2832f * f / hz); };
    const float k1 = k(450), k2 = k(1300), k3 = k(1700), k4 = k(3400); float p1 = 0, p2 = 0, q1 = 0, q2 = 0, r1 = 0, r2 = 0, u1 = 0, u2 = 0;
    for (size_t s = 0; s < pcm.size(); s++) { const float x = pcm[s]; p1 += (x - p1) * k1; p2 += (p1 - p2) * k1; q1 += (x - q1) * k2; q2 += (q1 - q2) * k2; r1 += (x - r1) * k3; r2 += (r1 - r2) * k3; u1 += (x - u1) * k4; u2 += (u1 - u2) * k4; const size_t c = std::min(n - 1, (size_t)(s * LIPS_HZ / hz)); const float mid = q2 - p2, high = u2 - r2; a[c] += mid * mid; i[c] += high * high; all[c] += x * x; }
    auto soften = [&](std::vector<float>& v) { std::vector<float> o(n); for (size_t c = 0; c < n; c++) { float t = 0, w = 0; for (int d = -7; d <= 7; d++) { const long e = (long)c + d; if (e < 0 || e >= (long)n) continue; const float g = std::exp(-.5f * d * d / (LIPS_SOFT * LIPS_SOFT)); t += g * std::sqrt(v[e]); w += g; } o[c] = t / w; } v = o; };
    soften(a); soften(i); soften(all); auto top = [&](std::vector<float> v) { const size_t at = (size_t)(.93f * (n - 1)); std::nth_element(v.begin(), v.begin() + at, v.end()); return std::max(1e-5f, v[at]); }; const float ta = top(a), ti = top(i), tl = top(all);
    lips.assign(n, Lip{0, 0}); for (size_t c = 0; c < n; c++) { const float o = a[c] / ta, h = i[c] / ti, l = all[c] / tl; lips[c].open = std::min(1.22f, std::max(0.f, 1.12f * std::pow(o, .62f) + .16f * std::min(1.f, l * 1.5f) - .10f)); lips[c].wide = std::max(-1.f, std::min(1.f, (h - o) * 1.6f)) * std::min(1.f, l * 3); } }
// ---- a few words, said by somebody: the whole file is small enough to be decoded at once
bool synthVoice(const char* path, float gain, float pan) {
    std::vector<unsigned char> d; if (deaf || !slurp(path, d)) return false; Said q; q.gl = VOICE_GAIN * gain * std::sqrt(.5f * (1 - pan)); q.gr = VOICE_GAIN * gain * std::sqrt(.5f * (1 + pan)); mp3dec_t m; mp3dec_init(&m); static mp3d_sample_t out[MINIMP3_MAX_SAMPLES_PER_FRAME];
    for (size_t at = 0; at < d.size();) { mp3dec_frame_info_t f{}; const int n = mp3dec_decode_frame(&m, d.data() + at, (int)(d.size() - at), out, &f); if (!f.frame_bytes) break; at += f.frame_bytes; if (n > 0) q.hz = f.hz; for (int i = 0; i < n; i++) q.pcm.push_back(out[i * f.channels] / 32768.f); }
    q.box = telly == TELLY_BOX; if (q.pcm.empty()) return false; readLips(q.pcm, q.hz); Lock l; std::swap(said, q); return true; }
void synthHush() { if (telly == TELLY_BOX) return; lips.clear(); Lock l; said.leaves = true; }
float synthLasts() { return lips.size() / LIPS_HZ; }
float synthSaid() { if (!dev) return -1; Lock l; return (float)(said.at / said.hz); }
bool synthLips(float at, float& open, float& wide) { const float u = std::max(0.f, (at + LIPS_AHEAD) * LIPS_HZ); const size_t i = (size_t)u; if (i + 1 >= lips.size()) { open = wide = 0; return false; } const float k = u - i; open = lips[i].open + (lips[i + 1].open - lips[i].open) * k; wide = lips[i].wide + (lips[i + 1].wide - lips[i].wide) * k; return true; }
void synthNotes(int song, std::vector<SongNote>& out) { out.clear(); if (song < 0 || song >= SONG_COUNT) return; for (const auto& l : songs[song].at) for (const MidiNote& n : l) out.push_back({n.at / (float)songs[song].ticks, n.key, n.track}); }
bool synthSongs() {
    bool all = true; Lock l;
    for (int k = 0; k < SONG_COUNT; k++) { std::vector<unsigned char> d; std::vector<MidiNote> notes; Score2& s = songs[k]; s = Score2(); if (!slurp(SONGS[k].file, d) || !readMidi(d.data(), d.size(), notes, s.ticks) || s.ticks <= 0) { std::fprintf(stderr, "no song in %s\n", SONGS[k].file); all = false; continue; }
        for (const MidiNote& m : notes) { const size_t at = (size_t)((m.at * BEAT_STEPS + s.ticks / 2) / s.ticks); if (at >= s.at.size()) s.at.resize(at + 1); s.at[at].push_back(m); if (m.track == V_BASS + 1) { const size_t bar = at / (SONGS[k].beats * BEAT_STEPS); if (bar >= s.beaten.size()) s.beaten.resize(bar + 1); s.beaten[bar] = 1; } } }
    for (int k = 0; k < TAKE_COUNT; k++) { reels[k].d.clear(); if (!slurp(TAKES[k].file, reels[k].d)) { std::fprintf(stderr, "no recording in %s\n", TAKES[k].file); all = false; } }
    return all; }
bool synthOpen() { SDL_AudioSpec w{}, h{}; w.freq = SR; w.format = AUDIO_F32SYS; w.channels = 2; w.samples = 1024; w.callback = callback; if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false; dev = SDL_OpenAudioDevice(nullptr, 0, &w, &h, 0); if (!dev) return false; SDL_PauseAudioDevice(dev, 0); return true; }
void synthTelly(int t) { Lock l; telly = t; }
void synthMusic(int t) { if (telly) return; Lock l; nextTune = t; }
void synthMood(float i, float m) { if (telly) return; moodTo = i; muffleTo = m; }
void synthDread(float level) { if (telly == TELLY_BOX) return; Lock l; dreadTo = level; }
void synthFlat(float level) { if (telly == TELLY_BOX) return; Lock l; flatTo = level; }
void synthDin(int d, float level) { if (telly == TELLY_BOX) return; Lock l; dinTo = d; dinLevel = level; }
void synthEase(float k) { if (telly == TELLY_BOX) return; Lock lk; easeTo = k < 0 ? 0 : k > 1 ? 1 : k; }
void synthBusk(int who, float gain, float pan) { if (telly == TELLY_BOX) return; Lock l; Busk& q = busks[std::max(0, std::min(2, who))]; q.to = std::max(q.to, gain); q.pan = pan; }
void synthRoll(float speed) { if (telly == TELLY_BOX) return; Lock l; rollTo = std::max(rollTo, std::min(5.f, speed)); }
void synthMute(bool m) { muted = m; }
void synthPause(bool p) { paused = p; }
bool synthMuted() { return muted; }
void synthDeaf(bool d) { deaf = d; }
void synthSfx(int s, float g, float pan, float p) {
    if (deaf) return;
    Lock l; struct Box { Box() { boxed = telly == TELLY_BOX; } ~Box() { boxed = false; } } box; pan = std::max(-.8f, std::min(.8f, pan));
    switch (s) {
    case SFX_SWING: play(I_NOISE, 900 * p, .5f * g, pan, .22f, 6, 0, .3f); play(I_BELL, 1760 * p, .05f * g, pan, 1.0f, 0, 0, .8f); break;
    case SFX_LAND: play(I_NOISE, 5200 * p, .55f * g, pan, .28f, .12f, 0, .4f); play(I_BELL, 1318 * p, .14f * g, pan, 1.4f, 0, 0, .8f); play(I_PLUCK, 880 * p, .3f * g, pan, .8f, 1, 0, .5f); break;
    case SFX_HIT: play(I_DRUM, 95 * p, .75f * g, pan, .4f, 1.4f, 0, .25f); play(I_NOISE, 2600, .5f * g, pan, .14f, .15f, 0, .2f); break;
    case SFX_KILL: play(I_DRUM, 58, .95f * g, pan, .8f, 1, 0, .4f); for (int k = 0; k < 5; k++) play(I_PLUCK, 520 * std::pow(1.335f, 4 - k) * p, .16f * g, pan + (k - 2) * .15f, 1.4f, .9f, 0, .7f); play(I_NOISE, 3000, .35f * g, pan, .5f, .1f, 0, .5f); break;
    case SFX_HURT: play(I_DRUM, 70, .9f * g, pan, .5f, 1.6f, 0, .3f); play(I_TONE, 330, .22f * g, pan, .5f, .35f, 0, .5f); play(I_NOISE, 1500, .5f * g, pan, .3f, .2f, 0, .3f); break;
    case SFX_DASH: play(I_NOISE, 500, .55f * g, pan, .24f, 5, 0, .3f); break;
    case SFX_SLIP: play(I_BELL, 1976, .16f * g, pan, 2, 0, 0, .9f); play(I_BELL, 2637, .10f * g, pan, 2, 0, 0, .9f); play(I_NOISE, 300, .4f * g, pan, .5f, 9, 1.5f, .4f); break;
    case SFX_WIND: play(I_TONE, 210 * p, .075f * g, pan, .45f, 1.9f, 1.4f, .4f); break;
    case SFX_STRIKE: play(I_NOISE, 1500 * p, .5f * g, pan, .20f, .25f, 0, .2f); break;
    case SFX_SHOOT: play(I_PLUCK, 190 * p, .45f * g, pan, .3f, 1, 0, .2f); play(I_NOISE, 3500, .3f * g, pan, .25f, .3f, 0, .2f); break;
    case SFX_SLAM: play(I_DRUM, 42, 1.2f * g, pan, 1.1f, 1.8f, 0, .5f); play(I_NOISE, 700, .8f * g, pan, .6f, .12f, 0, .5f); break;
    case SFX_DOUSE: play(I_NOISE, 700 * p, .20f * g, pan, .5f, .4f, 0, .8f); play(I_DRUM, 52, .30f * g, pan, .7f, .7f, 0, .9f); play(I_BOW, 87.3f, .07f * g, pan, 1.6f, 0, 0, .95f); play(I_BOW, 92.5f, .06f * g, pan, 1.6f, 0, 0, .95f); break;   // a lamp that somebody puts out
    case SFX_STEP: play(I_NOISE, 1300 + 500 * rnd(), .10f * g, pan, .09f, .5f, 0, .1f); break;
    case SFX_SHATTER: for (int k = 0; k < 6; k++) play(I_BELL, 1500 + 420 * k + 200 * rnd(), .07f * g, pan + rnd() * .3f, .9f, 1, 0, .7f); play(I_NOISE, 7000, .4f * g, pan, .35f, .4f, 0, .5f); break;
    case SFX_ICE: play(I_NOISE, 4000, .6f * g, pan, .3f, .08f, 0, .5f); play(I_TONE, 700, .16f * g, pan, .35f, .2f, 0, .7f); break;
    case SFX_EVADE: play(I_NOISE, 700, .4f * g, pan, .2f, 4, 0, .3f); play(I_TONE, 440, .09f * g, pan, .25f, .5f, 0, .4f); break;
    case SFX_CLANG: play(I_BELL, 415, .30f * g, pan, 2.2f, 0, 0, .8f); play(I_BELL, 587, .16f * g, pan, 1.6f, 1, 0, .8f); break;
    case SFX_SIGHT: play(I_NOISE, 250, .5f * g, 0, .7f, 7, 1.2f, .8f); play(I_CHOIR, 440, .09f * g, 0, 1.4f, 0, 0, .9f); play(I_CHOIR, 659, .06f * g, 0, 1.4f, 0, 0, .9f); break;
    case SFX_SIGHT_OFF: play(I_NOISE, 2600, .45f * g, 0, .5f, .08f, 0, .6f); play(I_DRUM, 50, .6f * g, 0, .6f, .3f, 0, .4f); break;
    case SFX_REWIND: play(I_NOISE, 400, .55f * g, 0, 1.6f, 8, .6f, .5f); play(I_TONE, 130, .15f * g, 0, 1.6f, 5, .8f, .7f); break;
    case SFX_SEW: for (int k = 0; k < 7; k++) play(I_PLUCK, hz(SCALES[0][k % 5] + 12 * (k / 5)), .10f * g, k * .15f - .45f, 1.8f, .4f, 0, .9f); break;
    case SFX_VOICE: play(I_PLUCK, 330 * p, .10f * g, pan, .14f, .3f, 0, .35f); break;
    case SFX_UI: play(I_PLUCK, 660 * p, .16f * g, 0, .5f, .6f, 0, .6f); break;
    case SFX_BELL: play(I_BELL, 110 * p, .5f * g, pan, 6, 0, 0, 1); play(I_BELL, 220.7f * p, .22f * g, pan, 5, 0, 0, 1); break;
    case SFX_LAUGH: { int n = 6 + (int)(2 * (rnd() + 1)); for (int k = 0; k < n; k++) { const float u = k / (float)n, f = p * (610 - 190 * u) * (k % 2 ? .93f : 1.06f) * (1 + .03f * rnd()), g1 = g * (1 - .45f * u); for (int q = 0; q < 3; q++) if (Voice* v = play(q == 2 ? I_NOISE : I_CHOIR, q == 0 ? f : q == 1 ? f * 2.02f : 2900, (q == 0 ? .11f : q == 1 ? .05f : .06f) * g1, pan, q == 2 ? .06f : .105f, .5f, 0, .55f)) v->t = -.125f * k - (q == 2 ? 0 : .018f); } break; }   // a child who laughs at somebody: short, falling, a breath before each
    case SFX_ROAR: for (int k = 0; k < 4; k++) play(I_BOW, (k & 1 ? 58.3f : 41.2f) * (1 + .5f * (k / 2)) * p, (k < 2 ? .30f : .13f) * g, pan, 1.9f, 0, .12f, .9f); play(I_NOISE, 420 * p, .75f * g, pan, 1.5f, .30f, .10f, .8f); play(I_NOISE, 1500 * p, .16f * g, pan, 1.1f, .25f, .2f, .8f); play(I_DRUM, 38, .8f * g, pan, 1.4f, .7f, 0, .8f); break;   // very low, and it is more a complaint than a threat
    case SFX_FLAME: play(I_NOISE, 520 * p, .55f * g, pan, .9f, 2.6f, .22f, .35f); play(I_NOISE, 2400 * p, .16f * g, pan, .6f, .5f, .1f, .3f); break;
    case SFX_PURR: for (int k = 0; k < 30; k++) { const float u = k / 30.f, in = std::sin(3.1416f * u), out = k < 15 ? 1.f : .82f; if (Voice* v = play(I_NOISE, p * 210 * out, .20f * g * (.35f + .65f * in), pan, .030f, .5f, 0, .2f)) v->t = -.052f * k; if (k % 2 == 0) if (Voice* v = play(I_CHOIR, p * 54 * out, .10f * g * in, pan, .060f, .5f, 0, .2f)) v->t = -.052f * k; } break;      // he breathes in, he breathes out
    case SFX_SHRIEK: for (int k = 0; k < 9; k++) { const float u = k / 8.f, f = p * (1180 + 760 * std::sin(1.5708f * std::min(1.f, u * 1.7f)) - 420 * u * u) * (1 + (k % 2 ? .035f : -.035f)); for (int q = 0; q < 3; q++) if (Voice* v = play(q == 2 ? I_NOISE : I_CHOIR, q == 0 ? f : q == 1 ? f * 1.505f : 4200, (q == 0 ? .15f : q == 1 ? .07f : .09f * (1 - u)) * g * (1 - .55f * u), pan, .075f, .5f, 0, .6f)) v->t = -.032f * k; } break;   // the doll is pierced: a very short, very high cry, that shakes. Somebody made of cloth
    case SFX_BITE: play(I_NOISE, 2600 * p, .30f * g, pan, .05f, .9f, .002f, .5f); play(I_NOISE, 900 * p, .34f * g, pan, .09f, .7f, .03f, .4f); play(I_NOISE, 1700 * p, .16f * g, pan, .07f, .8f, .11f, .4f); break;   // something is eaten
    case SFX_SLURP: for (int k = 0; k < 6; k++) if (Voice* v = play(I_NOISE, (1500 + 420 * k + 160 * rnd()) * p, (.10f + .028f * k) * g, pan, .075f, .35f, .012f, .4f)) v->t = -.052f * k; break;   // noodles, all at once, and it is allowed
    case SFX_SPRAY: play(I_NOISE, 1700 * p, .15f * g, pan, .42f, .30f, .06f, .35f); play(I_NOISE, 4600 * p, .07f * g, pan, .30f, .35f, .03f, .2f); break;   // a wheel through a puddle
    case SFX_LEAVES: play(I_NOISE, 3100 * p, .085f * g, pan, .20f, .35f, .03f, .15f); play(I_NOISE, 5200 * p, .045f * g, pan, .13f, .4f, .02f, .1f); break;   // somebody walks through a field
    case SFX_HARP: play(I_PLUCK, 262 * p, .13f * g, pan, 2.4f, .15f, 0, .9f); play(I_PLUCK, 524.6f * p, .04f * g, pan, 1.6f, .3f, 0, .9f); break;   // one string of a harp that nobody has tuned for a hundred years
    case SFX_MAT: play(I_DRUM, 82 * p, .60f * g, pan, .20f, .7f, 0, .3f); play(I_NOISE, 1100 * p, .34f * g, pan, .10f, .5f, 0, .3f); break;   // somebody comes down on straw
    case SFX_FLAP: play(I_NOISE, 260 * p, .5f * g, pan, .34f, .45f, .10f, .4f); play(I_DRUM, 44 * p, .22f * g, pan, .3f, .6f, 0, .3f); break;
    case SFX_CHAIN: for (int k = 0; k < 7; k++) if (Voice* v = play(I_TICK, 1000, (.10f + .08f * std::fabs(rnd())) * g, pan + .1f * rnd(), .05f, 0, 0, .3f)) v->t = -(.035f * k + .012f * rnd()); play(I_BELL, (980 + 120 * rnd()) * p, .035f * g, pan, .35f, 1, 0, .4f); break;
    case SFX_PIP: pip.left = pip.len = PIP_T; pip.hz = 988 * p; pip.g = g; pip.pan = pan; break;                                           // a heart, on a machine
    case SFX_CLICK: play(I_TICK, 1500, .30f * g, pan, .04f, 0, 0, .25f); play(I_DRUM, 240, .12f * g, pan, .05f, .5f, 0, .25f); break;   // a switch
    case SFX_HEART: play(I_DRUM, 46, .8f * g, 0, .35f, .1f, 0, .1f); break;
    case SFX_BARE: { float e = dinTo == DIN_ROOM ? .45f : .06f; p *= 1 + .10f * rnd(); play(I_DRUM, 104 * p, .13f * g, pan, .11f, .5f, 0, e); play(I_NOISE, 1500 * p, .15f * g, pan, .055f, .3f, 0, e); play(I_NOISE, 3300 * p, .035f * g, pan, .10f, .5f, 0, e); break; }   // the flat of the foot, then the skin that comes off the floor
    case SFX_SHOE: { float e = dinTo == DIN_ROOM ? .5f : .10f; p *= 1 + .06f * rnd(); play(I_TICK, 1200, .26f * g, pan, .05f, 0, 0, e); play(I_DRUM, 190 * p, .12f * g, pan, .07f, .6f, 0, e); if (Voice* v = play(I_NOISE, 2100 * p, .07f * g, pan, .06f, .5f, 0, e)) v->t = -.075f; break; }   // the heel, then the sole
    case SFX_JOINT: play(I_DRUM, 128 * p, .10f * g, pan, .07f, .9f, 0, .06f); if (Voice* v = play(I_DRUM, 150 * p, .07f * g, pan, .06f, .9f, 0, .06f)) v->t = -.07f; break;   // the small wheels, then the big ones
    case SFX_TEAR: for (int k = 0; k < 26; k++) if (Voice* v = play(I_TICK, 1000, (.10f + .10f * std::fabs(rnd())) * g, pan + .15f * rnd(), .05f, 0, 0, .3f)) v->t = -(.018f * k + .007f * rnd()) * p; play(I_NOISE, 2600, .30f * g, pan, .55f * p, 1.7f, .7f, .3f); break; }   // thread after thread, and nothing musical
}
}  // namespace st
