// game.h — the RPG: Clare, her foresight, the creatures, the villagers.
//
// This is the game a scene with a "game" block plays (src/levels/game.json):
//
//   - The world is generated as you walk (worldgen.h): as the player nears a
//     region, its site's people, creatures and treasure are spawned; far
//     behind, they are dropped. Only what was taken for good is remembered.
//   - Creatures fight the one way the game is about: they notice you, close
//     in, WIND UP, then LUNGE along a straight line. Only lunges hurt.
//   - Clare's foresight shows each creature's SHIM — a translucent copy of it
//     where it will be a moment from now. The shim is a real forecast: the
//     creature's own AI, copied and run ahead with the player held still.
//     Every Echo Shard found sharpens it (further ahead, more solid; at II the
//     landing spot of a coming lunge is marked, at III its path too).
//   - Clare strikes back (SPACE when nobody is there to talk to, or J). A
//     creature dazed after lunging takes double damage.
//   - Villagers talk with words written by a grammar (grammar.h), seeded by
//     who they are: elders let you rest (and wake there if you fall) and point
//     to the nearest ruins; merchants sell heart charms; hermits share lore.
//   - Three shards open the Spire on the north road; inside waits the boss.
//
// All of it runs inside the fixed-tick simulation and is deterministic.
#pragma once

#include <string>
#include <unordered_map>

#include "scene.h"
#include "sim.h"

namespace cv {

constexpr const char* ACT_ATTACK = "attack";

// Parse the scene's "game" block.
bool readGameConfig(const JsonValue& v, int sheetCount, GameConfig& out, std::string& error);

// True while the player's movement is suspended (title screen, fallen, the end).
bool gameBlocksInput(const SimState& state);

// One tick of the RPG. `talking`: a conversation is open; `interactUsed`: the
// interact action already started one this tick.
void stepGame(const Scene& scene, SimState& state, const ResolvedActions& actions,
              bool talking, bool interactUsed,
              const std::unordered_map<EntityId, Vec3>& positions, Diff& out);

// Write the conversation a generated person ("gen:<role>") has with Clare now.
bool writeDialogue(const Scene& scene, const SimState& state, EntityId partner,
                   const std::string& role, Dialogue& out);

// Called when the player picks something up (sound, sparkle, consequences).
void onPickup(const Scene& scene, SimState& state, const Interactable& what,
              Vec3 where, Diff& out);

int foresightTier(const Scene& scene, const SimState& state);
int maxHp(const Scene& scene, const SimState& state);

// The creature's future: its AI copied and stepped `ticks` ticks past `tick`
// with the player held at `player`. What the shim shows.
struct Forecast {
    Vec3 pos = {0, 0, 0};
    Instance inst;
    bool lunge = false;             // a lunge starts or runs within the horizon
    Vec3 lungeFrom = {0, 0, 0}, lungeTo = {0, 0, 0};
};
Forecast forecastEnemy(const Scene& scene, const EnemyAI& ai, const Instance& inst,
                       Vec3 player, uint64_t tick, int ticks);

// Advance one creature by one tick (pure: the same in the forecast and for
// real). Returns event bits (ENEMY_*).
constexpr uint32_t ENEMY_WINDUP = 1, ENEMY_LUNGE = 2, ENEMY_NOTICED = 4, ENEMY_BLINK = 8;
uint32_t stepEnemyCore(const Scene& scene, EnemyAI& ai, Instance& inst, Vec3 player, uint64_t tick);

// ZODIAC: the animal in the room, as a language model would pilot it.
// Its name for the bridge ("rat" ... "pig", "cat" for Mochi; "" when none).
std::string currentAnimal(const Scene& scene, const SimState& state);
// The fight in words: both sides' health, distance, what it is doing.
std::string animalSituation(const Scene& scene, const SimState& state);
// Put words in its bubble (from the model; presentation only).
void showAnimalLine(const Scene& scene, SimState& state, const std::string& text, Diff& out);

// What a player would see and know right now, as text (the playtest harness).
std::string describeForPlayer(const Scene& scene, const SimState& state);

} // namespace cv
