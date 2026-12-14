// sprites.h — the game's characters, creatures and props, drawn by code.
//
// There are no character sprite files: at startup the game paints its sprite
// sheets pixel by pixel from seeded parameters, and the engine uploads them
// like any other sheet (Renderer::loadSheetPixels). Every villager gets a face
// of their own — skin, hair, clothes and build are rolled from their variant
// number — and every creature its own body, mirrored from random noise.
//
// Each sheet is a grid: one row per variant, one column per pose. The pose
// tables below are the contract between this file and whoever animates the
// sprites (the scene JSON's clips for the hero, game.cpp for everyone else).
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace cv {

struct PixelSheet {
    int width = 0, height = 0;   // pixels
    int cols = 0, rows = 0;      // cells
    std::vector<uint8_t> rgba;   // width * height * 4
};

// --- People: 32x48 cells, PERSON_POSES per variant ------------------------------
constexpr int PERSON_W = 32, PERSON_H = 48;
enum PersonPose {
    POSE_IDLE0, POSE_IDLE1,
    POSE_WALK0, POSE_WALK1, POSE_WALK2, POSE_WALK3,
    POSE_STRIKE, POSE_HURT, POSE_TALK0, POSE_TALK1,
    PERSON_POSES
};
// Variant ranges by role: who looks like what.
constexpr int PERSON_CLARE = 0;                 // the heroine
constexpr int PERSON_ELDER_FIRST = 1;           // elders: grey hair, robes
constexpr int PERSON_ELDER_COUNT = 7;
constexpr int PERSON_MERCHANT_FIRST = 8;        // merchants: aprons, hats
constexpr int PERSON_MERCHANT_COUNT = 6;
constexpr int PERSON_HERMIT_FIRST = 14;         // hermits: hoods
constexpr int PERSON_HERMIT_COUNT = 4;
constexpr int PERSON_VILLAGER_FIRST = 18;       // everyone else
constexpr int PERSON_VARIANTS = 48;

// --- Creatures: 32x32 cells, CREATURE_POSES per variant -------------------------
constexpr int CREATURE_W = 32, CREATURE_H = 32;
enum CreaturePose {
    CPOSE_IDLE0, CPOSE_IDLE1, CPOSE_MOVE0, CPOSE_MOVE1,
    CPOSE_WINDUP, CPOSE_LUNGE, CPOSE_DAZED, CPOSE_HURT,
    CREATURE_POSES
};
constexpr int CREATURE_VARIANTS = 24;
constexpr int CREATURE_BOSS = 23;               // the last variant wears a crown

// --- Props and effects: 32x32 cells, 8 per row ----------------------------------
constexpr int PROP_W = 32, PROP_H = 32, PROP_COLS = 8, PROP_ROWS = 6;
enum PropCell {
    PROP_COIN = 0,          // 4 frames: spinning
    PROP_SHARD = 4,         // 4 frames: glowing crystal
    PROP_HEART_FULL = 8, PROP_HEART_EMPTY = 9,
    PROP_SHARD_ICON = 10, PROP_SHARD_ICON_EMPTY = 11,
    PROP_CHEST = 12, PROP_CHEST_OPEN = 13,
    PROP_SLASH = 14,        // 3 frames: the strike's arc
    PROP_POOF = 17,         // 4 frames: a puff of smoke
    PROP_SHADOW = 21,       // soft dark ellipse, laid flat under characters
    PROP_RING = 22,         // ground marker: where a lunge will land
    PROP_DOT = 23,          // a trail dot: the path a lunge will take
    PROP_WELL = 24, PROP_STATUE = 25, PROP_GATE = 26, PROP_SIGN = 27,
    PROP_CHARM = 28, PROP_SPARKLE = 29,
    PROP_BEACON = 30,       // 2 frames: the Spire's crystal
    PROP_BRAZIER = 32,      // 2 frames: fire
    PROP_CRATE = 34, PROP_BARREL = 35, PROP_SEERSTONE = 36,
    PROP_HEART_PICKUP = 37,
    // Mochi, the cat wizard (the Tryll companion).
    PROP_MOCHI = 38,        // 4 frames: idle, blink, walk 0, walk 1
    PROP_MOCHI_CAST = 42,   // paw raised, eyes alight
    PROP_MOCHI_NAP = 43,    // curled up: out of magic
    PROP_PAW = 44,          // a glowing paw print (Mochi showing the way)
    PROP_ICE = 45,          // frost over a frozen creature
    PROP_STAR = 46, PROP_STAR_EMPTY = 47,   // Mochi's magic on the HUD
    PROP_CELLS = PROP_COLS * PROP_ROWS
};

// The frame index of a pose of a variant, for sheets laid out row-per-variant.
inline int personFrame(int variant, int pose) { return variant * PERSON_POSES + pose; }
inline int creatureFrame(int variant, int pose) { return variant * CREATURE_POSES + pose; }

PixelSheet generatePeople(uint32_t seed);
PixelSheet generateCreatures(uint32_t seed);
PixelSheet generateProps(uint32_t seed);

// Generate a sheet by name ("people", "creatures", "props"). False if unknown.
bool generateSheet(const std::string& kind, uint32_t seed, PixelSheet& out);

} // namespace cv
