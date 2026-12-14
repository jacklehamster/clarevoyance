// mochi.h — Mochi, the cat wizard who walks with Clare.
//
// The player talks to Mochi in their own words (T opens the whisper box; time
// stands still while Clare whispers). Words become ONE order from a small set of
// spells — the same set whether a language model chose it (the Tryll Engine,
// through tools/mochi_bridge) or the offline word-matcher below did:
//
//   foresee           lend Clare his sight: her shims show the most of the future
//   freeze nearest|all  frost on creatures: held still and dazed (strike them now)
//   lure              draw the creatures to himself for a while
//   guide <place>     run ahead and leave glowing paw prints (shard, village,
//                     merchant, elder, spire, home)
//   fetch             bring the coins and hearts lying near
//   heal              a purr that mends one heart
//   scout             say what is around (no magic needed)
//
// Spells cost Mochi's magic (three stars that come back slowly), so asking well
// and at the right moment is the game. An order enters the simulation like a key
// press: at a tick, in the SimState, so a session replays the same.
#pragma once

#include <string>

#include "scene.h"
#include "sim.h"

namespace cv {

// --- Words -------------------------------------------------------------------------
// The offline understanding: keywords → an order (tool "" = Mochi just answers).
MochiOrder parseWhisper(const std::string& text);
// Is this a spell Mochi knows (with a valid argument)? Normalises `arg` in place.
bool mochiKnows(const std::string& tool, std::string& arg);
// Mochi's own words for a result, or a reply to small talk, when no model writes
// them (from the scene's grammar; `seed` varies the wording).
std::string mochiLine(const Scene& scene, const SimState& state, const MochiResult& r, uint64_t seed);
std::string mochiChat(const Scene& scene, const SimState& state, const std::string& text, uint64_t seed);
// What Mochi knows of the moment, in plain words — the model reads it each turn.
std::string mochiSituation(const Scene& scene, const SimState& state);

// --- The simulation ----------------------------------------------------------------
// One tick: carry out queued orders, move Mochi, bring his magic back.
void stepMochi(const Scene& scene, SimState& state, Vec3 hero, bool alive, Diff& out);
// The foresight Clare sees with now (her shards, or Mochi's lent sight).
int sightTier(const Scene& scene, const SimState& state);
// Where a creature at `pos` is heading for: Clare, or Mochi while he lures.
Vec3 creatureTarget(const SimState& state, Vec3 pos, Vec3 hero);
// A lunge reached Mochi while he lured: he vanishes in smoke and is back by Clare.
bool mochiStruck(const Scene& scene, SimState& state, Vec3 lungePos, float reach, Diff& out);
Vec3 mochiPos(const SimState& state);

// --- On screen (presentation; drawn into the overlay) ------------------------------
void showWhisperBox(const Scene& scene, SimState& state, const std::string& typed, bool waiting,
                    uint64_t frame, Diff& out);
void hideWhisperBox(SimState& state, Diff& out);
// `spell`: the spell he cast for it, shown on the bubble ("freeze (all)"); may be empty.
void showMochiSpeech(const Scene& scene, SimState& state, const std::string& text,
                     const std::string& spell, Diff& out);
void hideMochiSpeech(SimState& state, Diff& out);
void showMochiStatus(const Scene& scene, SimState& state, const std::string& status, Diff& out);

} // namespace cv
