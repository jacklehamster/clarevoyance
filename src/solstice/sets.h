// sets.h — the places of the game: geometry, lights, weather and walls.
#pragma once
#include <string>
#include <vector>
#include "../stage/build.h"
#include "sim.h"
namespace sol {
enum SetId { SET_PLAZA, SET_ROAD, SET_COURT, SET_LAKE, SET_BRIDGE, SET_MIRRORS, SET_NORTH, SET_HOOP, SET_LAB, SET_CITY, SET_ORCHARD, SET_COUNT };
struct Solid { float x, z, r; bool low = false; };   // low: a leap goes over it, and so do blows, arrows and everybody else
struct Set {
    int mesh = -1;
    st::Frame look;                       // sky, ambient, moon, fog, snow, grade: copied into every frame
    std::vector<st::Light> lights;
    std::vector<Solid> solids;
    std::vector<Lane> lanes;              // the ribbons of ground of a place off the road (regions.h); empty: the rectangle or the disc
    float x0 = -8, x1 = 8, z0 = -8, z1 = 8;   // walkable rectangle
    float round = 0;                      // or a disc of this radius around the origin
    bool snow = true;                     // the ground keeps footprints
};
void street(Set& s, st::Builder& b); void ward(Set& s, st::Builder& b); void shop(Set& s, st::Builder& b, const std::string& what);   // modern.cpp: the other world (what: cafe, photo, hifi)
// `dream`: the plaza as Clare dreams it, the lab as the Doctor shows it. Reuses mesh slot `mesh`.
Set buildSet(int id, bool dream, int mesh);
}  // namespace sol
