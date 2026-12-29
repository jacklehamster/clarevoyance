// bones.cpp — the old guards that the King wakes when Desiris comes to help Clare (chapter 12; all the user's idea): one skeleton if one has
// never lost to him, then more after every defeat. A few of them fight, one has lost his way, two quarrel; beyond ten, the others play dice,
// court each other, sleep, or play the harp. What they do is in sim.cpp (`wake`, `bone`); here is what it looks and sounds like.
#include <cmath>
#include "director.h"
namespace sol {
using namespace st;
namespace {
const float TILE_FALLS = 3.5f, HARP_BEAT = .27f, HEART_EVERY = 1.3f, DICE_BEAT = 3.2f;   // pictures of the fall, played backwards as he rises; seconds
const int TUNE[] = {0, 4, 7, 12, 7, 4, 2, 5, 9, 14, 9, 5, -1, 4, 7, 11, 7, 4, 0, 4, 7, 13, -99, -99};   // semitones; the last note is wrong every time
}  // namespace
void boneClip(const Enemy& e, double now, const char*& c, float& fps, float& age) {
    const BoneRole r = boneRole(e.nth); if (e.st == E_ENTER) { c = "die"; fps = -1; age = std::max(0.f, TILE_FALLS * (1 - e.t / 40.f)); return; }
    if (e.st != E_IDLE || e.var) return; const float t = (float)now + e.nth * .37f; age = t;
    switch (r) {
    case B_DICE: { const float u = std::fmod((float)now + (e.nth & 1) * DICE_BEAT * .5f, DICE_BEAT); c = "dice"; fps = -1; age = u < 1.1f ? .5f : u < 2.0f ? 1.5f : 2.5f; break; }   // each in his turn; and the one who has thrown is delighted
    case B_HARP: { const int k = (int)(now / HARP_BEAT); c = "harp"; fps = -1; age = (float)(k * 7 % 3) + .5f; break; }
    case B_COURT: c = "court"; fps = .9f; break;
    case B_COY: c = "coy"; fps = 1.1f; break;
    case B_SLEEP: c = "sleep"; fps = .8f; break;
    default: break; } }

void Director::bonesHeard(Frame&) {
    if (!w.bones || w.truce) return; const float beat = (float)std::floor(now / HARP_BEAT); const bool strikes = beat != harpAt; harpAt = beat;
    for (const Enemy& e : w.e) if (e.on && e.kind == K_BONE && e.st == E_IDLE && !e.var) { const BoneRole r = boneRole(e.nth); const float far = std::hypot(e.x - w.p.x, e.z - w.p.z), g = clamp(1.25f - far / 13, .12f, 1), pan = clamp((e.x - w.p.x) / 9, -.8f, .8f);
        if (r == B_HARP && strikes) { const int n = TUNE[(int)std::fmod(beat, (float)(sizeof TUNE / sizeof *TUNE))]; if (n > -50) synthSfx(SFX_HARP, g, pan, std::pow(2.f, n / 12.f)); }
        if (r == B_COURT && strikes && (int)beat % (int)(HEART_EVERY / HARP_BEAT) == 0) burst({e.x + std::sin(e.yaw) * .5f, 1.5f, e.z + std::cos(e.yaw) * .5f}, 2, {1.7f, .5f, .8f, 0}, .35f, 0, 1.1f); } }
}  // namespace sol
