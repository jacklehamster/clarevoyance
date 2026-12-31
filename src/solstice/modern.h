// modern.h — what the White City is built with (modern.cpp makes it; city.cpp builds the rest of the town with it).
#pragma once
#include <vector>
#include "sets.h"
namespace sol {
namespace town {
using st::Builder; using st::M4; using st::Mat; using st::V3;
const float CROSS_Z = -11, ROAD_MID = 1.6f;                                                  // the crossing of the street
const V3 LAMP[2] = {{-2.0f, 0, -13.0f}, {5.15f, 0, -9.0f}};                 // the two lamps of the crossing, one for each way
const int CARS = 14;                                                       // that go round in the street
struct Hole { float x0, y0, x1, y1; };
struct Ring { float z, y, hx, hy; };
Mat mt(uint32_t c, st::Material m = st::M_MATT, float emit = 0);
void pane(Builder& b, float x0, float y0, float x1, float y1, float z, const Mat& m);
void opening(Builder& b, Hole wall, Hole h, float deep, const Mat& w, const Mat& side);          // a wall with a hole in it
void frame(Builder& b, Hole h, float z, float t, const Mat& m, int across, int up);
void loft(Builder& b, const std::vector<Ring>& r, float round, const Mat& m, int n = 20);         // a skin over rounded rectangles
void sign(Builder& b, const char* w, float cx, float y, float h, float z, const Mat& m);          // capital letters
void bend(Builder& b, V3 a, V3 mid, V3 z, float r, const Mat& m, int n = 6);
void car(Builder& b, V3 p, bool away, uint32_t col);
void tree(Builder& b, V3 p, int s, uint32_t leaves = 0);                                           // leaves: a colour of their own (a cherry tree in flower)
enum Statue { ST_LADY, ST_LION, ST_READER };
void statue(Builder& b, Statue what, V3 p, float yaw, float k, const Mat& m);                    // tools/statues; k: how many times larger than life
void house(Builder& b, int kind, float half, int front = -1);                                     // its front at z = 0, looking along +z; what is on the ground floor (enum Front in shops.h; -1: people only live there)
void homeFront(Builder& b, int kind, float half, const Mat& wall);
void tv(Builder& b, V3 p, float w, float h, int what, int seed);
void lampPost(Builder& b, V3 p);
void frameOnWall(Builder& b, V3 p, float w, float h, int seed);
void chair(Builder& b, V3 p, float yaw, const Mat& wood, const Mat& steel);
void cup(Builder& b, V3 p, const Mat& m);
void roundTable(Set& s, Builder& b, V3 p, const Mat& top, const Mat& steel, const Mat& wood);
void counter(Set& s, Builder& b, float x0, float x1, float z, const Mat& front, const Mat& top);
}  // namespace town
bool inTown(const std::string& theme);                                      // city.cpp: the places of the White City
void balloonsDraw(st::Frame& f, double now);
void townPlace(Set& s, st::Builder& b, const std::string& theme);
void wires(Set& s, st::Builder& b);                                         // what is behind the crack
float standsAt(const std::string& theme, float x, float z);                 // how high the ground is there: the beach, the ramp of the museum
float shoreAt(float z);                                                     // how deep the sand is there, on the beach
}  // namespace sol
