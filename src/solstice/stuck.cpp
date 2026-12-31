// stuck.cpp — asks the keyboard itself whether a key is held (see stuck.h). Only the keys that are HELD in this game: walking, turning, skipping.
#include "stuck.h"
#include <SDL.h>
#if defined(__APPLE__) && !defined(__EMSCRIPTEN__)
#include <ApplicationServices/ApplicationServices.h>
#elif defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif
namespace sol {
int keyHeld(int k) {
#if defined(__APPLE__) && !defined(__EMSCRIPTEN__)
    static const struct { int sdl; CGKeyCode mac; } KEYS[] = {{SDL_SCANCODE_UP, 126}, {SDL_SCANCODE_DOWN, 125}, {SDL_SCANCODE_LEFT, 123}, {SDL_SCANCODE_RIGHT, 124}, {SDL_SCANCODE_W, 13}, {SDL_SCANCODE_A, 0}, {SDL_SCANCODE_S, 1}, {SDL_SCANCODE_D, 2},
        {SDL_SCANCODE_Q, 12}, {SDL_SCANCODE_E, 14}, {SDL_SCANCODE_X, 7}, {SDL_SCANCODE_O, 31}, {SDL_SCANCODE_SPACE, 49}};
    for (const auto& q : KEYS) if (q.sdl == k) return CGEventSourceKeyState(kCGEventSourceStateCombinedSessionState, q.mac) ? 1 : 0;
#elif defined(_WIN32)
    static const struct { int sdl; int code; bool ext; } KEYS[] = {{SDL_SCANCODE_UP, 0x48, true}, {SDL_SCANCODE_DOWN, 0x50, true}, {SDL_SCANCODE_LEFT, 0x4B, true}, {SDL_SCANCODE_RIGHT, 0x4D, true}, {SDL_SCANCODE_W, 0x11, false}, {SDL_SCANCODE_A, 0x1E, false},
        {SDL_SCANCODE_S, 0x1F, false}, {SDL_SCANCODE_D, 0x20, false}, {SDL_SCANCODE_Q, 0x10, false}, {SDL_SCANCODE_E, 0x12, false}, {SDL_SCANCODE_X, 0x2D, false}, {SDL_SCANCODE_O, 0x18, false}, {SDL_SCANCODE_SPACE, 0x39, false}};
    for (const auto& q : KEYS) if (q.sdl == k) { const int v = q.ext ? (k == SDL_SCANCODE_UP ? VK_UP : k == SDL_SCANCODE_DOWN ? VK_DOWN : k == SDL_SCANCODE_LEFT ? VK_LEFT : VK_RIGHT) : (int)MapVirtualKeyW((UINT)q.code, MAPVK_VSC_TO_VK); return v ? (GetAsyncKeyState(v) & 0x8000 ? 1 : 0) : -1; }
#endif
    (void)k; return -1; }
}  // namespace sol
