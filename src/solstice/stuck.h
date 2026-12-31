// stuck.h — a key that nobody holds any more (the user: "je crois la touche bas croyait qu'elle était appuyée; j'ai fixé en appuyant sur la touche").
// The system does not always say that a key was let go: when CMD is held, when the window of Steam comes in front, when the browser takes the keyboard. So what the events say is compared
// with the keyboard itself (Mac, Windows), and where one cannot ask it (browser, Linux) everything is let go whenever CMD moves or the window is left: a key that is really held says so again.
// The keyboard is only believed once it has agreed at least one time that a key is down: a system that refuses to answer must never take the controls away.
#pragma once
namespace sol {
struct Stuck {
    static constexpr int KEYS = 512;                      // SDL_NUM_SCANCODES
    static constexpr int DOUBT = 9;                      // so many steps of disagreement in a row before a key is let go
    bool gone[KEYS] = {false}; int doubt[KEYS] = {0}; bool believed = false;
    void said(int key) { if (key >= 0 && key < KEYS) { gone[key] = false; doubt[key] = 0; } }                    // an event speaks of it: pressed, repeated, or let go
    void all(const unsigned char* s) { for (int i = 0; i < KEYS; i++) if (s[i]) gone[i] = true; }                          // nobody knows any more: let go of everything
    bool down(const unsigned char* s, int key) const { return s[key] && !gone[key]; }
    template <class Real> void check(const unsigned char* s, int key, Real real) {      // real: 1 held, 0 not held, -1 nobody can tell
        if (!s[key]) { gone[key] = false; doubt[key] = 0; return; } const int r = real(key); if (r < 0) return; if (r > 0) { believed = true; doubt[key] = 0; gone[key] = false; return; }
        if (believed && ++doubt[key] >= DOUBT) gone[key] = true; }
};
int keyHeld(int scancode);                               // stuck.cpp: what the keyboard itself says
}  // namespace sol
