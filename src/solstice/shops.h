// shops.h — the shops of the White City that one can enter: what each looks like from the street, and what is inside.
#pragma once
#include <string>
#include "modern.h"
namespace sol {
// The rule (the user's: "y'a certains magasins où on peut pas rentrer"): a front with a sign over it has a door that opens. All the others are homes.
enum Front { HOME = -1, F_CAFE, F_PHOTO, F_HIFI, F_OPTIC, F_BAKERY, F_TOYS, F_DOJO, F_WASH, F_RAMEN, F_HAIR, F_TEA, F_ARCADE, F_CINEMA, F_COUNT };
int streetFront(bool across, int k);                 // the k-th house of the street, on her side or across the road
int squareFront(bool right, int k);                  // the k-th house of the square
bool isShop(const std::string& theme);
int shopDin(const std::string& theme);
void shop(Set& s, st::Builder& b, const std::string& theme);
namespace town {
struct Room { uint32_t wall, low, floor; st::Material under; V3 air; bool dark; };   // the walls, what is under the rail, the floor; the light in the air; no window
void room(Set& s, Builder& b, const Room& r);                                     // four walls, the door and the window on the street
void oldShop(Set& s, Builder& b, const std::string& what);                       // modern.cpp: cafe, photo, hifi
void shopFront(Builder& b, int front, float half);                               // the ground floor
}
const float SHOP_W = 4.6f, SHOP_BACK = -5.2f, SHOP_FRONT = 4.2f, SHOP_H = 3.3f;
}  // namespace sol
