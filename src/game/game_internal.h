// game_internal.h — helpers game.cpp shares with the other parts of the RPG
// (mochi.cpp). Not an API: these are the game layer's own tools.
#pragma once

#include "game.h"
#include "worldgen.h"

namespace cv {
namespace gi {

float timeAt(uint64_t tick);
uint64_t ticksOf(float seconds);
float dist2D(Vec3 a, Vec3 b);
Vec3 flat(Vec3 v);
void cue(Diff& out, Sfx sfx, Vec3 where, bool positional, float pitch, float gain);
EntityId heroOf(const Scene& scene, const SimState& state);
Vec3 heroPos(const Scene& scene, const SimState& state);
const EnemyKind& kindOf(const GameConfig& g, const EnemyAI& ai);
void setPose(EnemyAI& ai, Instance& inst, int pose, float now);
void setMove(EnemyAI& ai, Instance& inst, Vec3 pos, Vec3 vel, float now);
std::string placeName(const Scene& scene, const Site& site);
EntityId addEntity(SimState& state, const Instance& inst, uint64_t region, Diff& out);
EntityId addShadow(const Scene& scene, SimState& state, EntityId owner, float width,
                   uint64_t region, Diff& out);
Instance propInstance(const Scene& scene, int cell, Vec3 pos, float size, int frames, float fps);
void spawnFx(const Scene& scene, SimState& state, int cell, int frames, float fps, Vec3 pos,
             float size, int ticks, Diff& out);
std::string directionWord(float dx, float dz);
std::string distanceWords(float d);
bool ruinLooted(const SimState& state, const Site& s);

} // namespace gi
} // namespace cv
