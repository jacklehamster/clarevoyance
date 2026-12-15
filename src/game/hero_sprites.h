// hero_sprites.h — Clare, the heroine, animated frame by frame, painted by code.
//
// sprites.cpp paints Clare as one variant of the "people" sheet (32x48, ten
// stiff poses). This file paints her again with real animation: a small 2D
// skeleton (hips, knees, shoulders, elbows) posed per frame from keyed angle
// tables, with the long red hair, the skirt and the blue cloak as secondary
// motion that lags one frame behind the body. Same palette, same INK outline
// and top-left rim light as sprites.cpp, so she sits with the rest of the cast.
//
// Conventions (same as sprites.cpp / zodiac_sprites.cpp):
//  - Side view facing RIGHT (+x). There is no facing parameter: to face left,
//    mirror the billboard (negative scale.x), as game.cpp already does.
//  - Her body is centred on x = HERO_W / 2 when standing, so mirroring does not
//    shift her; the cell is wider than the people cells (48 vs 32) to leave room
//    for the kick, the sword arc and the fireball in front of her.
//  - Feet on row HERO_GROUND (46); the outline takes row 47. Stand the billboard
//    on the bottom edge of the cell.
//  - Nothing is random: every frame is the same on every platform and every run
//    (own polynomial sin/cos, no libm trig).
//
// Sheet layout: frames are numbered clip by clip (heroFrame), HERO_SHEET_COLS
// per row, row-major — the same linear numbering as the other sheets, so a clip
// is {first: heroClipStart(clip), count: heroClipFrames(clip), fps: heroClipFps}.
#pragma once

#include "sprites.h"   // PixelSheet

#include <cstdint>
#include <vector>

namespace cv {

constexpr int HERO_W = 48, HERO_H = 48;   // cell size, pixels
constexpr int HERO_GROUND = 46;           // lowest row of her feet

enum HeroClip {
    HC_IDLE,      // 4: breathing, hair and cloak sway, a blink
    HC_RUN,       // 8: contact, down, passing, up — for each leg
    HC_KICK,      // 5: chamber, extension (smear), hold, recoil, settle
    HC_SWORD,     // 5: wind-up over the shoulder, slash arc, follow-through, recover, settle
    HC_CAST,      // 5: draw back, hands forward (orb forms), thrust, release, recoil
    HC_HURT,      // 2: recoil with squash and white flash, then recover
    HC_DEATH,     // 5: hit, knees buckle, kneel, fall, lying still (hold the last frame)
    HC_VICTORY,   // 4: fist rising, fist up + hair flip, hold, pump
    HC_COUNT
};

constexpr int HERO_CLIP_FRAMES[HC_COUNT] = {4, 8, 5, 5, 5, 2, 5, 4};
constexpr float HERO_CLIP_FPS[HC_COUNT]  = {4.0f, 14.0f, 14.0f, 16.0f, 12.0f, 10.0f, 9.0f, 7.0f};
// Loops: idle, run, victory. The others play once (hold the last frame or go
// back to idle/run when done).
constexpr bool HERO_CLIP_LOOPS[HC_COUNT] = {true, true, false, false, false, false, false, true};

constexpr int heroClipFrames(int clip) {
    return clip >= 0 && clip < HC_COUNT ? HERO_CLIP_FRAMES[clip] : 0;
}
constexpr int heroClipStart(int clip) {
    int s = 0;
    for (int i = 0; i < clip && i < HC_COUNT; ++i) s += HERO_CLIP_FRAMES[i];
    return s;
}
constexpr float heroClipFps(int clip) {
    return clip >= 0 && clip < HC_COUNT ? HERO_CLIP_FPS[clip] : 0.0f;
}
constexpr bool heroClipLoops(int clip) {
    return clip >= 0 && clip < HC_COUNT && HERO_CLIP_LOOPS[clip];
}
constexpr int HERO_FRAMES = heroClipStart(HC_COUNT);   // 38
constexpr int HERO_SHEET_COLS = 8;
constexpr int HERO_SHEET_ROWS = (HERO_FRAMES + HERO_SHEET_COLS - 1) / HERO_SHEET_COLS;

// Linear frame index in the hero sheet.
constexpr int heroFrame(int clip, int frame) { return heroClipStart(clip) + frame; }

// A HERO_W x HERO_H RGBA8 image, row-major, top row first.
struct HeroCanvas {
    int w = HERO_W, h = HERO_H;
    std::vector<uint8_t> rgba = std::vector<uint8_t>(static_cast<size_t>(HERO_W) * HERO_H * 4, 0);
};

// Paint one frame of one clip (outline, shading and effects included) over a
// cleared canvas. Out-of-range clip/frame are clamped.
void paintHeroFrame(HeroCanvas& c, int clip, int frame);

// The whole sheet: HERO_SHEET_COLS x HERO_SHEET_ROWS cells of HERO_W x HERO_H,
// frame i at (i % HERO_SHEET_COLS, i / HERO_SHEET_COLS). Unused cells are clear.
PixelSheet generateHeroSheet();

} // namespace cv
