// museum.h — what hangs and stands in the great hall of the museum (museum.cpp).
#pragma once
#include "modern.h"
namespace sol { namespace town {
const int WORKS = 6;                                          // the moon jar, the celadon, the tiger, the cloth of scraps, the rock with whales, the bell
const st::V3 WORK_AT[WORKS] = {{-2.9f, 0, -2.6f}, {2.9f, 0, -2.6f}, {-4.9f, 0, -5.4f}, {4.8f, 0, -5.4f}, {-3.3f, 0, -9.8f}, {3.5f, 0, -9.8f}};   // from the front of the hall
void works(st::Builder& b, float front, float y);             // y: the floor
} }
