// knights.h — "Knights from another galaxy" by Jack Le Hamster, written down from
// the recording and given to the instruments of synth.cpp. The notes are the
// song's; who plays them depends on the place.
//
// 3/4, six eighths a bar. A character is a white key, counted from C2:
//   0 C2 .. 6 B2   7 C3 .. d B3   e C4 .. k B4   l C5      '.' nothing new
#pragma once
namespace st {
const int KNIGHTS_STEPS = 6;                  // eighths in a bar
struct Phrase { char name; int bars; const char *mel, *under, *low, *low2; };
const Phrase KNIGHTS[] = {
    {'A', 8, "gegegi|dbdbgh|ecgcfe|dbdbgh|ececfg|bdedfh|ge.efe|fb.b.h",         // the arpeggio that opens it
             "......|......|......|......|......|......|......|......",
             "5..5..|4..4..|3..3..|4..4..|3..3..|4..4..|7..7..|4..4..", "7.....|9.....|5.....|6.....|5.....|6.....|9.....|6....."},
    {'B', 4, "g.g.hg|f.fghi|j.e.ef|g.hgf.",                                     // the theme
             ".e.e..|.d.b..|.c.c..|....bb", "7...7.|6.....|5...7.|9...4.", "9.....|b.....|9.....|b...8."},
    {'C', 4, "h..egf|ec.c.j|gc.j.e|fde.fg",                                     // its answer
             "......|......|......|......", "a.....|5.....|9.....|8.....", "7..7..|7..7..|7..7..|6..6.."},
    {'E', 4, "g.....|f.....|...f..|...d..",                                     // it breathes
             "......|......|......|......", "7.....|8.....|6.....|4.....", "9.....|b.....|b.....|b....."}};
// Who plays. An instrument is a name of synth.cpp's Inst; gains are for one note.
enum Player { PL_NONE, PL_STRING, PL_BELL, PL_CHOIR, PL_VIOLIN };
struct Band { const char* form; float bpm, swing; int key; Player lead, twin; float leadG, twinG, padG, bassG, drumG; const char *skin, *tick; bool mirror; };
const Band BANDS[] = {
    // form          bpm swing key lead       twin       gains: lead twin  pad   bass  drum   x deep  o high   ticks       each bar answers from the other side
    {"AABBCCBBE",     92, .05f,  0, PL_STRING, PL_BELL,   .342f, .057f, .038f, .000f, .000f, "......",        "......",       false},   // the title: slow, almost a lullaby
    {"BBCCBBAAE",    163, 0,     0, PL_STRING, PL_VIOLIN, .336f, .109f, .025f, .031f, .173f, "x...o.x.o.oo", "h.h.hhh.h.hh", false},   // Hiri: a procession in a hurry
    {"AABBCCBB",     168, 0,     2, PL_STRING, PL_BELL,   .361f, .090f, .033f, .025f, .146f, "x.....x...o.", "h.hhh.h.hhhh", false},   // Spirolo: bells, on ice
    {"BBAACCBBE",    150, .10f,  5, PL_STRING, PL_BELL,   .418f, .067f, .024f, .029f, .178f, "x.o.o.x.o.o.", "..h.h...h.h.", true},    // the twins: a toy waltz, left, right
    {"AACCBBE",      144, 0,    -3, PL_STRING, PL_VIOLIN, .327f, .112f, .039f, .031f, .177f, "x..o..x..oo.", "h.....h.....", false},   // Amblico: darker, with a limp
    {"BBCCBBAABBCC", 172, 0,     0, PL_STRING, PL_VIOLIN, .296f, .118f, .026f, .031f, .194f, "x.x.o.x.xoxo", "hhhhhhhhhhhh", false},   // the King: everyone
    {"EBBCCBBE",      84, .04f,  0, PL_STRING, PL_CHOIR,  .340f, .060f, .045f, .020f, .000f, "......",       "......",       false}};  // the credits
const int BAND_COUNT = sizeof BANDS / sizeof *BANDS;
}  // namespace st
