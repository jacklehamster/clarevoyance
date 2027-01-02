// whale.h — see whale.cpp.
#pragma once
#include "../stage/gfx.h"
namespace sol { void whaleDraw(st::Frame& f, st::V3 at, float yaw, float size, float alpha, double now, float bank = 0); float whaleMiddle(float size); st::V3 whaleBack(st::V3 at, float yaw, float size, double now, float bank, float u, float side); }   // whaleBack: a place on her back, `side` radians from the top
