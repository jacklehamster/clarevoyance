// demo.cpp — the free demo: the same program, whose story file is shorter and begins with `demo` (scripts/make_demo.py cuts it out of the whole
// one). This is what is seen at its end, instead of the credits: where Clare is going, and that it goes on. Nobody is told who waits for her at the
// palace: she still believes that she is going to save the King.
#include "director.h"
namespace sol {
using namespace st;
namespace {
const float LINE_FIRST = .8f, LINE_NEXT = 1.5f, LINE_FADE = .9f;   // seconds: one line after the other
struct Said { const char *en, *fr; };
const Said AHEAD[] = {{"Mochi is home. Clare still has a long way to go.", "Mochi est rentré chez lui. Clare, elle, a encore de la route."},
    {"At the gates of the city, a champion nobody has ever touched.", "Aux portes de la ville, une championne que personne n'a jamais touchée."},
    {"By a lake, a witch with nothing left to lose.", "Au bord d'un lac, une sorcière qui n'a plus rien à perdre."},
    {"And at the palace, a King to be saved.", "Et au palais, un Roi qu'il faut sauver."}};
const Said TOGETHER = {"Mochi is coming along. They still have a long way to go.", "Mochi vient avec elle. Ils ont encore de la route."};   // she never hurt him (catpeace.cpp)
const V4 GOLDT{.93f, .72f, .38f, 1}, PALE{.95f, .94f, .90f, 1}, DIM{.62f, .68f, .82f, 1};
V4 A(V4 c, float a) { c.w *= clamp(a, 0, 1); return c; }
}  // namespace
int Director::lastChapter() const { int n = 0; for (size_t i = 0; i < storyEnd; i++) if (cmds[i].op == "chapter") n = std::max(n, atoi(cmds[i].a[0].c_str())); return n; }
void Director::demoUi(Frame& f, float u, float out) {
    auto at = [&](int i) { return clamp((u - LINE_FIRST - i * LINE_NEXT) / LINE_FADE, 0, 1) * out; }; const int n = sizeof AHEAD / sizeof *AHEAD;
    for (int i = 0; i < n; i++) { const Said& q = i || !var("catgoes") ? AHEAD[i] : TOGETHER; text(f, 1, 30, 640, 190 + i * 58.f, tr(q.en, q.fr), A(PALE, at(i)), 1); }
    f.ui.push_back({520, 432, 240, 3, 0, 0, 1, 1, A(GOLDT, at(n)), 3, 0});
    text(f, 2, 30, 640, 492, tr("THE STORY CONTINUES IN THE FULL GAME", "LA SUITE DANS LE JEU COMPLET"), A(GOLDT, at(n)), 1);
    text(f, 0, 21, 640, 540, tr("Thank you for playing the demo.", "Merci d'avoir joué à la démo."), A(DIM, at(n)), 1); }
}  // namespace sol
