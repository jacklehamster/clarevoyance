// game_state.h — the RPG's data: its tuning (from the scene) and its state
// (inside the SimState). The rules that use them live in game.h.
#pragma once

#include <climits>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "world_state.h"

namespace cv {

// --- Tuning, from the scene's "game" block ---------------------------------------

// A kind of creature. Every one fights the same way — notice the player, close
// in, wind up, lunge — and differs in how fast, how far, how unpredictably.
struct EnemyKind {
    std::string name;
    int   hp = 3;
    float speed = 1.6f;         // walking pace, units/s
    float aggro = 6.5f;         // notices the player within this distance
    float lungeRange = 3.0f;    // starts winding up within this distance
    float lungeDist = 3.6f;     // how far a lunge carries
    float lungeTime = 0.3f;     // seconds the lunge takes
    float windupMin = 0.5f;     // the tell lasts between these (seconds) —
    float windupMax = 0.9f;     //   a wide range is what makes foresight matter
    float recover = 0.9f;       // dazed after a lunge: the moment to strike
    int   damage = 1;
    float scale = 0.85f;        // sprite size
    float radius = 0.32f;       // body, for hits both ways
    int   combo = 1;            // lunges in a row before recovering
    int   coins = 1;            // dropped when beaten (at most)
};

struct GameConfig {
    bool enabled = false;
    int  peopleSheet = 0, creatureSheet = 0, propSheet = 0;
    int  playerHp = 5;
    int  maxCharms = 3;          // each charm: one more heart
    int  charmPrice = 5;         // in coins
    int  shardsToWin = 3;
    // Foresight, by tier (= shards held, capped at 3): how far ahead the shims
    // show, in seconds, and how solid they look.
    float foresight[4] = {0.45f, 0.85f, 1.25f, 1.7f};
    float shimAlpha[4] = {0.22f, 0.32f, 0.42f, 0.52f};
    std::vector<EnemyKind> kinds;   // by toughness: level n picks around kinds[n]
    EnemyKind boss;
};

// --- State, inside the SimState ---------------------------------------------------

enum class Foe : uint8_t { Idle, Chase, Windup, Lunge, Recover, Stagger };

struct EnemyAI {
    int      kind = 0;              // index into GameConfig::kinds; -1 = the boss
    int      variant = 0;           // sprite
    uint64_t key = 0;               // spawn key (stable)
    Foe      state = Foe::Idle;
    uint64_t until = 0;             // tick the current state ends
    uint64_t nextThink = 0;         // tick of the next steering decision
    int      hp = 1;
    int      comboLeft = 0;
    Vec3     home = {0, 0, 0};
    Vec3     lungeFrom = {0, 0, 0};
    Vec3     lungeTo = {0, 0, 0};
    uint64_t rng = 1;               // its own random stream, copied with it
    int      pose = -1;             // sprite pose currently shown
    bool     dirty = false;         // its Instance changed this tick
    bool     roared = false;        // the boss announces itself once
    uint64_t flashUntil = 0;        // hit flash
    EntityId ghost = 0;             // the shim: where it will be
    EntityId marker = 0;            // where a coming lunge lands (foresight II+)
    EntityId trail[3] = {0, 0, 0};  // the lunge's path (foresight III)
    EntityId shadow = 0;
    Vec3     faceDir = {1, 0, 0};   // which way it looks (for mirroring the sprite)
    uint64_t region = 0;            // the region it belongs to (for drops)
};

struct NpcAI {
    std::string role;
    uint64_t key = 0;
    int      variant = 0;
    Vec3     home = {0, 0, 0};
    uint64_t until = 0;             // wanderers: tick of the next decision
    uint64_t rng = 1;
    bool     wanders = false;
    bool     moving = false;
    int      pose = -1;
};

// Something that disappears at a given tick (effects).
struct Timed {
    uint64_t at = 0;
    EntityId id = 0;
};

struct GameState {
    bool started = false;           // past the first tick (hero placed)
    bool title = true;              // the title screen is up
    int  ending = 0;                // 0 not yet, 1 boss down (waiting), 2 epilogue, 3 "The End", 4 done
    uint64_t endingAt = 0;

    int  hp = 5;
    uint64_t invulnUntil = 0;
    uint64_t attackReady = 0;
    uint64_t strikeUntil = 0;
    uint64_t hurtUntil = 0;
    uint64_t deadUntil = 0;         // nonzero while fallen
    Vec3 respawn = {0, 0, 0};
    std::string respawnName;
    int  deaths = 0;
    int  defeated = 0;
    uint64_t nextStep = 0;          // footstep sounds
    uint64_t lastBlink = 0;
    bool blinkOff = false;

    // Sites around the player, spawned: region key → every entity it put up.
    std::map<uint64_t, std::vector<EntityId>> active;
    int regionX = INT_MIN, regionZ = INT_MIN;
    std::map<EntityId, EnemyAI> enemies;
    std::map<EntityId, NpcAI> npcs;
    std::map<EntityId, uint64_t> spawnKeys;   // entity → its spawn key
    std::vector<Timed> fx;
    EntityId heroShadow = 0;

    EntityId gate = 0;              // the Spire's gate, while it stands
    uint64_t combatUntil = 0;       // combat music lingers a little
    uint64_t placeKey = 0;          // the site the player is in (0 = none)
    Mood mood = Mood::Title;
    std::string hudSignature;       // rebuild the HUD only when this changes
    uint64_t startTick = 0, endTick = 0;
};

} // namespace cv
