// dread.cpp — what the night keeps to itself. She walks in a small pool of light; beyond it there are only outlines.
// Black branches hang between the viewer and the road; now and then something looks at her from between the trees, and
// it is gone when she comes near. Only the picture and the sound: nothing here is known to the World (sim.cpp), and in
// a fight the light widens, the branches draw back and nobody watches, so that every blow can be read.
#include <algorithm>
#include <cmath>
#include <cstring>
#include "director.h"
#include "sprite_index.h"
#include "waits.h"
#include "../stage/build.h"
using namespace st;
namespace sol {
namespace {
const float DT = 1.f / HZ, SNOW_STOPS = 1.2f;      // the snow slows down and stops (`snowfall 0`): how much of its speed in a second
const float WALK_POOL = 4.4f, FIGHT_POOL = 6.6f, WALK_DARK = .97f, FIGHT_DARK = .86f, TALK_DARK = .92f;   // how far her light goes; how black it is beyond
const float MOON_LEFT = .34f, SKY_LEFT = .42f, LAMP_LEFT = .62f, HER_LIGHT = .95f, HER_REACH = 6.5f;                 // what is left of the moon, of the sky and of the lamps when the night is at its blackest; her own light
const float EASE = .025f, BRIGHT_LO = .16f, BRIGHT_HI = .30f;                                            // a place under a bright sky keeps its light
const float BOUGH_CELL = 4.6f, BOUGH_SHARE = .46f, BOUGH_LOW = 3.9f, BOUGH_TALL = 1.7f, BOUGH_LIFT = 5.5f, BOUGH_REACH = 13; const int BOUGHS = 4;   // the branches overhead
const float EYES_CELL = 4.2f, EYES_SHARE = .34f, EYES_NEAR = 6.6f, EYES_FAR = 17, EYES_GAP = .115f, STARE_AFTER = 4;   // whoever watches; when she stands still, more of them do
const float LAMPS_OUT = 1.4f, LAMPS_ON = .6f;                                                             // how fast every lamp goes out, and is lit again (`lamps` in the story)
const float SIGHT_LEFT = .45f;                                                                           // the Sight sees through the dark too
const float DOUBLE_NEAR = 6.8f, DOUBLE_LO = 10, DOUBLE_HI = 17, DOUBLE_REST = 42, DOUBLE_FIRST = 9, DOUSE = 1.5f, RELIGHT = 1.8f, DOUBLE_LAMP = 1.9f;                    // the one who looks like her, under a lamp, and the lamp that goes out
const float STEP_LATE = .42f, STEP_WALKED = 3.2f, STEP_REST = 11;                                        // her steps, and one too many
float h2(int a, int b) { uint32_t h = (uint32_t)a * 374761393u + (uint32_t)b * 668265263u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xffff) / 65535.f; }
float sm(float x) { x = clamp(x, 0, 1); return x * x * (3 - 2 * x); }
int boughMesh[BOUGHS] = {-1, -1, -1, -1};
void bough(Builder& b, V3 a, V3 d, float L, float r, int dep, int s) {
    V3 e = a + d * L; b.tube(a, e, r, r * .6f, 5, {V3{.02f, .02f, .03f}, M_WOOD, 0, .10f, 0}, false); if (!dep) return;
    for (int k = 0; k < 3; k++) { float t = .45f + .55f * h2(s, k + 3); V3 q = norm(d + V3{h2(s, k + 7) * 1.5f - .75f, h2(s, k + 11) * .7f - .52f, h2(s, k + 17) * 1.5f - .75f}); bough(b, a + d * (L * t), q, L * (.48f + .24f * h2(s, k + 23)), r * .55f, dep - 1, s * 5 + k + 1); } }
}  // namespace

bool Director::woods() const { return !set.look.real && (place.empty() ? setId == SET_ROAD : theme == "field" || theme == "camp" || theme == "hamlet" || theme == "glade" || theme == "well" || theme == "wool"); }

void Director::dreadTick() {
    const Frame& L = set.look; const bool fight = w.chase || waitFor == W_FIGHT || waitFor == W_SLIP || waitFor == W_STRUCK || waitFor == W_FINALE, talk = bars > .4f; const float open = real() || L.real || atNine() ? 0 : 1 - sm((std::max(L.ambUp.x, L.ambUp.y) - BRIGHT_LO) / (BRIGHT_HI - BRIGHT_LO));
    auto to = [&](float& v, float t) { v += (t - v) * EASE; };
    to(dreadK, (1 - (1 - SIGHT_LEFT) * sightK) * (mode == M_CREDITS ? 0 : open * (mode == M_TITLE ? .5f : fight ? FIGHT_DARK : talk ? TALK_DARK : WALK_DARK))); bool sleeper = false; for (const Enemy& e : w.e) sleeper |= e.on && e.kind == K_BEAR && e.st == E_IDLE; sleeper |= w.nTraps > 0; /* a trap must be seen */ to(pool, fight || sleeper || mode == M_TITLE ? FIGHT_POOL : WALK_POOL); lampsK += clamp(lampsTo - lampsK, -DT * LAMPS_OUT, DT * LAMPS_ON); snowK += clamp(snowTo - snowK, -DT * SNOW_STOPS, DT * SNOW_STOPS); snowLate += DT * (1 - snowK); to(boughK, fight || talk || mode != M_PLAY ? 0.f : 1.f);
    const bool alone = mode == M_PLAY && !fight && !talk && w.ally && dreadK > .5f; to(watchK, alone ? 1.f : 0.f); synthDread(mode == M_PLAY && !show.on ? dreadK * (fight ? .35f : 1) : 0);
    const bool fresh = w.canStrike != could[0] || w.canBomb != could[1] || w.canDash != could[2] || w.p.hp != hadHp; could[0] = w.canStrike; could[1] = w.canBomb; could[2] = w.canDash; hadHp = w.p.hp; if (fight || fresh || mend.on || knotNear(KNOT_SEEN) || w.nTraps || game.kind != G_NONE) hudAt = now; hudK += clamp((now - hudAt < 5 ? 1.f : 0.f) - hudK, -DT * 1.2f, DT * 4);   // what is of no use is not shown
    // a step too many
    walkedT = std::hypot(w.p.vx, w.p.vz) * HZ > .7f ? walkedT + DT : stillT > STEP_LATE + .1f ? 0 : walkedT;
    if (alone && walkedT > STEP_WALKED && stillT > STEP_LATE && now - echoAt > STEP_REST) { echoAt = now; const float side = h2((int)now, 5) < .5f ? -.55f : .55f; synthSfx(SFX_STEP, .75f, side, .62f); }
    // the one under the lamp
    if (twin.on) { const float d = std::hypot(twin.p.x - w.p.x, twin.p.z - w.p.z); if (!alone || d < DOUBLE_NEAR || d > DOUBLE_HI + 6) { if (alone && d < DOUBLE_NEAR) { twin.out = now; synthSfx(SFX_DOUSE, .8f, clamp((twin.p.x - w.p.x) / 7, -1, 1)); } twin.on = false; twin.next = now + DOUBLE_REST; } }
    else if (alone && now > twin.next && now - placeAt > DOUBLE_FIRST && stillT < 1) { const V3 fw{-std::sin(camYaw), 0, -std::cos(camYaw)}; for (size_t i = 0; i < set.lights.size(); i++) { const Light& l = set.lights[i]; const float dx = l.pos.x - w.p.x, dz = l.pos.z - w.p.z, d = std::hypot(dx, dz); if (l.pos.y > 4 || l.radius < 4 || d < DOUBLE_LO || d > DOUBLE_HI || dx * fw.x + dz * fw.z < d * .72f) continue;
            twin.on = true; twin.lamp = (int)i; const float in = l.pos.x > w.p.x ? -1.f : 1.f; twin.p = {l.pos.x + in * .75f, 0, l.pos.z - .15f}; if (bot) tells("TWIN ch=%d %s t=%.1f at %.1f %.1f, she is at %.1f %.1f\n", chapter, place.c_str(), now, twin.p.x, twin.p.z, w.p.x, w.p.z); break; } }
}

void Director::dreadLook(Frame& f) {
    f.snowLate = snowLate; if (f.real || dreadK < .004f) return; const float t = (float)now; const V3 her{f.focus.x, 0, f.focus.z};
    f.lit = lampsK; f.dread = dreadK; f.pool = pool * (1 + .05f * std::sin(t * .7f) + .03f * std::sin(t * 1.9f)); auto left = [&](V3& c, float k) { c = c * (1 - (1 - k) * dreadK); }; left(f.moonCol, MOON_LEFT); left(f.ambUp, SKY_LEFT); left(f.ambDown, SKY_LEFT); left(f.fogCol, .30f); left(f.skyHor, .30f); left(f.skyTop, .40f);
    for (size_t i = 0; i < f.lights.size(); i++) { Light& l = f.lights[i]; if (i < set.lights.size()) { const float bad = h2((int)i, 71) < .4f ? .35f + .65f * sm(std::sin(t * 1.3f + i * 5) * 2 + std::sin(t * 7.1f + i) + 1.4f) : 1; l.col = l.col * lampsK; left(l.col, twin.on && (int)i == twin.lamp ? DOUBLE_LAMP : LAMP_LEFT * bad); } }   // some of the lamps are not well
    f.lights.push_back({{her.x, 1.7f, her.z}, V3{.86f, .84f, .80f} * (HER_LIGHT * dreadK), HER_REACH, .02f, false}); f.post.vignette = 1 + .15f * dreadK + .06f * std::sin(t * .9f) * dreadK; f.post.grain *= 1 + .5f * dreadK;
    const float lit = (float)(now - twin.out); if (twin.lamp >= 0 && twin.lamp < (int)set.lights.size() && lit < DOUSE + RELIGHT) for (Light& l : f.lights) if (std::hypot(l.pos.x - set.lights[twin.lamp].pos.x, l.pos.z - set.lights[twin.lamp].pos.z) < 1.2f) l.col = l.col * sm((lit - DOUSE) / RELIGHT);
    if (twin.on) { Sprite s; const int worn = robe(w.p, P_FREE); s.sheet = worn; s.pos = twin.p; s.yaw = std::atan2(her.x - twin.p.x, her.z - twin.p.z); s.glow = 0; s.tint = {.012f, .012f, .02f, 1}; s.live = 0; const SheetDef& d = SHEETS[worn]; for (int i = 0; i < d.nclips; i++) if (!strcmp(d.clips[i].name, "idle")) s.anim = {(float)d.clips[i].first, 1, 1, 0}; f.sprites.push_back(s); }
    if (!woods()) return;
    // the branches: they stay where they are in the world, so they slide over the picture as she walks
    if (boughMesh[0] < 0) for (int k = 0; k < BOUGHS; k++) { Builder b; bough(b, {0, 0, 0}, norm(V3{k & 1 ? 1.f : -1.f, -.16f, .12f * k - .2f}), 1.75f, .085f, 3, k * 31 + 5); bough(b, {k & 1 ? -.3f : .3f, .15f, .3f}, norm(V3{k & 1 ? .8f : -.8f, -.42f, -.4f}), 1.3f, .06f, 3, k * 57 + 9); boughMesh[k] = gfxMesh(b.v, b.i); }
    const V3 mid = f.eye + (f.at - f.eye) * .32f; const int cx = (int)std::floor(mid.x / BOUGH_CELL), cz = (int)std::floor(mid.z / BOUGH_CELL), R = (int)std::ceil(BOUGH_REACH / BOUGH_CELL);
    for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) { const int X = cx + i, Z = cz + j; if (h2(X, Z) > BOUGH_SHARE) continue; const float x = (X + h2(X, Z + 91)) * BOUGH_CELL, z = (Z + h2(X + 57, Z)) * BOUGH_CELL, y = BOUGH_LOW + BOUGH_TALL * h2(X + 13, Z + 7) + (1 - boughK) * BOUGH_LIFT; const int k = (int)(h2(X + 3, Z + 29) * BOUGHS * .999f); f.draws.push_back({boughMesh[k], translate({x, y, z}) * rotY(h2(X + 5, Z + 5) * 6.28f + .03f * std::sin(t * .5f + X)) * rotZ(.04f * std::sin(t * .8f + Z)), {0, 0, .002f, 1}}); }
    // the eyes: never on the road, never close, and they shut when she comes
    if (watchK < .02f) return; const V3 right{std::cos(f.camYaw), 0, -std::sin(f.camYaw)}, up = cross(right, norm(f.at - f.eye)); const int ex = (int)std::floor(her.x / EYES_CELL), ez = (int)std::floor(her.z / EYES_CELL); const float stare = sm((stillT - STARE_AFTER) / 5);
    for (int j = -4; j <= 4; j++) for (int i = -4; i <= 4; i++) { const int X = ex + i, Z = ez + j; const float who = h2(X + 211, Z + 17); if (who > EYES_SHARE * (.55f + 1.3f * stare)) continue; const float x = (X + .2f + .6f * h2(X, Z + 5)) * EYES_CELL, z = (Z + .2f + .6f * h2(X + 9, Z)) * EYES_CELL, d = std::hypot(x - her.x, z - her.z); if (d > EYES_FAR || d < EYES_NEAR || !hidden(x, z)) continue;
        const float T = t * (.6f + .5f * who) + who * 90, blink = 1 - sm(1 - std::fabs(std::fmod(T, 5.3f) - .16f) / .16f), awake = std::max(stare, sm((std::sin(t * .17f + who * 400) + .35f) * 2.5f)); const float o = watchK * blink * awake * sm((d - EYES_NEAR) / 1.2f) * sm((EYES_FAR - d) / 3); if (o < .02f) continue;
        const float y = ground(x, z) + .55f + 1.25f * h2(X + 31, Z + 3), gap = EYES_GAP * (.8f + .7f * h2(X + 1, Z + 77)), tilt = .030f * (h2(X, Z + 40) - .3f); for (int q = -1; q <= 1; q += 2) { Fx e; e.c = V3{x, y, z} + right * (q * gap) + up * (q * tilt); e.u = right * .070f; e.v = up * (.052f * o); e.kind = FX_GLOW; e.col = V4{1.9f, 2.1f, 1.7f, 0} * o; f.fx.push_back(e); } }
}
// Is this off the ground she can walk on? And how high is the bank there?
bool Director::hidden(float x, float z) const { if (!set.lanes.empty()) { return laneDist(set.lanes.data(), (int)set.lanes.size(), x, z) > 1.4f; } if (set.round > 0) return std::hypot(x, z) > set.round + 1.4f; return x < set.x0 - 1.2f || x > set.x1 + 1.2f || z < set.z0 - 1.2f || z > set.z1 + 1.2f; }
float Director::ground(float x, float) const { const float d = std::fabs(x) - 6.6f; return setId == SET_ROAD && place.empty() && d > 0 ? std::min(1.f, d / 7) * 1.6f : .1f; }
}  // namespace sol
