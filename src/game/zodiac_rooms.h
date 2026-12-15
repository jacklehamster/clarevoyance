// zodiac_rooms.h — the look of each ZODIAC room: atlas tiles + mood colours.
//
// The art lives in art/zodiac_rooms.png, generated (seeded, reproducible) by
// scripts/gen_zodiac_rooms.py. It follows art/terrain.png's conventions:
// 64×64 cells, opaque floor/wall tiles, transparent decor billboards whose foot
// stands on the cell's bottom edge, dark ink outline around decor.
//
// Atlas layout: 16 cols × 10 rows of 64×64 cells (1024×640); flat index =
// row * 16 + col (the renderer's cell index, see setAnimation()).
//
//   Rooms, rows 0..6, two rooms per row, 8 consecutive cells each:
//     room r starts at r * 8
//       +0 floor        +1 floor variant (sprinkle on ~15–25 % of cells)
//       +2 wall side    +3 wall top
//       +4 decor A      +5 decor B        +6 decor C     (billboards)
//       +7 accent floor (a one-off flat detail: trapdoor, medallion, rune circle…)
//     r: 0 Rat 1 Ox 2 Tiger 3 Rabbit 4 Dragon 5 Snake 6 Horse 7 Goat
//        8 Monkey 9 Rooster 10 Dog 11 Pig 12 Mochi 13 Hub
//   Doors, rows 7..9 (cols 13..15 unused): one wall-face panel per animal
//     112 + state * 16 + animal      state: 0 open, 1 sealed, 2 cleared
//     animal: 0..11 zodiac order, 12 = Mochi's thirteenth door
//
// Loading — same as terrain.png, one more entry in the scene's "sheets":
//     {"path": "art/zodiac_rooms.png", "cols": 16, "rows": 10}
// The renderer repacks the cells into one 1024² array layer (16×16 cells max,
// 160 used), so frame indices stay as listed here. art/ is already shipped
// whole: `--preload-file art` for WASM, `cp -r art` into the .app bundle, and
// `Copy-Item art` in .github/workflows/windows.yml — nothing to add there.
//
// Drawing: exactly like Terrain::buildCell — floor = flat quad (pitch -π/2),
// wall = one 1×1 quad per storey per exposed face (use wallTile for every
// storey, wallTopTile on top), decor = makeBillboard at its foot with
// offset.y = size.y/2. Doors are wall faces: put doorTile(...) on the face
// where a hub door stands (scale the quad if a door should be two storeys).
// The wheel medallion (Hub accentTile) reads best as one flat 3×3 quad at the
// hall's centre.
//
// Mood colours (linear 0..1 RGB, suggestions for the game layer):
//   light — multiply into every instance tint of the room (Instance::tint)
//   fog   — far/clear colour, or the "ground" stop of the sky gradient
//   sky   — "zenith"/clear colour behind the arena walls
#pragma once

namespace cv {

constexpr int ZODIAC_ROOMS_COLS = 16;
constexpr int ZODIAC_ROOMS_ROWS = 10;
constexpr const char* ZODIAC_ROOMS_PATH = "art/zodiac_rooms.png";

constexpr int ZODIAC_ROOM_COUNT  = 14;   // 12 animals + Mochi + the hub
constexpr int ZODIAC_ROOM_MOCHI  = 12;
constexpr int ZODIAC_ROOM_HUB    = 13;
constexpr int ZODIAC_DOOR_COUNT  = 13;   // 12 animals + Mochi

enum ZodiacDoorState { ZODIAC_DOOR_OPEN = 0, ZODIAC_DOOR_SEALED = 1, ZODIAC_DOOR_CLEARED = 2 };

constexpr int zodiacRoomCell(int room, int slot) { return room * 8 + slot; }
constexpr int zodiacDoorTile(int animal, int state) { return 112 + state * 16 + animal; }

struct ZodiacRoomTheme {
    const char* name;
    int floorTile, floorTile2, wallTile;
    int decor[3];
    float light[3];
    float fog[3];
    float sky[3];
    int wallTopTile;   // cap of the wall (top face)
    int accentTile;    // one-off flat floor detail
};

#define ZR_ROOM(r) zodiacRoomCell(r, 0), zodiacRoomCell(r, 1), zodiacRoomCell(r, 2), \
                   {zodiacRoomCell(r, 4), zodiacRoomCell(r, 5), zodiacRoomCell(r, 6)}
#define ZR_EXTRA(r) zodiacRoomCell(r, 3), zodiacRoomCell(r, 7)

// Indexed 0..11 animals (zodiac order), 12 Mochi, 13 hub.
//                                               light               fog                 sky
constexpr ZodiacRoomTheme ZODIAC_ROOMS[ZODIAC_ROOM_COUNT] = {
    // Rat — cellar granary: sacks, barrel, grain heap; trapdoor
    {"Rat",     ZR_ROOM(0),  {0.80f, 0.70f, 0.56f}, {0.10f, 0.07f, 0.05f}, {0.06f, 0.04f, 0.03f}, ZR_EXTRA(0)},
    // Ox — paddy field barn: hay bale, yoke, rice sheaf; floor2 = paddy water
    {"Ox",      ZR_ROOM(1),  {1.00f, 0.92f, 0.78f}, {0.70f, 0.62f, 0.48f}, {0.62f, 0.76f, 0.90f}, ZR_EXTRA(1)},
    // Tiger — bamboo forest: bamboo cluster, mossy stone, shoots; claw marks
    {"Tiger",   ZR_ROOM(2),  {0.82f, 0.96f, 0.80f}, {0.20f, 0.32f, 0.20f}, {0.30f, 0.46f, 0.34f}, ZR_EXTRA(2)},
    // Rabbit — moonlit garden: moon lantern, pampas, mochi mortar; moon pond
    {"Rabbit",  ZR_ROOM(3),  {0.70f, 0.78f, 1.00f}, {0.10f, 0.14f, 0.26f}, {0.05f, 0.07f, 0.18f}, ZR_EXTRA(3)},
    // Dragon — red-gold temple: pillar, brazier, incense burner; pearl medallion
    {"Dragon",  ZR_ROOM(4),  {1.00f, 0.86f, 0.72f}, {0.30f, 0.06f, 0.04f}, {0.20f, 0.04f, 0.04f}, ZR_EXTRA(4)},
    // Snake — misty marsh: reeds, water lily, stump; floor2 = murky water
    {"Snake",   ZR_ROOM(5),  {0.78f, 0.88f, 0.80f}, {0.50f, 0.58f, 0.54f}, {0.42f, 0.50f, 0.48f}, ZR_EXTRA(5)},
    // Horse — steppe: wind grass, banner, stone cairn; hoofprints
    {"Horse",   ZR_ROOM(6),  {1.00f, 0.96f, 0.84f}, {0.80f, 0.80f, 0.70f}, {0.50f, 0.70f, 0.95f}, ZR_EXTRA(6)},
    // Goat — mountain ledge: rock, snowy pine, horned cairn; ledge edge
    {"Goat",    ZR_ROOM(7),  {0.94f, 0.97f, 1.00f}, {0.78f, 0.84f, 0.92f}, {0.56f, 0.72f, 0.92f}, ZR_EXTRA(7)},
    // Monkey — jungle ruins: vine column, fruit pile, hanging vines; spiral glyph
    {"Monkey",  ZR_ROOM(8),  {0.86f, 1.00f, 0.80f}, {0.22f, 0.34f, 0.20f}, {0.36f, 0.56f, 0.36f}, ZR_EXTRA(8)},
    // Rooster — sunrise courtyard: sunflower, weathervane, coop; sun paving
    {"Rooster", ZR_ROOM(9),  {1.00f, 0.86f, 0.72f}, {0.96f, 0.70f, 0.52f}, {0.98f, 0.62f, 0.48f}, ZR_EXTRA(9)},
    // Dog — old shrine yard: stone lantern, kennel, red lantern; paw prints
    {"Dog",     ZR_ROOM(10), {0.92f, 0.88f, 0.84f}, {0.46f, 0.44f, 0.48f}, {0.62f, 0.60f, 0.66f}, ZR_EXTRA(10)},
    // Pig — farm & feast: trough, cabbages, bun steamer; floor2 = feast cloth
    {"Pig",     ZR_ROOM(11), {1.00f, 0.94f, 0.84f}, {0.80f, 0.74f, 0.60f}, {0.64f, 0.80f, 0.94f}, ZR_EXTRA(11)},
    // Mochi — starry void library: floating books, rune stone, candle; rune circle
    {"Mochi",   ZR_ROOM(12), {0.72f, 0.70f, 1.00f}, {0.06f, 0.04f, 0.14f}, {0.03f, 0.02f, 0.08f}, ZR_EXTRA(12)},
    // Hub — hall of doors: marble (floor2 = dark inlay ring), brazier, banner,
    // column; accent = zodiac wheel medallion
    {"Hub",     ZR_ROOM(13), {1.00f, 0.94f, 0.84f}, {0.12f, 0.10f, 0.10f}, {0.08f, 0.07f, 0.10f}, ZR_EXTRA(13)},
};

#undef ZR_ROOM
#undef ZR_EXTRA

// Door panel tiles, [animal][state]; animal 12 is Mochi's door.
constexpr int ZODIAC_DOOR_TILES[ZODIAC_DOOR_COUNT][3] = {
    {zodiacDoorTile(0, 0),  zodiacDoorTile(0, 1),  zodiacDoorTile(0, 2)},
    {zodiacDoorTile(1, 0),  zodiacDoorTile(1, 1),  zodiacDoorTile(1, 2)},
    {zodiacDoorTile(2, 0),  zodiacDoorTile(2, 1),  zodiacDoorTile(2, 2)},
    {zodiacDoorTile(3, 0),  zodiacDoorTile(3, 1),  zodiacDoorTile(3, 2)},
    {zodiacDoorTile(4, 0),  zodiacDoorTile(4, 1),  zodiacDoorTile(4, 2)},
    {zodiacDoorTile(5, 0),  zodiacDoorTile(5, 1),  zodiacDoorTile(5, 2)},
    {zodiacDoorTile(6, 0),  zodiacDoorTile(6, 1),  zodiacDoorTile(6, 2)},
    {zodiacDoorTile(7, 0),  zodiacDoorTile(7, 1),  zodiacDoorTile(7, 2)},
    {zodiacDoorTile(8, 0),  zodiacDoorTile(8, 1),  zodiacDoorTile(8, 2)},
    {zodiacDoorTile(9, 0),  zodiacDoorTile(9, 1),  zodiacDoorTile(9, 2)},
    {zodiacDoorTile(10, 0), zodiacDoorTile(10, 1), zodiacDoorTile(10, 2)},
    {zodiacDoorTile(11, 0), zodiacDoorTile(11, 1), zodiacDoorTile(11, 2)},
    {zodiacDoorTile(12, 0), zodiacDoorTile(12, 1), zodiacDoorTile(12, 2)},
};

static_assert(ZODIAC_ROOMS[ZODIAC_ROOM_HUB].accentTile == 111, "atlas layout drifted");
static_assert(ZODIAC_DOOR_TILES[12][2] == 156, "atlas layout drifted");
static_assert(ZODIAC_ROOMS_COLS * ZODIAC_ROOMS_ROWS <= 256, "must fit one 1024² sheet layer");

} // namespace cv
