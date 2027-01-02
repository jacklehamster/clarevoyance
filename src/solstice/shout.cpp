// shout.cpp — whoever has been thrown to the ground and has no great technique (the Captain): their face comes in, large, they say one thing, and the fight goes on (the user's idea).
// The world waits meanwhile (hitstop), so that nothing happens behind the face.  barkfell NAME [expression] WHO : TEXT   several: in turn
#include "director.h"
#include "face_index.h"
#include "../stage/synth.h"
#include <algorithm>
#include <cmath>
#include <cstring>
using namespace st;
namespace sol {
const float YELL_T = 1.35f, YELL_IN = .16f, YELL_OUT = .20f, YELL_SCALE = 1.02f, YELL_X = 40, CAT_SCALE = .62f, CAT_TALKS = 2.2f; const int YELL_STOPS = 72;   // seconds on the screen, to come in, to go; how large, how far from the edge; ticks during which the world waits
static const float FACE_MEDAL = 78, FACE_MIDDLE = 108;   // as in director.cpp

bool Director::shouts() {   // true once, for each fall
    if (fells.empty() || yelled) return false; const Cmd& c = cmds[fells[fellsUsed++ % fells.size()]]; if (kindNamed(c.a[0]) != w.e[w.fellE].kind) return false; const std::string& who = c.a[0]; int id = -1; for (int i = 0; i < FACE_COUNT; i++) if (who == FACES[i].name) id = i; if (id < 0) return false;
    yell = Bust(); yell.id = id; yell.tex = gfxFace(who.c_str()); yell.back = gfxFace((who + "_b").c_str()); yell.map = gfxFace((who + "_h").c_str()); for (int i = 0; i < FACES[id].n; i++) if (c.face == FACES[id].expr[i]) yell.expr = i;
    yelled = true; yellAt = now; hitstop = YELL_STOPS; bark(c); synthSfx(SFX_SLAM, .7f, .4f, 1.3f); synthSfx(SFX_SWING, 1, .4f, .7f); shake = std::max(shake, .6f); return true; }

void Director::shoutUi(Frame& f) {
    const float t = (float)(now - yellAt), his = advice.on && advice.cat ? 1 : 0, YELL_T = his > 0 ? t + std::max(.01f, advice.left) : sol::YELL_T; if (yell.id < 0 || yell.tex < 0 || t < 0 || t > YELL_T) return; const float in = smooth(clamp(t / YELL_IN, 0, 1)) * smooth(clamp((YELL_T - t) / YELL_OUT, 0, 1)), ha = his > 0 && t > CAT_TALKS ? 0 : std::fabs(std::sin(t * (his > 0 ? 7 : 11))); const FaceDef& F = FACES[yell.id]; Portrait P; P.sheet = yell.tex; P.back = yell.back; P.map = yell.map; P.w = (float)F.w; P.h = (float)F.h; P.scale = his > 0 ? CAT_SCALE : YELL_SCALE * (1 + .02f * ha);
    P.x = 1280 - (FACE_W * P.scale + YELL_X) * in; P.y = 720 - FACE_H * P.scale + 40; const int n = yell.expr * 3 + (ha > .5f); auto cut = [&](float* o) { o[0] = (float)(FACE_W + (n % F.cols) * (FACE_PW + 2) + 1); o[1] = (float)((n / F.cols) * (FACE_PH + 2) + 1); }; cut(P.now); cut(P.was); P.mix = 1; P.patch[0] = FACE_PX; P.patch[1] = (float)F.py; P.patch[2] = FACE_PW; P.patch[3] = FACE_PH;
    P.medal = F.py + FACE_MEDAL; P.face = F.py + FACE_MIDDLE; P.sewn = 1; P.lit = 1; P.talk = ha; P.wind = 1.8f; P.breath = 1.6f; P.motes = 0; f.ui.push_back({0, 0, 0, 0, 0, 0, 0, 0, {0, 0, 0, 0}, 7, (float)f.portraits.size()}); f.portraits.push_back(P); }
}  // namespace sol
