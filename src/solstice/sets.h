// sets.h — the places of the game: geometry, lights, weather and walls.
#pragma once
#include <string>
#include <vector>
#include "../stage/build.h"
#include "sim.h"
namespace sol {
enum SetId { SET_PLAZA, SET_ROAD, SET_COURT, SET_LAKE, SET_BRIDGE, SET_MIRRORS, SET_NORTH, SET_HOOP, SET_LAB, SET_CITY, SET_ORCHARD, SET_WIRES, SET_TILL, SET_COUNT };
struct Piece { int solid = -1, wire = -1; st::V3 at, spin; float when = 0; };   // a piece of a world that can fall: its mesh, its edges, its middle, how it tumbles, how many seconds after the first one
struct Solid { float x, z, r; bool low = false; };   // low: a leap goes over it, and so do blows, arrows and everybody else
struct Car { float at, v; uint8_t lane, col; };   // of the street: where its middle is, how fast it goes, which way, what colour (city.cpp)
struct Set {
    float ceil = 0;                                       // the height of a ceiling that is really there (0: none is drawn)
    int mesh = -1;
    st::Frame look;                       // sky, ambient, moon, fog, snow, grade: copied into every frame
    std::vector<st::Light> lights;
    std::vector<Solid> solids;
    std::vector<Lane> lanes;              // the ribbons of ground of a place off the road (regions.h); empty: the rectangle or the disc
    float x0 = -8, x1 = 8, z0 = -8, z1 = 8;   // walkable rectangle
    float round = 0;                      // or a disc of this radius around the origin
    bool snow = true;                     // the ground keeps footprints
    int cars = -1;                        // the street: its first solid of a car, three for each
    int wire = -1; std::vector<Piece> pieces;   // edges only; what is still standing (city.cpp)
};
void street(Set& s, st::Builder& b); void ward(Set& s, st::Builder& b, bool night = false);   // modern.cpp (the shops: shops.h): the other world (what: cafe, photo, hifi)
// `dream`: the plaza as Clare dreams it, the lab as the Doctor shows it. Reuses mesh slot `mesh`.
Set buildSet(int id, bool dream, int mesh);
const st::V3 LATE_SEAT{1.50f, 0, -8.42f}; const float LATE_TURN = -.90f;   // the chair where he sits down there, and which way it is turned
Set lateWard();                                           // the ward at night, two beds side by side (late.cpp)
}  // namespace sol
