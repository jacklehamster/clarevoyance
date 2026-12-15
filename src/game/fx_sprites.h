// fx_sprites.h — combat and power effects (fireballs, slashes, sparks, the
// zodiac powers' clouds, flashes and rings), painted by code.
//
// Like the other sheets there are no image files: every frame is computed from
// a heat field (soft blobs, tapered rays, crescents) mapped through a colour
// ramp, white-hot core -> saturated body -> dark, half-transparent rim. The
// renderer only does ordinary alpha blending, so the "additive" glow is baked
// into the colours: bright cores, darker translucent edges that read on any
// background. Nothing is random: noise comes from integer hashes (rng.h) and
// trig from a small polynomial, so every frame is the same on every platform.
//
// Conventions:
//  - FX_W x FX_H cells (48x48, same as the hero and the zodiac animals), so an
//    effect drawn at the same billboard scale as a character lines up with it.
//  - Directional effects (FX_FIREBALL, FX_SLASH) face RIGHT (+x): mirror the
//    billboard (negative scale.x) to face left, as for characters.
//  - Ground effects (FX_DUST, FX_FIRE_LINE, FX_POISON_CLOUD, FX_REGEN, FX_AURA)
//    stand on the bottom rows of the cell; FX_FIRE_LINE tiles horizontally
//    (place copies FX_W apart along the line). FX_QUAKE is drawn from above:
//    lay it flat on the floor like PROP_RING.
//  - FX_AURA is greyscale: the instance tint gives it its colour.
//
// Sheet layout: frames are numbered clip by clip (fxFrame), FX_SHEET_COLS per
// row, row-major — a clip is {first: fxClipStart(clip), count:
// fxClipFrames(clip), fps: fxClipFps(clip)}.
#pragma once

#include "sprites.h"   // PixelSheet

#include <cstdint>
#include <vector>

namespace cv {

constexpr int FX_W = 48, FX_H = 48;   // cell size, pixels

enum FxClip {
    FX_FIREBALL,      // 6 loop: flickering ball, white core, flames trailing left
    FX_FIREBALL_HIT,  // 5: white flash, burst with rays, broken ring, embers and smoke
    FX_SLASH,         // 4: sword arc smear (in front of a hero facing right)
    FX_KICK_IMPACT,   // 4: star burst, then dust kicked up
    FX_HIT_SPARK,     // 3: small white/yellow spark
    FX_DUST,          // 5: footstep / landing puff on the ground
    FX_FROST,         // 5: ice shards burst out, crack, glitter away
    FX_POISON_CLOUD,  // 6 loop: bubbling green/purple cloud on the ground
    FX_FIRE_LINE,     // 6 loop: ground fire, tiles horizontally
    FX_QUAKE,         // 5: cracks and an expanding ring of rubble (lay flat)
    FX_FLASH,         // 4: radial dawn light (scale up: it should fill the view)
    FX_TELEPORT,      // 5: beam, puff ring, sparkles (rabbit blink)
    FX_REGEN,         // 5: green crosses and sparkles rising (cycles cleanly)
    FX_AURA,          // 6 loop: hollow flame aura around a body, greyscale for tint
    FX_DECOY_POOF,    // 4: smoke poof (a decoy vanishing)
    FX_HEAL_HEART,    // 4: a heart pops up and floats away
    FX_COUNT
};

constexpr int FX_CLIP_FRAMES[FX_COUNT] = {6, 5, 4, 4, 3, 5, 5, 6, 6, 5, 4, 5, 5, 6, 4, 4};
constexpr int FX_CLIP_FPS[FX_COUNT]    = {12, 14, 20, 16, 20, 12, 12, 8, 10, 10, 12, 14, 10, 10, 14, 8};
constexpr bool FX_CLIP_LOOPS[FX_COUNT] = {true, false, false, false, false, false, false, true,
                                          true, false, false, false, false, true, false, false};

constexpr int fxClipFrames(int clip) {
    return clip >= 0 && clip < FX_COUNT ? FX_CLIP_FRAMES[clip] : 0;
}
constexpr int fxClipStart(int clip) {
    int s = 0;
    for (int i = 0; i < clip && i < FX_COUNT; ++i) s += FX_CLIP_FRAMES[i];
    return s;
}
constexpr int fxClipFps(int clip) {
    return clip >= 0 && clip < FX_COUNT ? FX_CLIP_FPS[clip] : 10;
}
constexpr bool fxClipLoops(int clip) {
    return clip >= 0 && clip < FX_COUNT && FX_CLIP_LOOPS[clip];
}
constexpr int FX_FRAMES = fxClipStart(FX_COUNT);   // 77
constexpr int FX_SHEET_COLS = 8;
constexpr int FX_SHEET_ROWS = (FX_FRAMES + FX_SHEET_COLS - 1) / FX_SHEET_COLS;

// Linear frame index in the fx sheet.
constexpr int fxFrame(int clip, int frame) { return fxClipStart(clip) + frame; }

// A FX_W x FX_H RGBA8 image, row-major, top row first (not premultiplied).
struct FxCanvas {
    int w = FX_W, h = FX_H;
    std::vector<uint8_t> rgba = std::vector<uint8_t>(static_cast<size_t>(FX_W) * FX_H * 4, 0);
};

// Paint one frame of one clip over a cleared canvas. Out-of-range frames are
// clamped; an unknown clip leaves the canvas clear.
void paintFx(FxCanvas& c, int clip, int frame);

// The whole sheet: FX_SHEET_COLS x FX_SHEET_ROWS cells of FX_W x FX_H, frame i
// at (i % FX_SHEET_COLS, i / FX_SHEET_COLS). Unused cells are clear.
PixelSheet generateFxSheet();

} // namespace cv
