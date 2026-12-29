// kings.cpp — the long gallery (chapter 12, before the King; the user's idea: "un couloir avec des portraits sur le mur, et chacun fait sortir
// des rois déchus qui combattent et parlent. Tous différents. Des reines aussi"). They stand in their frames; whoever comes near is taken for
// somebody who wants the crown, and they step out. Beaten, they go back and say how they lost it. How they fight is in sim.cpp (`royal`);
// here is what it looks like. None of them may look like Donovan. The place itself: theme `kings` (regions.cpp), `place longgallery` (story.txt).
#include <cmath>
#include "director.h"
#include "regions.h"
using namespace st;
namespace sol {
namespace {
const float SPINS = 9, COWERS = 3.2f, DISH_Y = .82f, DISH_TURNS = 7, CROWN_SPIN = 14, CROWN_BIG = .30f;   // pictures a second; nearer than that he hides his face; the plates; the crown
const V4 PLATE{1.5f, 1.35f, 1.1f, .5f}, FLIES{1.9f, 1.3f, .45f, .5f};
}  // namespace

void royalClip(const Enemy& e, float t, float her, Sprite& s, const char*& c, float& fps, float& age) {
    const float q = t / 60.f, L = (float)phaseLen(e); s.pos.y += royalHeight(e, t);
    switch (e.kind) {
    case K_GLUT: if (e.atk) { if (e.st == E_WIND) { c = "rear"; fps = -1; age = t < L * .35f ? .5f : 1.5f; } else if (e.st == E_STRIKE) { c = "flop"; fps = 1; } else if (e.st == E_RECOVER) { c = "stuck"; fps = 6; age = q; } } break;
    case K_WALTZ: if (e.st == E_WIND && e.x0) { c = "spin"; fps = SPINS; age = q; } else if (e.st == E_RECOVER) { c = "curtsy"; fps = 1; } break;
    case K_COWARD: if (e.st == E_RECOVER && e.atk) { c = "trip"; fps = 1; } else if ((e.st == E_MOVE && her < COWERS && t < 14) || e.st == E_ENTER) { c = "cower"; fps = 8; } break;
    case K_SPOUSE: case K_CONSORT: if (e.st == E_ENTER) { c = "shout"; fps = 5; } break;
    case K_IRON: if (e.st == E_STUN) { c = "kneel"; fps = 1; } else if (e.atk) { if (e.st == E_WIND && t > L * .35f) { c = "leap"; fps = 1; } else if (e.st == E_STRIKE) { c = "land"; fps = 1; } else if (e.st == E_RECOVER) { c = "kneel"; fps = 1; } } break;
    default: break; } }

void Director::royalShots(Frame& f) const {
    for (const Shot& s : B.s) if (s.on && (s.kind == 5 || s.kind == 6)) { const bool dish = s.kind == 5; const float yaw = (float)now * (dish ? DISH_TURNS : CROWN_SPIN), way = std::atan2(s.vx, s.vz), v = std::hypot(s.vx, s.vz); const V3 p{s.x, DISH_Y, s.z};
        f.draws.push_back({thingMesh(dish ? TM_DISH : TM_CROWN), translate(p) * rotY(yaw) * rotX(dish ? .16f : .5f) * scale(dish ? V3{1, 1, 1} : V3{CROWN_BIG, CROWN_BIG, CROWN_BIG}), {1, 1, 1, dish ? .10f : .25f}});
        Fx e; e.c = {s.x + s.vx * 14, .04f, s.z + s.vz * 14}; e.u = V3{std::cos(way), 0, -std::sin(way)} * .06f; e.v = V3{std::sin(way), 0, std::cos(way)} * (v * 14); e.kind = FX_THREAD; e.col = {1.2f, .6f, .2f, 0}; e.par = {6, 0, 0, 0}; f.fx.push_back(e);
        Fx g; g.c = p; g.u = V3{std::cos(f.camYaw), 0, -std::sin(f.camYaw)} * .55f; g.v = {0, .55f, 0}; g.kind = FX_GLOW; g.col = (dish ? PLATE : FLIES) * .35f; f.fx.push_back(g); } }
}  // namespace sol
