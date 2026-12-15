// mochi_boss_sprites.h — Mochi as the final boss, painted by code.
//
// Mochi is the forgotten thirteenth animal: a small smoke-grey cat with old
// golden eyes who is, in truth, a very old wizard. These frames keep the look
// of the companion sprite (sprites.cpp, paintMochi: same fur, chest, eyes and
// ink outline, side view facing right) but give him a boss's presence: a
// bigger cell, a dark collar with a golden charm, and eyes that burn in the
// colour of whichever stolen power he is casting.
//
// Like the zodiac animals there are no sprite files and no randomness: every
// frame is drawn from fixed shapes, feet on the bottom row of the cell so the
// billboard stands on the ground. Secondary motion (tail, ears, whiskers) is
// taken from the previous frame of the same clip, so it trails the body.
//
// sprites.cpp's Canvas lives in an anonymous namespace, so the public canvas
// here is its own small RGBA buffer, MochiBossCanvas.
#pragma once

#include "sprites.h"   // PixelSheet

#include <cstdint>
#include <vector>

namespace cv {

constexpr int MOCHI_BOSS_W = 64, MOCHI_BOSS_H = 64;   // cell size, pixels

// --- Animation clips ---------------------------------------------------------------
enum MochiBossClip {
    MB_IDLE,       // 4: breathing, slow S-sway of the tail, an ear flick, a slow blink (loops)
    MB_PROWL,      // 6: a cat's walk — diagonal leg pairs, rolling shoulder blades,
                   //    level head, tail up with a curl (loops)
    MB_CAST,       // 5: sits up, raises a paw; a glyph in the cast colour builds, then flares
    MB_POUNCE,     // 5: butt-wiggle, wiggle, stretched leap (smear), landing squash, recover
    MB_FEINT,      // 3: half-turn, a glance back over the shoulder, a knowing look (false ghost)
    MB_HURT,       // 2: flinch with puffed fur and a white flash, then wide eyes
    MB_DEFEATED,   // 5: stagger, sit, lie down, curl up, eyes closed and content (holds last)
    MB_COUNT
};
constexpr int MOCHI_BOSS_CLIP_FRAMES[MB_COUNT] = {4, 6, 5, 5, 3, 2, 5};
constexpr int MOCHI_BOSS_CLIP_FPS[MB_COUNT] = {3, 9, 7, 10, 6, 8, 4};   // suggested playback
constexpr bool MOCHI_BOSS_CLIP_LOOPS[MB_COUNT] = {true, true, false, false, false, false, false};
constexpr int MOCHI_BOSS_FRAMES = 30;   // sum of MOCHI_BOSS_CLIP_FRAMES

constexpr int mochiBossClipFrames(int clip) {
    return (clip >= 0 && clip < MB_COUNT) ? MOCHI_BOSS_CLIP_FRAMES[clip] : 0;
}
constexpr int mochiBossClipStart(int clip) {
    return clip <= 0 ? 0 : mochiBossClipStart(clip - 1) + mochiBossClipFrames(clip - 1);
}
constexpr int mochiBossClipFps(int clip) {
    return (clip >= 0 && clip < MB_COUNT) ? MOCHI_BOSS_CLIP_FPS[clip] : 8;
}
constexpr bool mochiBossClipLoops(int clip) {
    return clip >= 0 && clip < MB_COUNT && MOCHI_BOSS_CLIP_LOOPS[clip];
}
static_assert(mochiBossClipStart(MB_COUNT) == MOCHI_BOSS_FRAMES, "clip table and MOCHI_BOSS_FRAMES disagree");

// The default cast colour: the pale cyan of the companion's sparks.
constexpr uint32_t MOCHI_BOSS_CAST_DEFAULT = 0xA0EBFF;

// A MOCHI_BOSS_W x MOCHI_BOSS_H RGBA8 image, row-major, top row first.
struct MochiBossCanvas {
    int w = MOCHI_BOSS_W, h = MOCHI_BOSS_H;
    std::vector<uint8_t> rgba = std::vector<uint8_t>(static_cast<size_t>(MOCHI_BOSS_W) * MOCHI_BOSS_H * 4, 0);
};

// Paint one frame (outline, light and effects included) over c. castColor
// (0xRRGGBB) tints the glyph, aura and eyes of MB_CAST; other clips ignore it.
void paintMochiBossFrame(MochiBossCanvas& c, int clip, int frame, uint32_t castColor);

// --- The sheet ---------------------------------------------------------------------
// MOCHI_BOSS_COLS columns, frames in reading order: first the MOCHI_BOSS_FRAMES
// frames of every clip (CAST in castColors[0], or the default if none), then
// one extra block of MB_CAST frames per further cast colour, so each stolen
// power can glow in its own colour without repainting at run time.
constexpr int MOCHI_BOSS_COLS = 10;

constexpr int mochiBossFrame(int clip, int frame) { return mochiBossClipStart(clip) + frame; }
// The sheet frame of a CAST frame painted in castColors[castIndex].
constexpr int mochiBossCastFrame(int castIndex, int frame) {
    return castIndex <= 0 ? mochiBossFrame(MB_CAST, frame)
                          : MOCHI_BOSS_FRAMES + (castIndex - 1) * MOCHI_BOSS_CLIP_FRAMES[MB_CAST] + frame;
}

PixelSheet generateMochiBoss(const uint32_t* castColors = nullptr, int castCount = 0);

} // namespace cv
