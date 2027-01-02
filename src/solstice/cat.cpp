// cat.cpp — MOCHI, WHEN HE GOES WITH HER (the user's secret). Whoever made peace with him in chapter 3 (catpeace.cpp) has him at her side for the rest of the game.
// He walks beside her wherever one walks about; in a fight he sits down where he is and looks on, in a duel too, near the edge (catsees.cpp), and in the scenes
// (the user: "même dans les cutscenes, le chat est là"). He is not there in the modern world nor in the lab (he has no idea what happened in there), when Clare is
// nine, in the room of the Haberdasher, nor when Clare herself is out of the picture.
#include "director.h"
#include "sprite_index.h"
#include "waits.h"
#include <cmath>
#include <cstdio>
namespace sol {
using namespace st;
namespace {
const char* NAME = "mochi";
const int   LAB = 8, FULL = 10;                // what happens there he never knew; the sheets that may be there at once (gfx.cpp): he never takes the last place of somebody who is needed
const int   HE_GOES = 5;                       // the first chapter in which he need not be there, and is
const float SIDE = .85f, BACK = .75f, SLACK = .9f, PACE = 5.6f, LOST = 13, BIG = 1.1f, COMES = 1.6f;   // metres to her side and behind her; how far she may go before he gets up; his speed; farther than this he is simply there again; his size; how fast he appears
}
bool Director::catStill() const { if (!var("still")) return false; for (const Enemy& e : w.e) if (e.on && e.kind == K_MAN) return true; return false; }   // SOL_VARS="still=1;": the bot makes peace

void Director::catTick() {
    if (waitFor == W_FIGHT) {
        bool his = false; for (const Enemy& e : w.e) his |= e.on && e.kind == K_MOCHI; if (his && w.truce) { if (w.spared) vars["catfriend"] = 1; else vars.erase("catfriend"); if (bot) tells("CAT %s\n", w.spared ? "spared" : "beaten"); }
        if (his && w.calm == CALM_RAIN && !show.on && !w.grand) for (const HpBark& b : hpBarks) if (cmds[b.cmd].op == "arcanahp" && cmds[b.cmd].a[1] == NAME) { startArcana(cmds[b.cmd].a[2], b.cmd, true); break; }   // the great rain of fire, and not a spark of it on her
    }
    if (!var("catgoes") || chapter < HE_GOES || w.cat.on) return;
    const bool there = place != "between" && chapter != LAB && !real() && !set.look.real && dress != SH_KID && stance != "away" && !flight.on; Actor* c = actor(NAME);
    if (!c) { if (!there || mode != M_PLAY || (fade.w > .9f && waitFor != W_EXPLORE) || (waitFor == W_FIGHT && bossEn.empty()) || (int)gfxSheets().size() >= FULL) return; Actor t; t.name = NAME; t.sheet = SH_CAT; t.scale = BIG; t.x = t.tx = w.p.x + std::cos(camYaw) * SIDE; t.z = t.tz = w.p.z - std::sin(camYaw) * SIDE; t.yaw = w.p.yaw; t.alpha = .01f; t.sewing = COMES; t.speed = PACE; t.clipAt = now; t.shadow = 1; gfxNeedSheet(SH_CAT, "cat"); actors.push_back(t); catOwn = true; return; }
    if (!catOwn || !beside.empty()) return; c->alphaTo = there ? 1 : 0; if (catLooksOn()) { catSits(*c); catNotices(); return; } notes.seated = false; if (waitFor != W_EXPLORE && waitFor != W_REACH && waitFor != W_NEAR && waitFor != W_WALK && !w.chase) return;   // he sits, and looks on
    const float gx = w.p.x + std::cos(camYaw) * SIDE + std::sin(camYaw) * BACK, gz = w.p.z - std::sin(camYaw) * SIDE + std::cos(camYaw) * BACK, d = std::hypot(gx - c->x, gz - c->z);
    if (d > LOST) { c->x = c->tx = gx; c->z = c->tz = gz; } else if (d > SLACK) { c->tx = gx; c->tz = gz; c->speed = PACE * (w.p.has(GF_STRIDE) ? 1.35f : 1); } }
}  // namespace sol
