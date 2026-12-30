// voice.cpp — the people of the White City say the first words of their lines aloud (the user: "ajouter des voix, mais pas pour tout parler. Du genre, juste
// quelques mots… seulement pour tous les NPCs, pas Deborah et Clarisse", in both languages); what follows is only read.
//
// art/solstice/vo_<language>_<hash of the whole line>.mp3, made by tools/voices (`make voices`): a line that is changed loses its voice until they are made
// again, and is then simply silent. The embroidered world has no voices, and nobody there speaks aloud, but for ONE: the kind man (HIM), from the first word
// he says on the lake, before the White City, and his lines are said whole (the user's idea). He is not from there. Clare and Desiris stay silent.
#include <cmath>
#include <cstdio>
#include "../stage/synth.h"
#include "director.h"
using namespace st;
namespace sol {
static const char HIM[] = "doctor";
void Director::voice(const Cmd& c) {
    synthHush(); heard = false; if (c.a.empty() || (!real() && c.a[0] != HIM)) return; const std::string& said = french ? c.fr : c.en; uint32_t h = 2166136261u; for (unsigned char b : said) h = (h ^ b) * 16777619u;
    char path[64]; std::snprintf(path, sizeof path, "art/solstice/vo_%s_%08x.mp3", french ? "fr" : "en", h); V3 p{w.p.x, 0, w.p.z}; float pan = 0, gain = 1; if (speaker(c.a[0], p)) { const float dx = p.x - w.p.x, dz = p.z - w.p.z, s = dx * std::cos(camYaw) - dz * std::sin(camYaw); pan = std::max(-.45f, std::min(.45f, s * .10f)); gain = 1 / (1 + .012f * (dx * dx + dz * dz)); }
    aloud = synthVoice(path, gain, pan); aloudAt = now; if (aloud && bot) printf("VOICE %s %08x\n", c.a[0].c_str(), h); }
// THE LIPS FOLLOW THE VOICE (the user: "quand Dr. Mad parle, on devrais syncer la voix"), his and everybody's who is heard; what is only read moves no lips then.
bool Director::mouthNow(float& open, float& wide) const { open = wide = 0; if (!aloud) return false; const float s = synthSaid(); synthLips(s < 0 ? (float)(now - aloudAt) : s, open, wide); return true; }
}  // namespace sol
