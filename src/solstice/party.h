// party.h — the party on the seventh floor (party.cpp).
#pragma once
#include "sets.h"
namespace sol {
const float PARTY_BACK = -5.2f, PARTY_HALF = 6;                               // the wall with the film; half the width of the room
void party(Set& s, st::Builder& b);
}
