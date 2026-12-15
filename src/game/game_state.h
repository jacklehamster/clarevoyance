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

// One of the twelve zodiac rooms: an animal with its own way of fighting.
// `power` names its signature trick (decoys, armour, stealth, teleport, fire,
// poison, speed, quake, throw, flash, pack, regen) — see game.cpp, "Rooms".
struct RoomDef {
    std::string name;           // "Rat"
    std::string power;
    std::string persona;        // how it talks (for the language model)
    EnemyKind kind;             // hp here is in whole hits; the sim counts tenths
    int variant = 0;            // creature sprite
    Vec4 tint = {1, 1, 1, 1};
};

struct GameConfig {
    bool enabled = false;
    bool rooms = false;          // the zodiac game: a hub and twelve rooms
    std::vector<RoomDef> roomDefs;
    float hubX = 11.5f, hubZ = 11.5f;         // hub centre (hero start)
    float arenaX = 80.5f, arenaZ = 11.0f;     // arena centre (the animal starts here)
    float arenaEntryZ = 17.5f, arenaExitZ = 3.6f;
    int  peopleSheet = 0, creatureSheet = 0, propSheet = 0, zodiacSheet = -1, heroSheet = -1, mochiSheet = -1, fxSheet = -1, roomsSheet = -1, ambientSheet = -1;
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
    uint64_t frozenUntil = 0;       // Mochi's frost: held still (and dazed) until then
    int      room = -1;             // zodiac animal (index into roomDefs), -1 = none
    bool     minion = false;        // a decoy or a pup: not needed to clear the room
    uint64_t powerAt = 0;           // when its power may fire next
    uint64_t lastHit = 0;
    bool     wasLunging = false;
    bool     split = false;         // the rat already split once more
    uint64_t retreatUntil = 0;      // a chosen move (Tryll): backing off until then
    bool     feint = false;         // a chosen move: this wind-up is a bluff
};

// A patch of fire or poison left on the floor (a segment a→b, radius r).
struct Hazard {
    Vec3 a = {0, 0, 0}, b = {0, 0, 0};
    float r = 0.5f;
    uint64_t until = 0;
};

// Something flying in a straight line: Clare's fireball or a thrown fruit.
struct Bolt {
    EntityId id = 0;
    Vec3 pos = {0, 0, 0}, vel = {0, 0, 0};
    uint64_t until = 0;
    bool hostile = false;           // thrown at Clare (else hers)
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

// --- Mochi, the cat wizard (the companion the player talks to) ------------------
// The player whispers to Mochi in words; a language model (Tryll Engine, through
// the bridge) or the offline word-matcher turns the words into ONE order, which
// enters the simulation like a key press would: at a tick, recorded, replayable.
struct MochiOrder {
    std::string tool;               // foresee, freeze, lure, guide, fetch, heal, scout
    std::string arg;                // freeze: nearest|all; guide: shard|village|spire|home|merchant
    std::string callId;             // the model's call id (echoed back with the result)
};
struct MochiResult {
    std::string callId, tool;
    bool ok = false;
    std::string text;               // what happened, in words (the model reads this)
};
struct MochiState {
    EntityId id = 0, shadow = 0;
    Vec3 trail = {0, 0, 1};         // the way Clare last walked (Mochi keeps behind)
    int  magic = 3;                 // stars; orders cost some
    uint64_t nextStar = 0;          // when the next star comes back
    uint64_t sightUntil = 0;        // lending Clare his sight
    uint64_t lureUntil = 0;         // drawing the creatures to himself
    Vec3 lureAt = {0, 0, 0};
    uint64_t guideUntil = 0;        // running ahead toward guideTo
    Vec3 guideTo = {0, 0, 0};
    uint64_t nextPaw = 0;
    uint64_t castUntil = 0;         // the casting pose shows until then
    int pose = -1;                  // which picture is up (PROP_MOCHI…)
    bool facingLeft = false;
    std::vector<MochiOrder> orders;     // waiting for the next tick
    std::vector<MochiResult> results;   // done, for the brain to hear
    int ordersDone = 0;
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
    MochiState mochi;

    // The zodiac rooms.
    int room = -1;                  // the animal whose room Clare is in, -1 = the hub
    uint32_t cleared = 0;           // bit per animal beaten
    bool roomWon = false;           // this room's animal is down: the exit is open
    std::vector<EntityId> doors;    // the hub's twelve doors (and their statues after)
    EntityId exitDoor = 0;
    std::vector<EntityId> decor;    // the current room's dressing (floor, walls, props)
    int nearDoor = -1;              // the hub door Clare stands at (for the hint)
    std::vector<Hazard> hazards;
    std::vector<Bolt> bolts;
    uint64_t fireReady = 0;
    uint64_t blindUntil = 0;        // the Rooster's dawn flash: no shims until then
    uint64_t sayUntil = 0;          // the animal's speech bubble
    std::string sayText;            // what it said last (for the harness and the bridge)
    uint64_t saySeq = 0;            // bumps on every new line
    bool saidLow = false;
};

} // namespace cv
