// people.h - the colours of the people of the white city (chapter 8): skin, hair, coat, and what is on their head or ears.
// Nine bodies are painted (tools/bake: citya..citye, ...) and more than seventy people live there: the sheet is the same, the
// colours are theirs (st::Dye). The user asked for people from everywhere, there above all. One line for each; a 0 keeps
// what the sheet has. tools/faces/folk.py READS THIS FILE, so that a face and its body are always the same person:
// after a change, `python3 tools/faces/relief.py NAME`.
#pragma once
namespace sol {
struct Person { const char* name; unsigned skin, hair, coat, extra; };
static const Person PEOPLE[] = {
    // from East Asia
    {"han", 0xe6c09a, 0x3a3634, 0, 0}, {"sensei", 0xd8ac80, 0x5e5a56, 0, 0}, {"pupil", 0xecc8a2, 0x141114, 0, 0}, {"pupil2", 0xe2b88e, 0x141114, 0, 0}, {"parent", 0xeac6a0, 0x171214, 0x4c6a86, 0}, {"broth", 0xdcb084, 0x151214, 0, 0},
    {"waitress", 0xeecaa6, 0x161216, 0, 0}, {"folds", 0xdeb48a, 0x4a4644, 0, 0}, {"steeps", 0xe6be96, 0x1c1614, 0, 0}, {"lens", 0xe4bc92, 0x141114, 0, 0}, {"token", 0xd6a87a, 0x141114, 0, 0}, {"writes", 0xecc8a2, 0x141014, 0x3e6a5e, 0},
    {"eater", 0xdeb488, 0x3c3836, 0, 0}, {"eater3", 0xd8ac82, 0, 0x6a7a84, 0x3c4650}, {"icekid", 0xeecaa4, 0x141114, 0xc8583c, 0x141114}, {"draws", 0xe8c098, 0x141014, 0xd0a040, 0x141014}, {"filmb", 0xeac49c, 0x141114, 0x7a5a8c, 0}, {"walker", 0xe0b68c, 0x141114, 0, 0},
    // from South Asia
    {"guide", 0xa8744e, 0, 0, 0}, {"glacier", 0xa06c46, 0x14100e, 0, 0}, {"fruit", 0xa8744a, 0x120e0e, 0x8a6a30, 0x120e0e}, {"ducks", 0xb07e56, 0, 0x5c6e58, 0x34402e}, {"lovers", 0x9c6844, 0x120e0e, 0, 0}, {"dino", 0xb4825a, 0x18110e, 0x5a7ab0, 0x18110e},
    // black
    {"child", 0x7c5034, 0, 0, 0}, {"champ", 0x8a5a3a, 0, 0x54468c, 0}, {"clerk", 0x6e452c, 0, 0x3a4a5e, 0}, {"waiting2", 0x94623e, 0, 0x9a8a6a, 0x14100e}, {"slurp", 0x7e5236, 0, 0xa84438, 0x14100e}, {"ballgame", 0x86583a, 0, 0xd08a30, 0x14100e}, {"mum", 0x744a30, 0x120e0e, 0, 0}, {"runs", 0x7a4e32, 0, 0xc05a80, 0x14100e},
    {"wants", 0x9a6a46, 0, 0xc86a8c, 0x14100e}, {"hosts", 0x744a30, 0x120e0e, 0, 0}, {"early", 0x805436, 0, 0x7a4a3c, 0x3c2620}, {"torch", 0x7a4e34, 0x120e0e, 0x7a2434, 0}, {"scissors", 0x8c5c3c, 0x120e0e, 0x3c7a80, 0}, {"stroll", 0x7a4e34, 0x120e0e, 0, 0},
    // from Latin America, from the Maghreb, or from both at once
    {"cook", 0xc8946a, 0x1e1412, 0, 0}, {"wheelman", 0xc08a60, 0x17110f, 0, 0}, {"squint", 0xc4906a, 0x2a1a12, 0x4a7a9a, 0x2a1a12}, {"popcorn", 0xb8845a, 0x24160f, 0xc88a3a, 0}, {"owner", 0xb07a54, 0, 0x5a6a4a, 0}, {"buyer", 0xba845a, 0x17110f, 0, 0},
    // from here
    {"boy", 0xf0cbb0, 0x9a5228, 0x3e6a9a, 0x9a5228}, {"castle", 0xf0ccb0, 0xc09a50, 0x5a9a8a, 0xc09a50}, {"walks", 0xecc8ac, 0x6a3a1c, 0x4a5a80, 0},
    // those who go by in the street, and who say hello there
    {"treat", 0x8a5a3c, 0x14100e, 0x2f8a94, 0x14100e}, {"seller", 0xecc8ac, 0x6a3a1c, 0, 0}, {"elder", 0xe0ba9e, 0, 0, 0}, {"lady", 0xb47c56, 0x1c1210, 0x4a6a58, 0}, {"lady2", 0xb47c56, 0x241613, 0, 0}, {"hurried", 0xdcac8a, 0x46301e, 0, 0}, {"man2", 0xd0a07c, 0x2a1a12, 0x6a5a48, 0},
    {"postie", 0xf0ccb4, 0xa8542c, 0x2a4a8a, 0}, {"phones", 0xe6bc92, 0x141114, 0xc85a7a, 0x141114}, {"leash", 0x7a4e34, 0x120e0e, 0x5a6e44, 0}, {"offduty", 0x86583a, 0x120e0e, 0, 0}, {"crossword", 0xb07e56, 0, 0x4a5262, 0x30343c}, {"sponge", 0xecc6a8, 0xb07a34, 0xd0a83c, 0xb07a34},
    // a whole life (life.txt): the child, the same one grown up, and Tom, whose school bag had been lost
    {"lou", 0x9a6844, 0x1c1210, 0xd8b040, 0x1c1210}, {"loug", 0x9a6844, 0x1c1210, 0xb0802c, 0}, {"tom", 0xf0cbb0, 0x9a5228, 0, 0},
    // the one who plays on the television of the hifi shop (relay.cpp): only his face is ever seen
    {"streams", 0xd8a880, 0x2f7f8c, 0x6a4a9c, 0},
    {"tourist", 0xe8c098, 0x141114, 0xb06a34, 0}, {"brolly", 0xe8c4a8, 0x8a8680, 0x34404e, 0},
};
}
