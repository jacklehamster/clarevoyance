// zodiac_sprites2.cpp — animals 6-11 of the zodiac (Horse, Goat, Monkey,
// Rooster, Dog, Pig). See zodiac_sprites.h for the clip table and the contract:
// paint the body only (zodiac_paint.h kit); paintZodiacFrame adds the outline,
// light, hurt flash, power aura and defeat stars.
//
// Stub: returns false, so zodiac_sprites.cpp's simple fallback drawings are used
// until the animated versions land here.
#include "zodiac_sprites.h"
#include "zodiac_paint.h"

namespace cv {

bool paintZodiacFrameB(zpaint::Pix&, int, int, int) { return false; }

} // namespace cv
