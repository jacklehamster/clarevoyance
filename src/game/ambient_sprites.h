// ambient_sprites.h — small "the room is alive" details for the ZODIAC rooms:
// mice, flies, fireflies, smoke wisps, snowflakes, swaying charms, dust motes…
// Painted by code like the other sheets (no image file), deterministic (integer
// hashes from rng.h, polynomial sine — no libm trig).
//
// These are DECORATION, never gameplay: every sprite is small (8–20 px inside a
// 48×48 cell), muted, without the dark INK outline that characters, enemies and
// pickups have, so nothing reads as something to fight or collect.
//
// Conventions:
//  - AMB_W × AMB_H cells (48×48). Ground things stand on the bottom rows
//    (billboard with offset.y = size/2); "flat" things are drawn from above
//    (lay them on the floor like a floor tile); "wall" things hang from the top
//    of the cell (put the quad on a wall face); "air" things float mid-cell.
//  - Movement (a fly's loop, a falling snowflake, a rising ember) is baked into
//    the frames: an instance just cycles its clip on the GPU, nothing moves on
//    the CPU. Every clip loops cleanly.
//
// Sheet layout: frames numbered clip by clip (ambFrame), AMB_SHEET_COLS per row.
// buildRoomAmbience() in ambient.h places them; it is the only user.
#pragma once

#include "sprites.h"   // PixelSheet

#include <cstdint>
#include <vector>

namespace cv {

constexpr int AMB_W = 48, AMB_H = 48;

enum AmbClip {
    AMB_MOUSE,      // 4 ground: grey mouse, nose and tail twitch            (Rat)
    AMB_GRAIN,      // 1 flat: spilled grain                                 (Rat)
    AMB_COBWEB,     // 1 wall: corner cobweb (top-left of the cell)          (Rat)
    AMB_STRAW,      // 1 ground: straw tuft                                  (Ox)
    AMB_FLY,        // 4 air: a fly looping                                  (Ox)
    AMB_PUDDLE,     // 4 flat: puddle, a glint wandering on it               (Ox)
    AMB_LEAVES,     // 1 flat: fallen bamboo leaves                          (Tiger)
    AMB_BUTTERFLY,  // 6 air: butterfly flapping, bobbing                    (Tiger)
    AMB_FIREFLY,    // 6 air: two fireflies pulsing                          (Rabbit)
    AMB_CLOVER,     // 1 flat: clover patch                                  (Rabbit)
    AMB_MOONGLINT,  // 4 flat: moon reflection shimmering                    (Rabbit)
    AMB_SMOKE,      // 6 ground: incense stick, smoke curling up             (Dragon)
    AMB_EMBERS,     // 6 air: sparks rising                                  (Dragon)
    AMB_PETALS,     // 1 flat: red petals                                    (Dragon)
    AMB_DRAGONFLY,  // 4 air: dragonfly hovering                             (Snake)
    AMB_RIPPLE,     // 6 flat: a ring widening                               (Snake)
    AMB_MIST,       // 6 ground: mist wisp drifting                          (Snake)
    AMB_GRASS,      // 4 ground: grass tuft bending in the wind              (Horse)
    AMB_PENNANT,    // 4 ground: little pennant on a stick, flapping         (Horse)
    AMB_PEBBLES,    // 1 flat: pebbles                                       (Goat)
    AMB_EDELWEISS,  // 1 ground: edelweiss                                   (Goat)
    AMB_SNOW,       // 6 air: snowflakes drifting down                       (Goat)
    AMB_VINE,       // 4 wall: hanging vine swaying                          (Monkey)
    AMB_PEEL,       // 1 flat: banana peel                                   (Monkey)
    AMB_BIRD,       // 4 ground: small bird pecking                          (Monkey)
    AMB_FEATHER,    // 1 flat: feathers                                      (Rooster)
    AMB_SEEDS,      // 1 flat: seeds                                         (Rooster)
    AMB_CHICK,      // 4 ground: chick pecking                               (Rooster)
    AMB_PAWS,       // 1 flat: paw prints                                    (Dog)
    AMB_BONE,       // 1 ground: a bone                                      (Dog)
    AMB_CHARM,      // 4 wall: paper charm swaying on its string             (Dog)
    AMB_MUD,        // 1 flat: mud splats                                    (Pig)
    AMB_APPLE,      // 1 ground: apples                                      (Pig)
    AMB_BEE,        // 4 air: bee buzzing                                    (Pig)
    AMB_DUST,       // 6 air: dust motes twinkling                           (Mochi, hub)
    AMB_PAGE,       // 6 air: a page fluttering down and up                  (Mochi)
    AMB_STAR,       // 4 air: a star twinkling                               (Mochi)
    AMB_TORCH,      // 4 wall: small wall torch flickering                   (hub)
    AMB_BANNER,     // 4 wall: pennant banner swaying                        (hub)
    AMB_BEAM,       // 6 ground: a slanted light beam with motes (translucent) (hub)
    AMB_COUNT
};

constexpr int AMB_CLIP_FRAMES[AMB_COUNT] = {
    4, 1, 1, 1, 4, 4, 1, 6, 6, 1, 4, 6, 6, 1, 4, 6, 6, 4, 4, 1,
    1, 6, 4, 1, 4, 1, 1, 4, 1, 1, 4, 1, 1, 4, 6, 6, 4, 4, 4, 6};
constexpr int AMB_CLIP_FPS[AMB_COUNT] = {
    5, 1, 1, 1, 14, 3, 1, 8, 5, 1, 3, 5, 7, 1, 14, 5, 3, 4, 6, 1,
    1, 4, 3, 1, 4, 1, 1, 4, 1, 1, 3, 1, 1, 14, 3, 4, 3, 10, 3, 3};

constexpr int ambClipFrames(int clip) {
    return clip >= 0 && clip < AMB_COUNT ? AMB_CLIP_FRAMES[clip] : 0;
}
constexpr int ambClipStart(int clip) {
    int s = 0;
    for (int i = 0; i < clip && i < AMB_COUNT; ++i) s += AMB_CLIP_FRAMES[i];
    return s;
}
constexpr int ambClipFps(int clip) {
    return clip >= 0 && clip < AMB_COUNT ? AMB_CLIP_FPS[clip] : 1;
}
constexpr int AMB_FRAMES = ambClipStart(AMB_COUNT);
constexpr int AMB_SHEET_COLS = 8;
constexpr int AMB_SHEET_ROWS = (AMB_FRAMES + AMB_SHEET_COLS - 1) / AMB_SHEET_COLS;
constexpr int ambFrame(int clip, int frame) { return ambClipStart(clip) + frame; }

// One AMB_W × AMB_H RGBA8 frame, row-major, top row first (straight alpha).
struct AmbCanvas {
    int w = AMB_W, h = AMB_H;
    std::vector<uint8_t> rgba = std::vector<uint8_t>(static_cast<size_t>(AMB_W) * AMB_H * 4, 0);
};

void paintAmbient(AmbCanvas& c, int clip, int frame);

// The whole sheet: AMB_SHEET_COLS × AMB_SHEET_ROWS cells; register it as
// {"generate": "ambient", "cols": AMB_SHEET_COLS, "rows": AMB_SHEET_ROWS}.
PixelSheet generateAmbientSheet();

} // namespace cv
