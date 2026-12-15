// zodiac_sprites.h — the twelve animals of the Chinese zodiac, painted by code.
//
// Like sprites.h, there are no sprite files: each animal is drawn pixel by
// pixel from fixed shapes (no randomness), side view facing right, feet on the
// bottom row of the cell so the billboard stands on the ground.
//
// Each animal has ZODIAC_FRAMES frames, grouped into animation clips (the
// table below is the contract shared by the painters and the animators).
// generateZodiac() lays them out one row per animal, one column per frame,
// ready for Renderer::loadSheetPixels; frame f of clip k of animal a is column
// zodiacClipStart(k) + f of row a, i.e. zodiacFrame(a, k, f) in the sheet.
//
// Who paints what: zodiac_sprites.cpp paints animals 0-5 (Rat .. Snake) and
// asks paintZodiacFrameB() (zodiac_sprites2.cpp) for 6-11 (Horse .. Pig),
// keeping a simple fallback drawing when it returns false. Both draw with the
// kit in zodiac_paint.h; the shared finish (hurt flash, outline, light, power
// aura, defeat stars) is applied afterwards by paintZodiacFrame for everyone.
//
// sprites.cpp's Canvas lives in an anonymous namespace, so the public canvas
// here is its own small RGBA buffer, ZodiacCanvas.
#pragma once

#include "sprites.h"   // PixelSheet

#include <cstdint>
#include <vector>

namespace cv {

namespace zpaint { struct Pix; }

constexpr int ZODIAC_COUNT = 12;
constexpr int ZODIAC_W = 48, ZODIAC_H = 48;   // cell size, pixels

enum ZodiacAnimal {
    ZODIAC_RAT, ZODIAC_OX, ZODIAC_TIGER, ZODIAC_RABBIT, ZODIAC_DRAGON, ZODIAC_SNAKE,
    ZODIAC_HORSE, ZODIAC_GOAT, ZODIAC_MONKEY, ZODIAC_ROOSTER, ZODIAC_DOG, ZODIAC_PIG
};

// --- Animation clips ---------------------------------------------------------------
enum ZodiacClip {
    ZC_IDLE,       // 4: breathing, a blink, tail/ear sway (loops)
    ZC_WALK,       // 6: the species' gait — walk, gallop, hop or slither (loops)
    ZC_WINDUP,     // 3: anticipation — crouch, weight back, eyes glow red (holds last)
    ZC_ATTACK,     // 4: strike — a stretched smear frame, then follow-through
    ZC_RECOVER,    // 2: settling back to standing
    ZC_HURT,       // 2: recoil with squash, white flash
    ZC_POWER,      // 4: rearing up in an aura of the animal's colour (loops)
    ZC_DEFEATED,   // 4: the fall — stagger, buckle, drop, lie still with x eyes (holds last)
    ZC_COUNT
};
constexpr int ZODIAC_CLIP_FRAMES[ZC_COUNT] = {4, 6, 3, 4, 2, 2, 4, 4};
constexpr int ZODIAC_CLIP_FPS[ZC_COUNT] = {4, 10, 8, 14, 8, 10, 8, 8};   // suggested playback
constexpr bool ZODIAC_CLIP_LOOPS[ZC_COUNT] = {true, true, false, false, false, false, true, false};
constexpr int ZODIAC_FRAMES = 29;   // sum of ZODIAC_CLIP_FRAMES: columns per animal

constexpr int zodiacClipFrames(int clip) {
    return (clip >= 0 && clip < ZC_COUNT) ? ZODIAC_CLIP_FRAMES[clip] : 0;
}
constexpr int zodiacClipStart(int clip) {
    return clip <= 0 ? 0 : zodiacClipStart(clip - 1) + zodiacClipFrames(clip - 1);
}
constexpr int zodiacClipFps(int clip) {
    return (clip >= 0 && clip < ZC_COUNT) ? ZODIAC_CLIP_FPS[clip] : 8;
}
static_assert(zodiacClipStart(ZC_COUNT) == ZODIAC_FRAMES, "clip table and ZODIAC_FRAMES disagree");

// Sheet frame index (row-major, ZODIAC_FRAMES columns per animal row).
constexpr int zodiacFrame(int animal, int clip, int frame) {
    return animal * ZODIAC_FRAMES + zodiacClipStart(clip) + frame;
}

// A ZODIAC_W x ZODIAC_H RGBA8 image, row-major, top row first.
struct ZodiacCanvas {
    int w = ZODIAC_W, h = ZODIAC_H;
    std::vector<uint8_t> rgba = std::vector<uint8_t>(static_cast<size_t>(ZODIAC_W) * ZODIAC_H * 4, 0);
};

const char* zodiacName(int animal);   // "Rat", "Ox", ... ("?" if out of range)
uint32_t zodiacColor(int animal);     // the animal's aura colour, 0xRRGGBB

// Paint one frame (outline, light and effects included) over c.
void paintZodiacFrame(ZodiacCanvas& c, int animal, int clip, int frame);

// Implemented in zodiac_sprites2.cpp: paint the BODY of animals 6-11 into c
// (colours only — no outline, flash or aura: paintZodiacFrame adds those).
// Returns false for animals it does not handle (then the fallback is used).
bool paintZodiacFrameB(zpaint::Pix& c, int animal, int clip, int frame);

// The whole sheet: ZODIAC_FRAMES columns x ZODIAC_COUNT rows of ZODIAC_W x ZODIAC_H cells.
PixelSheet generateZodiac();

} // namespace cv
