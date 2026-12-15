// mochi_brain.h — what turns the player's words into Mochi's order and words.
//
// Two brains, one interface:
//   - OfflineBrain: keywords (parseWhisper) and lines from the scene's grammar.
//     Always there (the browser build, or a desktop without the Tryll Engine).
//   - BridgeBrain: the Tryll Engine, on-device. The game is started by
//     tools/mochi_bridge (Python, the official Tryll client), which runs the
//     Tryll server and Mochi's agent and talks to the game through the game's
//     stdin/stdout, one JSON object per line ("@mochi " prefix on the way out).
//     A tool call becomes an order; the order's result goes back to the model,
//     which then speaks as Mochi. Falls back to the offline brain while the
//     model is still loading, or if it does not answer in time.
//
// The brain lives OUTSIDE the deterministic simulation: what it produces enters
// the sim as an order at a tick (SimState::game.mochi.orders), so a session —
// with its orders — replays exactly.
#pragma once

#include <memory>
#include <string>

#include "scene.h"
#include "sim.h"

namespace cv {

struct BrainEvent {
    enum Kind { Order, Text, Done, Status } kind = Done;
    MochiOrder order;           // Order
    std::string text;           // Text: words Mochi says (append when `delta`); Status: a status line
    bool delta = false;
};

class MochiBrain {
public:
    virtual ~MochiBrain() {}
    // The player's words, and the moment as Mochi knows it (mochiSituation).
    virtual void ask(const std::string& words, const std::string& situation) = 0;
    // An order was carried out: tell whoever chose it.
    virtual void result(const MochiResult& r) = 0;
    // Give up on the current ask (too slow): later answers to it are ignored.
    virtual void cancel() = 0;
    virtual bool poll(BrainEvent& e) = 0;
    // ZODIAC: ask what the animal does next (Tryll only; offline animals follow their own pattern).
    virtual void askAnimal(const std::string& animal, const std::string& situation) { (void)animal; (void)situation; }
    virtual bool live() const { return false; }
    // "Tryll Engine" / "offline words".
    virtual std::string name() const = 0;
};

std::unique_ptr<MochiBrain> makeOfflineBrain(const Scene* scene, const SimState* state);
// The Tryll bridge, when the game was started by it (CV_MOCHI_BRIDGE=1);
// otherwise null.
std::unique_ptr<MochiBrain> makeBridgeBrain(const Scene* scene, const SimState* state);

} // namespace cv
