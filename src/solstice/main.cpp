// main.cpp — window, input and clock for Clarevoyance: Solstice.
//
// Headless test hooks (environment, or ?NAME=value on the web):
//   SOL_CHAPTER=n   start there            SOL_FR=1    in French
//   SOL_BOT=1       the bot plays (2: it only hammers the sword; 3: slow to react; 4: stands still in a fight; 5: hammers, and leaps at the last moment)      SOL_MUTE=1  silent
//   SOL_EPILOGUE=1  with SOL_SHOTS and SOL_AFTER: straight to the scene that follows the credits
//   SOL_AFTER=1     with SOL_SHOTS: go on after the credits, pressing SPACE every second (2: by the other
//                   ending, 3: straight on between the two roads; 4: nothing pressed), until the story has begun again (again=1)
//   SOL_PAUSE=s     with SOL_SHOTS: ESC after s seconds    SOL_LEAVE=1  then leave for the title (2: and ask for another chapter; 3: and go on; 4: start the chapter again)
//   SOL_QUIT=1      with SOL_SHOTS: the title offers to leave the game (SOL_PAUSE=s asks for it there; SOL_LEAVE=1 then says yes)
//   SOL_MARK="7 explore 2 0 0 0 0 0"  go on from there (bookmark.cpp; the bot prints them as it goes: MARK …)
//   SOL_PAD=name    the screen names the buttons of that pad (xbox, ps5, switch) until something else is touched; remote: the keys are those of the remote of a television, for good (Dobuki TV)
//   SOL_SEED=n      other luck, for the enemies and for the bot (scripts/balance.py)
//   SOL_ONE=1       with SOL_SHOTS: stop as soon as that chapter is over (finished=1)
//   SOL_PLACE=name  straight into a side place; with SOL_BOT the bot tries everything there (finished=1)
//   SOL_SIDE=1      the bot looks behind every gate of the main road       SOL_VARS=a=1;b=2;  what is remembered
//   SOL_LOW=1       the fights are seen from near the ground (duel.cpp)
//   SOL_HOLD="a b"  the left key that turns the camera is held from second a to second b (b < 0: the right one, to -b)
//   SOL_PRESS="a s;b b;c d"  with SOL_SHOTS: at second a the sword, at b the bomb, at c the leap; "a e": the sword key as it really is (it also says yes, talks, plays); "a n 3": walks up the picture for 3 s
//   SOL_TURN=n      every place opens with the camera turned by n eighths
//   SOL_PACE=1      with SOL_SHOTS: what is happening, for scripts/pacing.py (pace.cpp)
//   SOL_NEXT=n      with SOL_MARK and SOL_SHOTS: stop once she is n landmarks farther (finished=1)
//   SOL_EAT=1       the bot opens the bag and eats whatever can be eaten (bag.cpp)
//   SOL_KEYS=0|1    which set of keys the screen names (prompts.h)
//   SOL_LEARN=n     with SOL_BOT=4: she fights well after her next defeat, which counts as the nth (the same second, seen twice: tools/steam)
//   SOL_LIVES=n     with SOL_LEARN, and any SOL_BOT: until that defeat she never has more than n lives, so that a robot who plays well loses to one mistake;
//                   afterwards she plays as SOL_BOT=1. With SOL_SEED, one tries many takes and keeps the best (tools/steam/cast.py)
//   SOL_CLEAN=1     nothing is written over the picture: no hearts, no keys (the films of tools/steam)
//   SOL_FACES=a:x,b:y  two portraits, all the time (name:expression)
//   SOL_FPS=1       write in the corner how many pictures a second are shown, how many came late, and in how many lines they are drawn (solstice.html?SOL_FPS=1)
//   SOL_METER=1     with SOL_SHOTS: where the time of a picture goes, pass by pass, at each SOL_EVERY (scripts/speed.py)
//   SOL_SLOT=name   everything that is kept (place, chapters, journal) is kept apart under that name: to test on somebody's machine without touching their game (tools/pad)
//   SOL_TELL=1      on the web: window.solstice says twice a second where the game is (chapter, place, x, z, lives, foes, fps…), for whoever tests it from outside
//   SOL_BENCH=1     with SOL_SHOTS: print the mean cost of a picture (GPU included)
//   SOL_READ=1      the bot leaves each line on the screen for as long as somebody needs to read it: to film a scene
//   SOL_SOUND=file  with SOL_SHOTS: what would be heard, from SOL_FROM on (raw, stereo, 32 bit floats, 44100 a second), to put it under a film
//   SOL_SHOTS=dir   no window: run SOL_TIME seconds as fast as possible, writing a
//                   PNG every SOL_EVERY seconds (desktop only)
#include <SDL.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <sstream>
#include <string>
#include <vector>
#include "../engine/gl.h"
#include "director.h"
#include "steam.h"
#include "fit.h"
#include "stuck.h"
#define STB_IMAGE_IMPLEMENTATION
#include "../engine/third_party/stb_image.h"
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#else
#ifdef _WIN32
#include <direct.h>
#define chdir _chdir
extern "C" { __declspec(dllexport) unsigned long NvOptimusEnablement = 1; __declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1; }   // a laptop with two graphics cards takes the good one
#else
#include <unistd.h>
#endif
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "../engine/third_party/stb_image_write.h"
#endif
using namespace sol;
namespace {
SDL_Window* win = nullptr; SDL_GameController* pad = nullptr; Director game; Keys pressed; double acc = 0; Fit fit; float& quality = fit.quality; float slow = 0; int timed = 0; Uint64 last = 0; int fbW = 0, fbH = 0, savedChapter = -1, savedResume = -1; bool savedFr = false; int savedKeys = 0, savedLayout = 0; bool running = true;
const int HEARD_HZ = 44100;  // SR in synth.cpp
const double LATE = .025;   // a picture that took longer than this is seen as a jolt
const float MAX_LINES = 900, MIN_LINES = 480; const int PAD_MOVED = 16000;   // of 32767
const char* env(const char* n, const char* d = "") { const char* v = getenv(n); return v ? v : d; }

std::string slot;   // before the name of everything that is kept. Whoever has gone farther than the demo goes, in the whole game, keeps that apart
int  loadInt(const char* name) { const std::string full = slot + name; const char* key = full.c_str();
#ifdef __EMSCRIPTEN__
    return EM_ASM_INT({ try { return parseInt(localStorage.getItem('solstice.' + UTF8ToString($0)) || '0'); } catch (e) { return 0; } }, key);
#else
    int v = 0; char* d = SDL_GetPrefPath("Clarevoyance", "Solstice"); if (!d) return 0; if (FILE* f = fopen((std::string(d) + key).c_str(), "r")) { if (fscanf(f, "%d", &v) != 1) v = 0; fclose(f); } SDL_free(d); return v;
#endif
}
void saveInt(const char* name, int v) { const std::string full = slot + name; const char* key = full.c_str();
#ifdef __EMSCRIPTEN__
    EM_ASM({ try { localStorage.setItem('solstice.' + UTF8ToString($0), $1); } catch (e) {} }, key, v);
#else
    char* d = SDL_GetPrefPath("Clarevoyance", "Solstice"); if (!d) return; if (FILE* f = fopen((std::string(d) + key).c_str(), "w")) { fprintf(f, "%d", v); fclose(f); } SDL_free(d);
#endif
}
std::string loadStr(const char* name) { const std::string full = slot + name; const char* key = full.c_str();
#ifdef __EMSCRIPTEN__
    const int n = EM_ASM_INT({ try { return lengthBytesUTF8(localStorage.getItem('solstice.' + UTF8ToString($0)) || '') + 1; } catch (e) { return 1; } }, key); std::vector<char> b(n, 0); EM_ASM({ try { stringToUTF8(localStorage.getItem('solstice.' + UTF8ToString($0)) || '', $1, $2); } catch (e) {} }, key, b.data(), n); return b.data();
#else
    std::string s; char* d = SDL_GetPrefPath("Clarevoyance", "Solstice"); if (!d) return s; if (FILE* f = fopen((std::string(d) + key).c_str(), "r")) { char b[4096]; while (size_t n = fread(b, 1, sizeof b, f)) s.append(b, n); fclose(f); } SDL_free(d); return s;
#endif
}
void saveStr(const char* name, const std::string& v) { const std::string full = slot + name; const char* key = full.c_str();
#ifdef __EMSCRIPTEN__
    EM_ASM({ try { localStorage.setItem('solstice.' + UTF8ToString($0), UTF8ToString($1)); } catch (e) {} }, key, v.c_str());
#else
    char* d = SDL_GetPrefPath("Clarevoyance", "Solstice"); if (!d) return; if (FILE* f = fopen((std::string(d) + key).c_str(), "w")) { fputs(v.c_str(), f); fclose(f); } SDL_free(d);
#endif
}
// The small picture of where she was, kept as text beside the rest.
const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
void savePhoto(const std::vector<unsigned char>& p) { std::string s; s.reserve(p.size() / 3 * 4); for (size_t i = 0; i + 2 < p.size(); i += 3) { const unsigned v = p[i] << 16 | p[i + 1] << 8 | p[i + 2]; for (int k = 18; k >= 0; k -= 6) s += B64[v >> k & 63]; } saveStr(game.his("photo").c_str(), s); }
int loadPhoto() { const std::string s = loadStr(game.his("photo").c_str()); std::vector<unsigned char> p; for (size_t i = 0; i + 3 < s.size(); i += 4) { unsigned v = 0; for (int k = 0; k < 4; k++) { const char* at = strchr(B64, s[i + k]); v = v << 6 | (unsigned)(at ? at - B64 : 0); } for (int k = 16; k >= 0; k -= 8) p.push_back(v >> k & 255); } return p.size() == st::PHOTO_W * st::PHOTO_H * 3 ? st::gfxHang(p.data()) : -1; }
const double PHOTO_EVERY = 25, PHOTO_FIRST = 3;                     // seconds between two; after a new landmark
// Reading a picture back costs a moment: only in a pause, while she stands still, or just after she has arrived somewhere.
void pictures() {
    static bool was = false; static double at = -99, came = 0; static std::string where; const std::string b = game.bookmark(), here = b.substr(0, b.find(' ', b.find(' ', b.find(' ') + 1) + 1)); if (here != where) { where = here; came = game.now; at = -99; }
    const bool still = pressed.in.mx == 0 && pressed.in.mz == 0; if (game.poses() && ((game.paused && !was) || (!game.paused && game.now - came > PHOTO_FIRST && (at < 0 || (still && game.now - at > PHOTO_EVERY))))) { st::gfxPhoto(); at = game.now; } was = game.paused; }
void developed() { std::vector<unsigned char> p; if (st::gfxPhotoTaken(p)) { game.photo = st::gfxHang(p.data()); savePhoto(p); } }
// The journal of the fights (Director::note): the last ones, with the date, on this machine only.
void keep(const std::string& line) {
    const std::string file = (*env("SOL_SLOT") ? std::string(env("SOL_SLOT")) + "." : "") + "journal";
#ifdef __EMSCRIPTEN__
    EM_ASM({ try { var k = 'solstice.' + UTF8ToString($1); var s = localStorage.getItem(k) || ''; s += new Date().toISOString().slice(0, 19) + ' ' + UTF8ToString($0) + '|'; if (s.length > 60000) s = s.slice(s.indexOf('|', s.length - 50000) + 1); localStorage.setItem(k, s); } catch (e) {} }, line.c_str(), file.c_str());
#else
    char* d = SDL_GetPrefPath("Clarevoyance", "Solstice"); if (!d) return; if (FILE* f = fopen((std::string(d) + file).c_str(), "a")) { fprintf(f, "%lld %s\n", (long long)time(nullptr), line.c_str()); fclose(f); } SDL_free(d);
#endif
}
// The whole screen, or a window: remembered. The arrow of the mouse is of no use in the first.
void fill(bool whole) {
    SDL_SetWindowFullscreen(win, whole ? SDL_WINDOW_FULLSCREEN_DESKTOP : 0);
#ifndef __EMSCRIPTEN__
    SDL_ShowCursor(whole ? SDL_DISABLE : SDL_ENABLE); saveInt("screen", whole ? 2 : 1);
#endif
}
// A version that one installs (Steam) finds its pictures beside itself, wherever it is started from.
#ifdef SOLSTICE_SHIPPED
const bool SHIPPED = true;
#else
const bool SHIPPED = false;
#endif
void goHome() {
#ifndef __EMSCRIPTEN__
    if (FILE* f = fopen("art/solstice/font.txt", "rb")) { fclose(f); return; } char* b = SDL_GetBasePath(); if (!b) return; if (chdir(b) != 0) fprintf(stderr, "cannot go to %s\n", b); SDL_free(b);
#endif
}
// Whoever has no console must be told what is wrong.
int sorry(const char* what, bool headless) { fprintf(stderr, "%s: %s\n", what, SDL_GetError()); if (!headless) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Clarevoyance: Solstice", what, win); return 1; }
// What is printed on that key.
void learn(SDL_Scancode k, SDL_Keycode c) { if (k >= SDL_SCANCODE_A && k <= SDL_SCANCODE_Z && c >= 'a' && c <= 'z') learned((char)('A' + k - SDL_SCANCODE_A), (char)(c - 'a' + 'A')); }
#ifdef __EMSCRIPTEN__
extern "C" EMSCRIPTEN_KEEPALIVE void solPrinted(int place, int letter) { if (place >= 'A' && place <= 'Z' && letter >= 'A' && letter <= 'Z') learned((char)place, (char)letter); }   // told by the browser
#endif
void key(SDL_Scancode k) {
    switch (k) {
    case SDL_SCANCODE_X: case SDL_SCANCODE_O: KEYSET = k == SDL_SCANCODE_O; pressed.in.dash = pressed.ok = true; break;     // the leap
    case SDL_SCANCODE_Z: case SDL_SCANCODE_P: KEYSET = k == SDL_SCANCODE_P; pressed.in.bomb = true; break;                    // the bomb: two sets of keys, the last one used is the one the screen names
    case SDL_SCANCODE_SPACE: pressed.in.strike = pressed.ok = true; break;                                                       // the sword. No other key fights: the old ones (SHIFT, J, K, B) are gone, the user asked for it
    case SDL_SCANCODE_RETURN: pressed.ok = true; break;                                                                           // only says yes
    case SDL_SCANCODE_TAB: nextKeys(); game.keysAt = game.now; break;
    case SDL_SCANCODE_Q: pressed.turnL = true; break;
    case SDL_SCANCODE_E: pressed.turnR = true; break;
    case SDL_SCANCODE_LEFT: case SDL_SCANCODE_A: if (game.choosing()) pressed.turnL = true; break;
    case SDL_SCANCODE_RIGHT: case SDL_SCANCODE_D: if (game.choosing()) pressed.turnR = true; break;
    case SDL_SCANCODE_UP: case SDL_SCANCODE_W: if (game.paused) pressed.up = true; break;
    case SDL_SCANCODE_DOWN: case SDL_SCANCODE_S: if (game.paused) pressed.down = true; break;
    case SDL_SCANCODE_L: pressed.lang = true; break;
    case SDL_SCANCODE_M: st::synthMute(!st::synthMuted()); break;
    case SDL_SCANCODE_F: fill(!(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP)); break;
    case SDL_SCANCODE_ESCAPE: if (game.onTitle()) game.askToQuit(); else game.escape(); break;
    default: break; } }
// Browsers hold the sound back until the page is touched. Some take a pad's button for a touch; for the others the title asks for a click.
void letSoundOut() {
#ifdef __EMSCRIPTEN__
    EM_ASM({ var s = Module.SDL2; var c = s && s.audioContext; if (c && !document.hidden && c.state !== 'running') c.resume(); });
#endif
}
int typed() { static const int d = !strcmp(env("SOL_PAD"), "remote") ? D_REMOTE : D_KEYS; return d; }   // what it is when a key comes: a keyboard, or the remote of a television
// The last thing touched is what the screen talks about. A stick that only drifts does not count.
void use(SDL_GameController* c) {
    if (!c) return; if (c == pad && game.device != typed()) return; pad = c;
    switch (SDL_GameControllerGetType(c)) {
    case SDL_CONTROLLER_TYPE_PS3: case SDL_CONTROLLER_TYPE_PS4: case SDL_CONTROLLER_TYPE_PS5: game.device = D_PS; break;
    case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_PRO: case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_LEFT: case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_RIGHT: case SDL_CONTROLLER_TYPE_NINTENDO_SWITCH_JOYCON_PAIR: game.device = D_SWITCH; break;
    default: game.device = padNamed(SDL_JoystickName(SDL_GameControllerGetJoystick(c))); } }
Stuck stuck; struct Keyboard { const Uint8* raw; bool operator[](int k) const { return stuck.down(raw, k); } };   // what is really held
const int HELD[] = {SDL_SCANCODE_UP, SDL_SCANCODE_DOWN, SDL_SCANCODE_LEFT, SDL_SCANCODE_RIGHT, SDL_SCANCODE_W, SDL_SCANCODE_A, SDL_SCANCODE_S, SDL_SCANCODE_D, SDL_SCANCODE_Q, SDL_SCANCODE_E, SDL_SCANCODE_X, SDL_SCANCODE_O, SDL_SCANCODE_SPACE};
void poll() {
    SDL_Event e; while (SDL_PollEvent(&e)) switch (e.type) {
        case SDL_QUIT: running = false; break;
        case SDL_WINDOWEVENT: if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) { stuck.all(SDL_GetKeyboardState(nullptr));
#ifndef __EMSCRIPTEN__
            game.lookAway();
#endif
            } break;
        case SDL_KEYUP: if (e.key.keysym.sym == SDLK_LGUI || e.key.keysym.sym == SDLK_RGUI) stuck.all(SDL_GetKeyboardState(nullptr)); stuck.said(e.key.keysym.scancode); break;   // stuck.h
        case SDL_KEYDOWN: game.device = typed(); stuck.said(e.key.keysym.scancode); if (!e.key.repeat) { learn(e.key.keysym.scancode, e.key.keysym.sym); key(e.key.keysym.sym == SDLK_m ? SDL_SCANCODE_M : e.key.keysym.scancode); } break;   /* M is not in the same place on a French keyboard */
        case SDL_MOUSEBUTTONDOWN: game.device = typed(); if (e.button.button == SDL_BUTTON_LEFT) pressed.ok = true; break;   /* a click only says yes */
        case SDL_CONTROLLERDEVICEADDED: if (SDL_GameController* c = SDL_GameControllerOpen(e.cdevice.which)) use(c); break;
        case SDL_CONTROLLERDEVICEREMOVED: if (SDL_GameController* c = SDL_GameControllerFromInstanceID(e.cdevice.which)) { SDL_GameControllerClose(c); if (c == pad) { pad = nullptr; if (game.device != D_KEYS) game.unplugged(); } } break;
        case SDL_CONTROLLERAXISMOTION: if (std::abs((int)e.caxis.value) > PAD_MOVED) use(SDL_GameControllerFromInstanceID(e.caxis.which)); break;
        case SDL_CONTROLLERBUTTONDOWN: letSoundOut(); use(SDL_GameControllerFromInstanceID(e.cbutton.which)); switch (e.cbutton.button) { case SDL_CONTROLLER_BUTTON_A: case SDL_CONTROLLER_BUTTON_X: pressed.in.strike = pressed.ok = true; break; case SDL_CONTROLLER_BUTTON_Y: if (game.onTitle() || game.paused) st::synthMute(!st::synthMuted()); else pressed.in.bomb = true; break; case SDL_CONTROLLER_BUTTON_RIGHTSTICK: if (game.canQuit && (game.onTitle() || game.paused)) fill(!(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN_DESKTOP)); break;   /* whatever a key can set, a pad can too */ case SDL_CONTROLLER_BUTTON_B: if (game.onTitle()) game.askToQuit(); else pressed.in.dash = true; break; case SDL_CONTROLLER_BUTTON_START: if (game.onTitle()) pressed.ok = true; else if (game.paused) game.resumePlay(); else game.escape(); break; case SDL_CONTROLLER_BUTTON_BACK: if (game.onTitle()) pressed.lang = true; else game.escape(); break; case SDL_CONTROLLER_BUTTON_DPAD_UP: if (game.paused) pressed.up = true; break; case SDL_CONTROLLER_BUTTON_DPAD_DOWN: if (game.paused) pressed.down = true; break; case SDL_CONTROLLER_BUTTON_DPAD_LEFT: case SDL_CONTROLLER_BUTTON_LEFTSHOULDER: pressed.turnL = true; break; case SDL_CONTROLLER_BUTTON_DPAD_RIGHT: case SDL_CONTROLLER_BUTTON_RIGHTSHOULDER: pressed.turnR = true; break; } break; }
    const Uint8* raw = SDL_GetKeyboardState(nullptr); for (int k : HELD) stuck.check(raw, k, keyHeld); const Keyboard s{raw}; Input& in = pressed.in; in.mx = (float)((s[SDL_SCANCODE_D] || s[SDL_SCANCODE_RIGHT]) - (s[SDL_SCANCODE_A] || s[SDL_SCANCODE_LEFT])); in.mz = (float)((s[SDL_SCANCODE_S] || s[SDL_SCANCODE_DOWN]) - (s[SDL_SCANCODE_W] || s[SDL_SCANCODE_UP]));
    if (pad) { float x = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTX) / 32767.f, y = SDL_GameControllerGetAxis(pad, SDL_CONTROLLER_AXIS_LEFTY) / 32767.f; if (x * x + y * y > .06f) { in.mx = x; in.mz = y; } static bool pushed = false; const bool push = std::fabs(x) > .6f; if (push && !pushed && game.choosing()) (x < 0 ? pressed.turnL : pressed.turnR) = true; pushed = push; static bool leant = false; const bool lean = std::fabs(y) > .6f; if (lean && !leant && game.paused) (y < 0 ? pressed.up : pressed.down) = true; leant = lean; } }
void step() {
    const Keyboard s{SDL_GetKeyboardState(nullptr)}; pressed.holding = s[SDL_SCANCODE_SPACE] || s[SDL_SCANCODE_X] || s[SDL_SCANCODE_O] || (pad && (SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_A) || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_B) || SDL_GameControllerGetButton(pad, SDL_CONTROLLER_BUTTON_X)));
    auto down = [](SDL_GameControllerButton b) { return pad && SDL_GameControllerGetButton(pad, b); }; const bool left = s[SDL_SCANCODE_Q] || down(SDL_CONTROLLER_BUTTON_LEFTSHOULDER) || down(SDL_CONTROLLER_BUTTON_DPAD_LEFT), right = s[SDL_SCANCODE_E] || down(SDL_CONTROLLER_BUTTON_RIGHTSHOULDER) || down(SDL_CONTROLLER_BUTTON_DPAD_RIGHT); if (!pressed.turning) pressed.turning = (int)left - (int)right;
    game.tick(pressed); Input held = pressed.in; pressed = Keys(); pressed.in.mx = held.mx; pressed.in.mz = held.mz; }
void resize() {
    int w, h;
#ifdef __EMSCRIPTEN__
    double cw, ch; emscripten_get_element_css_size("#canvas", &cw, &ch); double dpr = emscripten_get_device_pixel_ratio(); double k = std::min(dpr, 1920.0 / std::max(1.0, cw)); w = (int)(cw * k); h = (int)(ch * k); int aw = 0, ah = 0; emscripten_get_canvas_element_size("#canvas", &aw, &ah); if (w > 8 && h > 8 && (aw != w || ah != h)) emscripten_set_canvas_element_size("#canvas", w, h);   // what the canvas really is, not what it was last told: SDL changes it too when the window does, and the picture then filled one corner only
#else
    SDL_GL_GetDrawableSize(win, &w, &h);
#endif
    if (w > 8 && h > 8 && (w != fbW || h != fbH)) { fbW = w; fbH = h; fit.full(std::min(1.f, MAX_LINES / h)); st::gfxResize(w, h, quality); } }
void adapt(double dt) { if (fit.feed(dt, std::min(1.f, MAX_LINES / fbH), MIN_LINES / fbH)) st::gfxResize(fbW, fbH, quality); }   // fit.h
const int THE_END = 13;   // the last chapter
const int EDITION = 6, CAME_IN[EDITION - 2] = {4, 3, 3, 5};   // which chapter each edition brought: the white city, then the man with the cat, then the garden under the city, then the way home
const int WAY_HOME = 5;   // the last of them took the thread of the chapter before it along: gift4 is given at the end of chapter 5 now
std::string shifted(const std::string& m) {   // gift<chapter>, no<chapter>: one further, from the one before the new chapter on
    std::string out; size_t i = 0; while (i < m.size()) { const size_t q = std::min(m.find(';', i), m.size()), e = m.find('=', i); std::string k = m.substr(i, e < q ? e - i : 0); const size_t n = k.compare(0, 4, "gift") == 0 ? 4 : k.compare(0, 2, "no") == 0 ? 2 : 0; if (n && k.size() > n && k.find_first_not_of("0123456789", n) == std::string::npos && atoi(k.c_str() + n) >= WAY_HOME - 1) k = k.substr(0, n) + std::to_string(atoi(k.c_str() + n) + 1); if (!k.empty()) out += k + m.substr(e, q - e) + ";"; i = q + 1; } return out; }
// The sixth edition put them in another order: the Captain's village alone is chapter 2 now, then the cat, the way home, Hiri, the garden under the city, and the rest one further.
const int NOW[] = {0, 1, 2, 6, 3, 4, 7, 8, 9, 10, 11, 12, 13}, GIVEN[] = {0, 1, 5, 6, 3, 4, 7, 8, 9, 10, 11, 12, 13}, OLD_LAST = 12;   // where a chapter is now; and where what was given at its end is given now (Hiri was the end of chapter 2)
int nowAt(int c) { return NOW[std::min(std::max(c, 0), OLD_LAST)]; }
int openTo(int c) { int m = 0; for (int k = 0; k <= std::min(c, OLD_LAST); k++) m = std::max(m, NOW[k]); return m; }   // whoever could play a chapter still can
std::string reordered(const std::string& m) {
    std::string out; std::istringstream in(m); for (std::string one; std::getline(in, one, ';');) { const size_t e = one.find('='); if (e == std::string::npos || !e) continue; std::string k = one.substr(0, e); int v = atoi(one.c_str() + e + 1); const size_t n = k.compare(0, 4, "gift") == 0 ? 4 : k.compare(0, 2, "no") == 0 ? 2 : 0;
        if (k[0] == '@') v = nowAt(v - 1) + 1; else if (n && k.size() > n && k.find_first_not_of("0123456789", n) == std::string::npos) k = k.substr(0, n) + std::to_string(GIVEN[std::min(atoi(k.c_str() + n), OLD_LAST)]); out += k + "=" + std::to_string(v) + ";"; } return out; }
std::string remarked(const std::string& b) { if (b.empty()) return ""; const int c = atoi(b.c_str()); const size_t q = b.find(' '); return c == 2 || q == std::string::npos ? "" : std::to_string(nowAt(c)) + b.substr(q); }   // the old chapter 2 is two chapters now: one starts it again
double msSince(Uint64 t) { return (SDL_GetPerformanceCounter() - t) * 1000.0 / SDL_GetPerformanceFrequency(); }
double stepMs = 0, stepMax = 0; int steps = 0;   // the rules of the game, and what Clare foresees
void meter(st::Frame& f, unsigned fbo, int W, int H) {   // one line: the whole picture as it is played, then each pass alone, then what the processor does
    const int N = 12; for (int k = 0; k < 4; k++) st::gfxRender(f, fbo); st::gfxFinish(); Uint64 t = SDL_GetPerformanceCounter(); for (int k = 0; k < N; k++) st::gfxRender(f, fbo); st::gfxFinish(); const double whole = msSince(t) / N;
    double asks = 0; for (int k = 0; k < N; k++) { t = SDL_GetPerformanceCounter(); st::gfxRender(f, fbo); asks += msSince(t) / N; st::gfxFinish(); }   /* what the processor spends on asking for it */ st::gfxMeasure(true); for (int k = 0; k < N; k++) st::gfxRender(f, fbo); std::string parts; for (const st::Lap& l : st::gfxLaps()) { char b[48]; snprintf(b, sizeof b, " %s=%.2f", l.name, l.ms / N); parts += b; } st::gfxMeasure(false);
    t = SDL_GetPerformanceCounter(); for (int k = 0; k < N; k++) game.compose(f, W, H); const double makes = msSince(t) / N; const st::Load l = st::gfxLoad(f);
    printf("METER %s whole=%.2f%s asks=%.2f compose=%.2f step=%.2f longest=%.2f draws=%d tris=%d sprites=%d lights=%d fx=%d\n", game.where().c_str(), whole, parts.c_str(), asks, makes, steps ? stepMs / steps : 0, stepMax, l.draws, l.triangles, l.sprites, l.lights, l.fx); stepMs = stepMax = 0; steps = 0; }
// Where the game is, for whoever tests it from outside the page (SOL_TELL=1): window.solstice. Nothing leaves the page.
void tell(double fps, int late) {
#ifdef __EMSCRIPTEN__
    static const bool tells = *env("SOL_TELL"); if (!tells) return; const std::string at = game.status(), stands = game.where();
    std::string line = at; char b[200]; snprintf(b, sizeof b, " fps=%.0f late=%d lines=%.0f title=%d paused=%d pad=%d place=", fps, late, quality * fbH, (int)game.onTitle(), (int)game.paused, (int)(pad != nullptr)); line += b + stands.substr(0, stands.find(' '));
    EM_ASM({ var o = new Object(); UTF8ToString($0).split(' ').forEach(function (w) { var i = w.indexOf('='); var v = w.slice(i + 1); o[w.slice(0, i)] = v === '' || isNaN(v) ? v : Number(v); }); var p = String(o.p).replace('(', '').replace(')', '').split(','); o.x = Number(p[0]); o.z = Number(p[1]); window.solstice = o; }, line.c_str());
#else
    (void)fps; (void)late;
#endif
}
// How smooth it was, for the journal (on the player's own machine) and for whoever asks to see it (SOL_FPS=1).
struct Smooth { double sum = 0; int shown = 0, late = 0; void add(double dt) { if (dt > .25) return; sum += dt; shown++; late += dt > LATE; } double rate() const { return sum > 0 ? shown / sum : 0; } };
void frame() {
    poll(); resize();
#ifdef __EMSCRIPTEN__
    if (game.device != D_KEYS) game.silent = EM_ASM_INT({ var s = Module.SDL2; var c = s && s.audioContext; return c && !document.hidden && c.state !== 'running' ? 1 : 0; });
#endif
    Uint64 n = SDL_GetPerformanceCounter(); double dt = (n - last) / (double)SDL_GetPerformanceFrequency(); last = n; static Smooth here, now_; here.add(dt); now_.add(dt); static const bool tells = *env("SOL_FPS"); if (now_.sum > .5) { if (tells) { char b[64]; snprintf(b, sizeof b, "%.0f fps  %d late  %.0f lines", now_.rate(), now_.late, quality * fbH); game.speed = b; } tell(now_.rate(), now_.late); now_ = Smooth(); } adapt(dt); acc += std::min(dt, .1); const double T = 1.0 / HZ; if (std::fabs(dt - T) < .002) acc = std::max(acc, T);   // lock to a 60 Hz screen
    for (int i = 0; acc >= T * .999 && i < 5; i++) { step(); acc = std::max(0.0, acc - T); }
    static st::Frame f; pictures(); game.compose(f, fbW, fbH); st::gfxRender(f, 0); developed();
#ifndef __EMSCRIPTEN__
    SDL_GL_SwapWindow(win);
#endif
    static std::string stood; static double arrived = 0; const std::string stands = game.where(); if (stands != stood) { if (!stood.empty()) { char b[160]; snprintf(b, sizeof b, "left %s secs=%.0f fps=%.0f late=%d lines=%.0f", stood.c_str(), game.now - arrived, here.rate(), here.late, quality * fbH); game.journal.push_back(b); } here = Smooth(); stood = stands; arrived = game.now; if (fit.again(std::min(1.f, MAX_LINES / fbH))) st::gfxResize(fbW, fbH, quality); }   // how long she stayed in each place: where does one look for the way?
    for (const std::string& l : game.journal) keep(l); game.journal.clear();
    static int looks = 0; static size_t told = 0; steamTick(); if (++looks % 60 == 0 && !game.bot) { game.feats(); if (told < game.earned.size() && game.mayTell() && steamEarn(game.earned[told].c_str())) told++; }   // one at a time
    if (game.unlocked != savedChapter) saveInt("chapter", savedChapter = game.unlocked); if (game.resume != savedResume) saveInt("resume", (savedResume = game.resume) + 1); if (KEYSET != savedKeys) saveInt("keys", savedKeys = KEYSET); if (LAYOUT != savedLayout) saveInt("layout", savedLayout = LAYOUT); if (game.french != savedFr) saveInt("french", savedFr = game.french); static int beat = 0; static std::string known = game.memory(); if (++beat % 30 == 0) { game.dates(); std::string m = game.memory(); if (m != known) saveStr(game.his("memory").c_str(), known = m); static std::string was = game.bookmark(); const std::string at = game.bookmark(); if (at != was) saveStr(game.his("mark").c_str(), was = at); } static int plays = loadInt("playing"); if (plays != (int)game.hisGame()) { saveInt("playing", plays = game.hisGame()); game.photo = loadPhoto(); } }
}  // namespace

int main(int, char**) {
    const std::string shots = env("SOL_SHOTS"); const bool headless = !shots.empty(); if (headless) setvbuf(stdout, nullptr, _IOLBF, 4096);   /* whole lines: the tests read them, and the warnings go to the same file */
    SDL_SetHint(SDL_HINT_GAMECONTROLLER_USE_BUTTON_LABELS, "0"); if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return sorry("SDL", headless); goHome(); game.canQuit = SHIPPED || *env("SOL_QUIT");
#ifndef __EMSCRIPTEN__
    for (int k = SDL_SCANCODE_A; k <= SDL_SCANCODE_Z; k++) learn((SDL_Scancode)k, SDL_GetKeyFromScancode((SDL_Scancode)k));   // on a French keyboard, W is where Z is elsewhere
#endif
    if (LAYOUT == 0 && loadInt("layout") == 2) { LAYOUT = 2; azerty(true); } savedLayout = LAYOUT; KEYSET = savedKeys = loadInt("keys") == 1;
#ifdef __EMSCRIPTEN__
    EM_ASM({ var tell = function (p, l) { Module['_solPrinted'](p.charCodeAt(0), l.toUpperCase().charCodeAt(0)); }; var guess = function () { if (!localStorage.getItem('solstice.layout') && /^fr-(FR|BE)/i.test(navigator.language)) tell('A', 'Q'); };
        try { if (navigator.keyboard && navigator.keyboard.getLayoutMap) navigator.keyboard.getLayoutMap().then(function (m) { 'AQWZY'.split('').forEach(function (p) { var l = m.get('Key' + p); if (l && l.length == 1) tell(p, l); }); }).catch(guess); else guess(); } catch (e) {} });   // some browsers know what is printed on the keys; the others tell at the first one pressed
#endif
#ifdef __EMSCRIPTEN__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3); SDL_GL_SetAttribute(SDL_GL_CONTEXT_FLAGS, SDL_GL_CONTEXT_FORWARD_COMPATIBLE_FLAG);
#endif
    SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 0); win = SDL_CreateWindow("Clarevoyance: Solstice", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 1280, 720, SDL_WINDOW_OPENGL | (headless ? SDL_WINDOW_HIDDEN : SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI)); if (!win || !SDL_GL_CreateContext(win)) return sorry("This computer cannot draw the game: it needs OpenGL 3.3. A newer driver of the graphics card often helps.", headless);
#if !defined(__APPLE__) && !defined(__EMSCRIPTEN__)
    glewExperimental = GL_TRUE; glewInit();
#endif
    SDL_GL_SetSwapInterval(1); if (!st::gfxInit("art/solstice") || !game.load(env("SOL_STORY", "src/levels/solstice/story.txt")) || !game.load(env("SOL_WORLD", "src/levels/solstice/world.txt")) || (!game.demo && !game.load("src/levels/solstice/life.txt"))) return sorry("Some files of the game are missing, or this graphics card cannot draw it.", headless); if (*env("SOL_SLOT")) slot = std::string(env("SOL_SLOT")) + "."; if (game.demo && !headless && loadInt("chapter") > game.lastChapter()) slot += "demo."; if (!headless && (loadInt("screen") == 2 || (SHIPPED && loadInt("screen") == 0))) fill(true); if (!headless) { game.remember(loadStr("memory")); game.forgetsPuzzles(); } if (*env("SOL_VARS")) game.remember(env("SOL_VARS")); game.botSide = *env("SOL_SIDE") != 0;
    if (!headless && loadInt("edition") < EDITION) {   // chapters came between others that people had already played, then changed places
        int c = loadInt("chapter"), r = loadInt("resume"); const int ed = std::max(1, loadInt("edition")); for (int e = ed; e < EDITION - 1; e++) { const int in = CAME_IN[e - 1]; if (c >= in) c++; if (r - 1 >= in) r++; } std::string m = game.memory(); if (ed < EDITION - 1) m = shifted(m);
        m = reordered(m); saveStr("mark", ed < EDITION - 1 ? "" : remarked(loadStr("mark"))); saveInt("chapter", openTo(c)); saveInt("resume", r ? nowAt(r - 1) + 1 : 0); saveInt("edition", EDITION); game.forgetAll(); game.remember(m); saveStr("memory", m); }
    if (*env("SOL_KEYS")) KEYSET = atoi(env("SOL_KEYS")); game.gallery = env("SOL_FACES"); game.botEats = *env("SOL_EAT"); game.botReads = *env("SOL_READ"); game.lowDuels = *env("SOL_LOW"); game.turned = atoi(env("SOL_TURN", "0"));
    game.build = __DATE__ ", " __TIME__; if (!headless) keep("open " + game.build);
    game.unlocked = headless ? 0 : loadInt("chapter"); savedChapter = game.unlocked; const int saved = headless ? 0 : loadInt("resume"); game.resume = saved ? saved - 1 : game.unlocked >= THE_END ? 0 : game.unlocked; game.french = savedFr = headless ? false : loadInt("french") != 0; if (*env("SOL_FR")) game.french = true; if (*env("SOL_PAD")) game.device = typed() == D_REMOTE ? D_REMOTE : padNamed(env("SOL_PAD")); game.bot = *env("SOL_BOT") != 0; game.masher = env("SOL_BOT")[0] == '2'; game.slowBot = env("SOL_BOT")[0] == '3'; game.stillBot = env("SOL_BOT")[0] == '4'; game.hastyBot = atoi(env("SOL_BOT")) == 5; game.learns = atoi(env("SOL_LEARN")); game.lives = atoi(env("SOL_LIVES")); game.clean = getenv("SOL_CLEAN") != nullptr; game.luck = (uint32_t)atoi(env("SOL_SEED")); game.bookmark(*env("SOL_MARK") ? env("SOL_MARK") : headless ? "" : loadStr("mark").c_str()); if (!headless && loadInt("playing")) game.catResumes(loadStr("cat.memory"), loadStr("cat.mark"));   /* he was the cat (catgame.cpp) */ if (!headless) game.photo = loadPhoto(); if (*env("SOL_MARK")) game.unlocked = std::max(game.unlocked, atoi(env("SOL_MARK"))); game.title(); if (*env("SOL_MARK")) { if (!game.canGoOn()) { printf("MARK not found\n"); return 1; } game.goOn(); } else if (*env("SOL_CHAPTER") || (headless && game.bot)) game.startChapter(atoi(env("SOL_CHAPTER"))); if (*env("SOL_PLACE")) { if (*env("SOL_VARS")) game.remember(env("SOL_VARS"));   /* chapter 0 has just wiped them */ game.visit(env("SOL_PLACE")); }
#ifndef __EMSCRIPTEN__
    if (headless) {
        st::synthSongs();   // the flowers of the red river hold the notes of one of them
        const int W = atoi(env("SOL_W", "1280")), H = W * 9 / 16; st::gfxResize(W, H); GLuint tex, fbo; glGenTextures(1, &tex); glBindTexture(GL_TEXTURE_2D, tex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr); glGenFramebuffers(1, &fbo); glBindFramebuffer(GL_FRAMEBUFFER, fbo); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, tex, 0);
        const int total = (int)(atof(env("SOL_TIME", "20")) * HZ), every = std::max(1, (int)(atof(env("SOL_EVERY", "2")) * HZ)), from = (int)(atof(env("SOL_FROM", "0")) * HZ); std::vector<unsigned char> px(W * H * 4); st::Frame f; stbi_flip_vertically_on_write(1); if (!*env("SOL_CHAPTER")) pressed.ok = false;
        if (*env("SOL_EPILOGUE")) game.startEpilogue(); 
        const int pauseAt = atoi(env("SOL_PAUSE")) * HZ; const bool after = *env("SOL_AFTER"); game.botHome = env("SOL_AFTER")[0] == '2'; game.botStraight = env("SOL_AFTER")[0] == '3'; bool again = false;
        FILE* heard = *env("SOL_SOUND") ? fopen(env("SOL_SOUND"), "wb") : nullptr; std::vector<float> wave(HEARD_HZ / HZ * 2);
        for (int i = 1; i <= total && !game.quits && (!game.finished || after); i++) { if (heard) { st::synthRender(wave.data(), HEARD_HZ / HZ); if (i > from) fwrite(wave.data(), sizeof(float), wave.size(), heard); } if (pauseAt && i == pauseAt) { if (game.onTitle()) game.askToQuit(); else { st::gfxPhoto(); game.escape(); } } if (pauseAt && i == pauseAt + 2 * HZ && *env("SOL_LEAVE") && !game.onTitle()) pressed.down = true; if (pauseAt && i == pauseAt + 3 * HZ && *env("SOL_LEAVE")) pressed.ok = true; if (env("SOL_LEAVE")[0] == '4' && i == pauseAt + 5 * HZ / 2) pressed.down = true; if (env("SOL_LEAVE")[0] == '4' && i == pauseAt + 5 * HZ) pressed.ok = true; if (env("SOL_LEAVE")[0] == '2' && i == pauseAt + 7 * HZ) pressed.turnL = true; if (env("SOL_LEAVE")[0] == '2' && i == pauseAt + 8 * HZ) pressed.ok = true; if (env("SOL_LEAVE")[0] == '3' && i == pauseAt + 8 * HZ) pressed.ok = true; if (after && env("SOL_AFTER")[0] != '4' && !*env("SOL_EPILOGUE") && game.finished && i % HZ == 0) pressed.ok = true; if (*env("SOL_HOLD")) { float a = 0, b = 0; sscanf(env("SOL_HOLD"), "%f %f", &a, &b); const int from_ = (int)(a * HZ); if (i >= from_ && i < std::fabs(b) * HZ) { pressed.turning = b < 0 ? -1 : 1; if (i == from_) (b < 0 ? pressed.turnR : pressed.turnL) = true; } } for (const char* q = env("SOL_PRESS"); *q;) { float a = 0, l = 0; char c = 0; sscanf(q, "%f %c %f", &a, &c, &l); const int at = (int)(a * HZ); if (i == at) { if (c == 's') { pressed.in.strike = true; if (game.onTitle()) pressed.ok = true; } if (c == 'e') pressed.in.strike = pressed.ok = true; if (c == 'b') pressed.in.bomb = true; if (c == 'd') pressed.in.dash = true; } if (c == 'n' && i >= at && i <= at + (int)(l * HZ)) pressed.in.mz = i < at + (int)(l * HZ) ? -1.f : 0.f; q = std::strchr(q, ';'); if (!q) break; q++; }
            { const Uint64 t = SDL_GetPerformanceCounter(); step(); if (i % 30 == 0) game.feats(); const double ms = msSince(t); stepMs += ms; stepMax = std::max(stepMax, ms); steps++; } if (*env("SOL_PACE")) game.pace(i == total || game.finished); if (*env("SOL_NEXT")) { static std::string was; static int passed = 0; const std::string at = game.bookmark(), here = at.substr(0, at.find(' ', at.find(' ', at.find(' ') + 1) + 1)); if (here != was) { was = here; if (++passed > atoi(env("SOL_NEXT"))) game.finished = true; } } if (*env("SOL_ONE") && game.unlocked > atoi(env("SOL_CHAPTER"))) game.finished = true; if (game.finished && !game.onTitle() && game.resume == 1) { again = true; break; } { std::vector<unsigned char> small; if (st::gfxPhotoTaken(small)) game.photo = st::gfxHang(small.data()); } game.compose(f, W, H); bool shot = i >= from && i % every == 0; if (shot || i % 60 == 0) st::gfxRender(f, fbo);
            if (*env("SOL_METER") && i >= from && i % every == 0) meter(f, fbo, W, H);
            if (*env("SOL_BENCH") && i % 480 == 0) { for (int k = 0; k < 6; k++) st::gfxRender(f, fbo); st::gfxFinish(); Uint64 t0 = SDL_GetPerformanceCounter(); for (int k = 0; k < 20; k++) st::gfxRender(f, fbo); st::gfxFinish(); slow += (SDL_GetPerformanceCounter() - t0) * 1000.f / SDL_GetPerformanceFrequency(); timed += 20; } if (shot) { glBindFramebuffer(GL_FRAMEBUFFER, fbo); glPixelStorei(GL_PACK_ALIGNMENT, 1); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px.data()); for (size_t k = 3; k < px.size(); k += 4) px[k] = 255; char n[512]; snprintf(n, sizeof n, "%s/s%05d.png", shots.c_str(), i); stbi_write_png(n, W, H, 4, px.data(), W * 4); } if (i % (HZ * 5) == 0) printf("%s\n", game.status().c_str()); }
        if (heard) fclose(heard);
        if (timed) printf("BENCH %.2f ms over %d pictures\n", slow / timed, timed);
        if (*env("SOL_VARS")) printf("MEMORY %s\n", game.memory().c_str());
        printf("END %s again=%d finished=%d gl=%d quits=%d\n", game.status().c_str(), again, game.finished, st::gfxError(), game.quits); return 0; }
#endif
    st::synthSongs(); if (!*env("SOL_MUTE")) st::synthOpen(); last = SDL_GetPerformanceCounter();
#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop(frame, 0, 1);
#else
    if (SHIPPED && !game.bot && !*env("SOL_VARS") && !*env("SOL_CHAPTER")) steamOpen(); while (running && !game.quits) frame(); steamClose(); SDL_Quit();
#endif
    return 0; }
