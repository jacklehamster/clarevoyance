// ambient.h — light "alive" dressing for the ZODIAC rooms (ambient_sprites.h):
// a mouse by the Rat's wall, fireflies in the Rabbit's garden, incense smoke in
// the Dragon's temple, snow on the Goat's ledge, torches in the hub…
//
// Only along the walls and in the corners (a band ~1.4 m wide), never in the
// fight's middle, never in front of a door; 7–11 small, muted, non-solid
// instances per room. Animation is GPU frame clips only (each with its own
// phase); nothing to update afterwards. Deterministic: positions come from
// hashKey(seed, room, item).
//
// --- Integration (main game agent) ---------------------------------------------
// 1. src/game/sprites.cpp, generateSheet():
//        #include "ambient_sprites.h"
//        if (kind == "ambient") { out = generateAmbientSheet(); return true; }
// 2. src/levels/game.json: append to "sheets"
//        {"generate": "ambient", "seed": 1, "cols": 8, "rows": 17}
//    and set   "ambientSheet": 11   (its index) next to "roomsSheet".
//    GameConfig (game_state.h): int ambientSheet = -1;  game.cpp config parse:
//        inum("ambientSheet", g.ambientSheet);
// 3. game.cpp, end of dressRoom() — THE one call:
//        for (const Instance& a : buildRoomAmbience(theme, x0, z0, x1 + 1, z1 + 1, 0, scene.game.ambientSheet))
//            g.decor.push_back(addEntity(state, a, 0, out));
//    (#include "ambient.h"). The box is the room's interior in world units
//    (dressRoom's cells x0..x1, z0..z1 → [x0, x1+1] × [z0, z1+1]); walls are
//    assumed `2` high on north/west/east as in dressRoom. A negative sheet, or
//    an unknown room, returns nothing.
// --------------------------------------------------------------------------------
#pragma once

#include "../engine/instance.h"

#include <cstdint>
#include <vector>

namespace cv {

// room: 0..11 animals, 12 Mochi, 13 hub (zodiac_rooms.h). Returned instances
// already carry the sheet, frame clip, tint (the room's light) and placement.
std::vector<Instance> buildRoomAmbience(int room, float minX, float minZ, float maxX, float maxZ,
                                        uint32_t seed, int sheet);

// Same, appending to `out`.
void buildRoomAmbience(int room, float minX, float minZ, float maxX, float maxZ, uint32_t seed,
                       int sheet, std::vector<Instance>& out);

} // namespace cv
