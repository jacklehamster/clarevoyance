// regions.h — sews the places off the main road (src/levels/solstice/world.txt).
//
// A place is a list of ribbons of ground (Lane) and a list of props; its theme says
// the light, the stitch of the ground and what grows beside the path. Whatever grows
// is lower the nearer it stands to the path, so that Clare is seen from all four
// directions, whichever way the camera is turned.
#pragma once
#include <string>
#include "sets.h"
#include "sim.h"
#include "../stage/build.h"
namespace sol {
const float REEL_H = .72f;   // the stand on which the Haberdasher shows what she has
struct Prop { std::string kind; float x = 0, z = 0, yaw = 0, s = 1; };   // yaw in radians, s: a size
bool knownTheme(const std::string& theme);
bool knownProp(const std::string& kind);
float tarnLand(float x, float z); float tarnGround(float x, float z, float bank); void tarn(Set& s, st::Builder& b, int seed);   // tarn.cpp: the great lake
void seep(Set& s, st::Builder& b, int seed); bool seepProp(Set& s, st::Builder& b, const std::string& kind, st::V3 p, float yaw, float k);   // seep.cpp: the red river under the city
void rime(Set& s, st::Builder& b, int seed); bool rimeProp(Set& s, st::Builder& b, const std::string& kind, st::V3 p, float yaw, float k);   // rime.cpp: the road to the lake
bool saluteProp(Set& s, st::Builder& b, const std::string& kind, st::V3 p, float yaw);   // salute.cpp
bool scareProp(Set& s, st::Builder& b, const std::string& kind, st::V3 p);   // scarecrow.cpp
bool millProp(Set& s, st::Builder& b, const std::string& kind, st::V3 p, float yaw, float k);   // mill.cpp
float maizeGround(float x, float z); void maize(Set& s, st::Builder& b, int seed); bool maizeProp(Set& s, st::Builder& b, const std::string& kind, st::V3 p, float yaw, float k);   // maize.cpp: the great field
float craterGround(float d, float L, float bank); void crater(Set& s, st::Builder& b, const std::vector<Lane>& pools, int seed); bool craterProp(st::Builder& b, const std::string& kind, st::V3 p, float yaw, float k); int lavaBoulder();   // lava.cpp: the mountain that burns
float cragGround(const std::vector<Lane>& lanes, float x, float z, float d, bool crest, int seed); void cragDye(st::Builder& b, size_t from, const std::function<float(float, float)>& out); void crag(Set& s, st::Builder& b, bool crest, int seed); void cragRock(st::Builder& b, st::V3 p, float R, float H, int seed); bool cragProp(st::Builder& b, const std::string& kind, st::V3 p, float yaw, float k);   // crag.cpp: the striped mountain
st::V3 cragLayer(st::V3 p, float thick); void aloft(Set& s, st::Builder& b);   // flight.cpp: the land seen from the back of the whale
bool detailProp(Set& s, st::Builder& b, const std::string& kind, st::V3 p, float yaw, float k);   // details.cpp
Set  buildRegion(const std::string& theme, const std::vector<Lane>& lanes, const std::vector<Prop>& props, int seed, int mesh);
// The small things a place may hold; drawn one by one, since they move or vanish.
enum ThingMesh { TM_GATE, TM_BELL, TM_SLAB, TM_CRACK, TM_THREAD, TM_FLAG, TM_SWORD, TM_BOMBS, TM_BOOTS, TM_HEART, TM_EYE, TM_CORD, TM_BLOOM, TM_JAW, TM_SPOOL, TM_SLIT, TM_NEEDLE, TM_KNOT, TM_HAND, TM_LOG, TM_RIP, TM_WIRE, TM_DYE, TM_STRIDER, TM_LIMB, TM_THIMBLE, TM_SNOWBALL, TM_SLEEPER, TM_ORB, TM_HULL, TM_SHANK, TM_FOOT, TM_SCALES, TM_DRAKE, TM_DRAKEJAW, TM_COLLAR, TM_WING, TM_WINGTIP, TM_CLAW, TM_LINK, TM_BEAM, TM_BIRD, TM_BIRDWING, TM_TEMARI, TM_WHEEL, TM_CROWN, TM_DISH, TM_BOWL, TM_TAPER, TM_LOAF, TM_APPLE, TM_JUG, TM_SPOON, TM_SHOOT, TM_RAM, TM_BEAD, TM_SNOWCAP, TM_LEAF, TM_SLAT, TM_ROLLER, TM_HOUSING, TM_PLATEN, TM_GEAR, TM_COAT, TM_POP0, TM_POP1, TM_POP2, TM_STITCHER, TM_COUNT };   // from TM_LOG to TM_DYE: a metre of it. The last ones: what lives on the way to the mountain
int  thingMesh(int which);              // built the first time it is asked for
}  // namespace sol
