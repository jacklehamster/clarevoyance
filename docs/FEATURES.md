# Clarevoyance — Feature Map

Every feature of the game (`src/levels/game.json`, `make play`, the first card on
https://clare.dobuki.net), how a person would check it by playing, and what should happen.
Playtests (human or agent, see [PLAYTEST.md](PLAYTEST.md)) report against these IDs.
Unit tests that cover a feature are named in the last column.

Status of the latest playtest round is kept in the **Verified** column:
✅ passed as a player would see it · ⚠️ works with a concern · ❌ broken · — not yet played.

## ZODIAC (the current game, `src/levels/game.json`)

| ID | Feature | How to check it by playing | Expected | Unit tests | Verified |
|----|---------|----------------------------|----------|------------|----------|
| Z01 | Title | Open the game. | "ZODIAC", tagline, controls, "Made with Tryll Engine". SPACE starts, a short intro follows. | — | ✅ |
| Z02 | Hall of doors | Walk around the hall. | Twelve themed doors (three per wall), each with its animal in front; a hint names the door you stand at; walking in enters its room. Any order. | `test_zodiac_rooms` | ✅ |
| Z03 | One attack key | J or Space near an animal / far from it. | Near: kick or sword cut (10 tenths of damage). Far: a fireball flies at the nearest animal (1 tenth). | — | ✅ |
| Z04 | Animals talk while fighting | Fight any animal. | Lines appear in a bubble at start, when hit, at low health, when it hurts you, on defeat; nothing pauses. | `test_zodiac_rooms` | ✅ |
| Z05 | Twelve powers | Fight each animal. | Rat decoys and splits, Ox armour, Tiger fades while pouncing, Rabbit blinks, Dragon fire lines, Snake venom pools, Horse speed bursts, Goat quake, Monkey throws, Rooster dawn flash (no shims), Dog pack, Pig regenerates. | — | ✅ |
| Z06 | Gifts | Beat an animal, leave through the open door. | Back in the hall; the door shows as cleared; the HUD counts gifts; the gift's effect applies in later rooms. | — | ✅ |
| Z07 | Falling | Lose all hearts in a room. | Only that room starts over (animal whole, Clare full hearts). | — | ✅ |
| Z08 | Mochi, the thirteenth | Beat all twelve (`cheat beaten 4095`). | A door opens in the hall's centre; Mochi borrows four powers and some of his shims lie (a warmer tint); his last line, then the ending, the end screen, SPACE → title. | — | ✅ |
| Z09 | Tryll pilots the animals | Run through `tools/mochi_bridge`. | Status "Animal mind: Tryll Engine"; the model's moves (attack, power, close in, keep away, feint) and words show up in the fight. Offline: scripted. | — | — |

## Starting out

| ID | Feature | How to check it by playing | Expected | Unit tests | Verified |
|----|---------|----------------------------|----------|------------|----------|
| F01 | Title screen | Open the game. | "CLAREVOYANCE", a tagline, "Press SPACE to begin", the controls. Clare cannot walk yet. SPACE starts. | `test_title_and_intro` | — |
| F02 | Introduction | Press SPACE through the opening lines; press SPACE while a line is still typing. | Narration and Clare's lines (her face in the badge), typed out; SPACE finishes a line, then moves on; the window closes after the last line. | `test_title_and_intro` | — |
| F03 | Walking | WASD / arrows. Walk into a wall, a tree, a villager; walk diagonally into a wall. | Camera-relative movement (W = away from the camera). Walls, water, trees, rocks, bushes and people stop her; she slides along walls. Walking animation, footsteps. | `test_collision` | — |
| F04 | Camera | Q / E; V. | Quarter turns, eased (never a snap); W stays "away from the camera" after turning; "Facing …" in the top-right updates. V blends between the 45° top-down view and the low dungeon-crawl view. | `test_rig` | — |
| F05 | Seeing through walls | Walk behind a wall in top-down; in dungeon view, back into a corner. | Top-down: Clare's silhouette shows through the wall. Dungeon view: the camera moves in front of the wall rather than hide her. | — | — |

## The world

| ID | Feature | How to check it by playing | Expected | Unit tests | Verified |
|----|---------|----------------------------|----------|------------|----------|
| F10 | The main road | Walk north from Hearthmere along the road. | A three-wide dirt road winding north (and south) without end. | `test_worldgen` | — |
| F11 | Forks | Follow the road; look for side roads. | Branch roads leave the main road toward ruins, villages and shrines beside it, and reach them. | `test_worldgen` | — |
| F12 | Sites | Visit a village, a ruin, a shrine. | Villages: houses, plaza, well, braziers, people. Ruins: walled rooms joined by doorways, broken walls, braziers, a chest in the deepest room. Shrines: a ring of low stones, a seer stone, a hermit. | `test_worldgen` | — |
| F13 | Place names | Walk into a site. | Its name shows at the top ("Hearthmere", "The Mossy Keep"...). | — | — |
| F14 | The wilds | Leave the road. | Meadow, dunes with cacti, forest; plants and rocks, some blocking. | `test_terrain_procedural` | — |
| F15 | Stable world | Note something odd (a cactus, a ruin's shape), walk far away, come back. | Exactly the same. | `test_terrain_streamer`, `test_worldgen` | — |
| F16 | Endless | Walk far in any direction. | Ground, plants and sites keep coming; nothing breaks. | `test_worldgen` | — |

## People

| ID | Feature | How to check it by playing | Expected | Unit tests | Verified |
|----|---------|----------------------------|----------|------------|----------|
| F20 | Villagers | Watch them in a village. | Each looks different; villagers wander; people turn to face Clare when she comes near. | `test_sprites` | — |
| F21 | Talking | Stand next to someone. | A hint "SPACE: Talk to <name>". SPACE opens a window with their face and name, text typed out with a voice blip. | `test_dialogue_flow` | — |
| F22 | Elders | Talk to an elder; ask each of the four questions on later visits. | First visit: introduction. Every visit: rest (hearts refill, and this is where Clare wakes if she falls), then a choice: shards → a direction and distance to the nearest unplundered ruins; the Spire → how many shards it needs; fighting → a tip; farewell. | `test_elder_and_hints` | — |
| F23 | Hints are true | Follow an elder's or villager's directions. | The ruins are there, roughly that direction and distance. Plundered ruins are no longer suggested. | `test_elder_and_hints` | — |
| F24 | Merchants | Talk to a merchant with and without 5 coins. | Offers a Heart Charm for 5 coins. Without the coins: "not enough". With them: coins go down, one more heart, hearts refilled. After 3 charms: sold out. | `test_merchant` | — |
| F25 | Villagers' words | Talk to several villagers, and to one several times. | Greetings, small talk, lore, hints — varied, readable, never a template gap like "((rule))" or "{name}". | `test_grammar` | — |
| F26 | Hermits | Visit a shrine and talk to the hermit. | Lore, then healing. | — | — |

## Fighting with foresight

| ID | Feature | How to check it by playing | Expected | Unit tests | Verified |
|----|---------|----------------------------|----------|------------|----------|
| F30 | Creatures | Enter ruins. | Each creature looks different; they wander until they notice Clare, then come at her. | `test_sprites`, `test_combat` | — |
| F31 | The tell | Let one come close. | It stops, crouches, its eyes turn red, a rising sound: the wind-up. Then it lunges in a straight line. Afterwards it is dazed for a moment (stars). | `test_forecast_exact` | — |
| F32 | Shims | Watch a creature before and during a wind-up. | A pale blue ghost of the creature shows where it will be a moment from now — during a wind-up, already out along the lunge's line. Standing still, the creature ends up exactly where its ghost was. | `test_forecast_exact` | — |
| F33 | Foresight grows | Compare with 0, 1, 2, 3 shards. | The HUD's "Foresight" goes 0.45 → 0.85 → 1.25 → 1.7 s; the ghost runs further ahead and more solid; at 2 shards a red ring marks where a lunge will land; at 3, dots mark its path. | `test_forecast_exact` | — |
| F34 | Getting hurt | Stand in a lunge's line. | A heart is lost, red flash, hurt sound and pose; Clare blinks and can't be hurt again for about a second. Only lunges hurt. | `test_combat` | — |
| F35 | Striking | SPACE with nobody to talk to, or J, near a creature. | A slash arc in front of Clare, a hit sound and flash on the creature, which is knocked back. A dazed creature takes double damage (a brighter sound). Beaten creatures vanish in a puff and drop coins. | `test_combat` | — |
| F36 | Falling | Lose every heart. | "You fall…", a pause, then Clare wakes where she last rested ("You wake in …") with full hearts. Nothing is lost. | `test_fall_and_wake` | — |

## Mochi, the companion (Tryll Engine)

| ID | Feature | How to check it by playing | Expected | Unit tests | Verified |
|----|---------|----------------------------|----------|------------|----------|
| F40 | Mochi follows | Walk around after the introduction. | A smoke-grey cat trots at Clare's heel, blinks, naps when out of magic; three stars on the HUD are his magic (one back every 7 s). | — | — |
| F41 | Whispering | Press T, type, Enter. | Time stands still while the box is open; "Mochi listens..." while he thinks; his answer appears in a bubble with his portrait. Esc closes the box without quitting. | — | — |
| F42 | Spells | Ask in your own words: freeze / distract / see their attacks / where's a shard / grab the coins / heal me / what's around. | One spell per request: frost dazes creatures (double damage); a lure makes them chase Mochi; foresight jumps to tier 3 for 10 s; glowing paw prints lead to the place; coins and hearts fly to Clare; a heart mended; a spoken report. Out of stars or nothing in reach: he says so and nothing is spent. | — | — |
| F43 | Mochi's mind | Start with `Play Clarevoyance.exe` (Windows). | After consent, a Tryll Engine agent decides (ToolCall node; the game is the tool) and speaks (Generate node). The HUD line "Mochi's mind:" names the model. Without it, plain keywords still work. | — | — |

## Treasure and progress

| ID | Feature | How to check it by playing | Expected | Unit tests | Verified |
|----|---------|----------------------------|----------|------------|----------|
| F40 | Coins | Walk over a coin. | Spinning coin, picked up on touch, "+1 Coin", coin sound, the HUD count goes up. | `test_combat` | — |
| F41 | Hearts | Walk over a red heart in ruins. | One heart back. | — | — |
| F42 | Echo Shards | Reach the chest in a ruin's deepest room. | The chest opens into a shard: a chime, a sparkle, "Echo Shard n/3: you see … s ahead now", a filled shard in the HUD, foresight sharper at once. | `test_shard_and_persistence` | — |
| F43 | Treasure stays taken | Leave the ruin, come back later. | The chest is gone for good; creatures are back (they always come back). | `test_shard_and_persistence` | — |

## The ending

| ID | Feature | How to check it by playing | Expected | Unit tests | Verified |
|----|---------|----------------------------|----------|------------|----------|
| F50 | The Spire | Walk north along the road to its end (about 190 cells from home). | A tall walled tower across the road with an iron gate. Without three shards the gate won't let her through. | `test_spire_and_ending` | — |
| F51 | The gate opens | With three shards. | "The Spire's gate grinds open." and a rumble; the way in is clear. | `test_spire_and_ending` | — |
| F52 | The Hollow Seer | Go in. | A large crowned creature; it roars, then lunges three times in a row before it tires. Beatable by reading its shims. Boss music. | `test_spire_and_ending` | — |
| F53 | Epilogue and THE END | Beat it. | Victory fanfare, the epilogue, then THE END with play time, creatures beaten and falls; SPACE goes back to the world. The boss stays beaten. | `test_spire_and_ending` | — |

## Presentation

| ID | Feature | How to check it by playing | Expected | Unit tests | Verified |
|----|---------|----------------------------|----------|------------|----------|
| F60 | HUD | Look at the corners. | Hearts (one per max heart), shards out of 3, foresight in seconds, coins; "Facing …" top-right. | — | — |
| F61 | Music | Walk from the wilds into a village, into ruins, into a fight, to the boss. | The music changes mood with the place and the danger. M mutes. (Not observable in the playtest harness.) | — | — |
| F62 | Sound effects | Do everything. | Footsteps, blips, coins, hits, hurt, wind-ups, lunges, shards, the gate, fanfare. (Not observable in the harness.) | — | — |
| F63 | Web build | Open the site's Play card. | Full window, controls under the game, runs smoothly. | — | — |
| F64 | Deterministic | Replay a session. | Identical every time (what the playtest harness relies on). | `test_replay_and_description` | — |

## Clarevoyance: Solstice (`make solstice`, `solstice.html`)

A separate game with its own renderer; it shares no code with the features above. Automated
check: `make -j4 test-solstice` (a bot finishes each chapter, tries everything in each
side place, and goes through every gate of the road) and `tests/test_solstice.cpp`.

| # | Feature | How to see it | What should happen |
|---|---------|---------------|--------------------|
| S0 | Empty hands | Start a new game. | Clare can only walk and leap. Left, past the holes: the bombs. Right: a mended wall that a bomb opens, and behind it her father's sword. The sword cuts the red thread that shuts the way out, where somebody was standing. Nothing ever stops you while you play; the dream comes after. |
| S1 | Two weapons | Chapter I. | The sword (SPACE, pad A) hits the enemy in front of you at once. The bomb (Z or P, pad Y) flies to his ghost and goes off one second later: it takes two knots, breaks a guard, interrupts, and never hurts Clare. Labels above the enemy and the ghost say which key is for which. |
| S2 | Two kinds of future | Any fight. | Blue dashes = he may still change his mind; gold = certain, whatever you do. |
| S3 | The Sight | Walk over the blue ball of thread (from the middle of chapter I). | There is no button for it. Once her meter is full (leaps over blows, cuts that land) the Sight lies a few steps from Clare, under a thread of blue light; walking over it slows the world to a crawl for as long as the meter lasts, and several bombs can be laid. Left behind, it falls again beside her. |
| S4 | Refused deaths | Let yourself be hit. | The world un-sews, the fight rewinds and starts again; the hint comes back. |
| S5 | The sewn world | Walk. | Ground and trees sew themselves around Clare; what is beyond is bare indigo cloth. |
| S6 | The bridge | Chapter VIII. | Giant hands fall on the gold discs while the bridge comes undone behind you. |
| S7 | The bomb from the dream | Chapter XI, the end. | The bomb thrown in the prologue finally goes off. |
| S8 | Two endings | Chapter XII, the fork. | Left: the North. Right: home. Straight on works too: the side she passes the signpost on decides. After THE END, SPACE goes back to the title, which offers to play again from the start; LEFT / RIGHT choose a chapter. |
| S9 | One plain cut per opening | Any great duel (II, III, VI, VII, IX): cut twice in a row. | The second plain cut clinks: they guard at once. A rush through a blow, or a bomb, still goes through. Hammering alone no longer wins. |
| S10 | Pause | ESC (Start on a pad) in play; the sword key goes on, ESC again leaves. | Everything stops and every key is listed. T swaps the keys the screen names: arrows + X, Z or WASD + O, P (the sword is SPACE in both). |
| S11 | Hints that come back | Do nothing in the dream, stop on the road, or die in a duel. | The hint returns; after a refused cut or a death a second, fuller one replaces it (`hint2`). |
| S12 | The chase has two halts | Chapter VIII, the bridge: die in the second half. | She starts again from the last halt, not from the gate. |
| S13 | Every place is sewn by another hand | Walk through the chapters and look down. | Road: a trodden way between banks of herringbone and knots. Court: a raked garden. Plaza: stones in rings, a sun, the four seasons. Mirrors: shards, folded in two. Bridge: patchwork. Workshop: cloth sewn round and round. North: bands of wind. The un-sewn cloth has its own pattern in each. |
| S14 | A forest, not a tree | Chapters I, VI, IX, XII. | Three greens, slim and wide firs, birches; berries, milestones, reeds, charms, toys, pins and scissors, each in one place only. |
| S9 | Two languages | L. | English / French, everywhere. |
| S10 | Close places | Any chapter. | A few seconds of walking at most between two encounters; Clare walks faster out of combat. |
| S11 | The leap | X or O / pad B, taught in chapter I. | Clare jumps 3.4 m, and nothing touches her in the air. A leap over a blow makes the sword glow: the next cut deals double damage and interrupts. It also goes over what is low (trunks, taut wires), over holes and over beams, whenever there is ground to land on; without it she stops at the edge. |
| S12 | Hammering is not enough | Play with the sword only (`SOL_BOT=2`). | It gets through soldiers, at the price of blood. It does not beat Spirolo (bombs must break the ice), nor the Seamstress. The Twins parry the sword until they have struck; the King sidesteps it, then gloats and can be hit. |
| S13 | The Seamstress | Chapter X. | A machine: her pattern never depends on the player, so every ghost is gold. Only her open heart can be hurt, for about a second; strike her then, or bomb the ghost whose heart is open. The turning thread can only be crossed with a leap. `SOL_BOT=2` (hammering) never beats her. |
| S14 | Close-ups | Any dialogue. | The speakers appear in large on each side, embroidered in silk thread, in three-quarter view and turned towards each other, each in front of their own gold-thread medallion, with an expression per line; eyelids, gaze, brows and mouth change with the expression (eyes are wide open only for fear and surprise); they blink, their mouth moves, and the one who listens reacts. One light stands between the two speakers and its shadow follows the nose, the brow and the jaw (the King is lit from above, Dr. Mad from below, a guard by his own lantern head); in the shadow each one hides something (frost, stars, the next second beside Clare). `[sad]` or `[angry>tears]` (speaker > Clare) before a line of `story.txt` picks it; `make faces` redraws them. |
| S15 | A world off the road | Chapters I to IX: after a fight, blue arches (slits in the cloth) stand beside the road. | Walk through one: another place, with its people. The arch one came by leads back to the very same spot. Straight ahead always leads to the end; nothing off the road is needed. |
| S16 | Twelve side places | wool woods, candle glade, deserters' camp, moths' library, Hiri's backstage, dolls' attic, under the ice, button market, the patchwork whale, Skivana's well, Clare's house, the reverse of the cloth. | Each has its own ground, props, inhabitants (SPACE talks) and a cord sewn along the edge of its paths. They also lead to one another. |
| S17 | Hidden ways | Three bells (woods), a badly mended wall (glade), two slabs (library), curtains of threads (under the ice, whale, reverse), four girls and one shadow (well). | Solved with what Clare already does: the Sight plays the tune, a bomb opens the wall or weighs on a slab one second late, only a leap crosses the threads. |
| S18 | Minigames, no new key | The hare's race (woods), straw men (camp), the skipping rope (backstage), statues (attic). | The rush, the bomb at the gold ghost, the rush again, and stopping when the blue ghost turns round. Losing costs nothing: talk again to retry. |
| S19 | Loose ends | Blue spools, twenty of them; the counter is at the top right in a side place, and in the credits. | Every sixth one gives a knot of life (twice at most). With eight, somebody waits in the reverse. They are kept from one game to the next. |
| S20 | The night hides things | Chapters I, II, VIII; the camp and the candle glade. Walk, stop, look between the trees. | A small light around Clare, black beyond; boughs before the picture; eyes that shut when she comes near; a black figure like her under a far lamp, gone when she approaches, and the lamp with it. In a fight everything that matters is bright. The life and the keys show only when needed. |
| S20 | The road remembers | Visit under the ice, the well or the reverse before the end. | A few more lines in the last chapter. |
| S21 | The Unsewn One | End of chapter I (`SOL_CHAPTER=1`). | Every lamp goes out; something as big as a cart, needles in its back, stands in the dark. It charges along the golden path: leap aside, it breaks itself on the edge of the road, strike then. Scraps fall out of it. Below half its life it charges twice. |
| S21 | The screen names what you hold | Play with a pad (Xbox, PlayStation or Switch), then touch the keyboard; unplug the pad in play. | Every prompt, hint, label and the pause page name the buttons of the last thing touched (`src/solstice/prompts.h`; texts say `{strike}`, `{bomb}`…, never a key). Unplugging the pad in use pauses the game. In a browser that holds the sound back, the title asks a pad player for one click. `SOL_PAD=xbox\|ps5\|switch` shows them without a pad. |
| S22 | The songs | The title, the great duels, the credits; the city before Hiri; the garden; a creature; the bridge; the Seamstress; the castle. | All by Jack Le Hamster. "Knights from another galaxy" stays the theme of the game and of the great duels. Read from the composer's own MIDI files and played by the game's instruments: *Magnificent City* (the court), *Sewer Garden* (chapter III), *Drama Q* faster than it was written (the creatures) and as a music box (the bear asleep), *Abandoned Castle* (the castle). Played as recordings, for want of a MIDI file: *Army of Titanium* (the Seamstress), *Falling from the sky* (the bridge). Who plays what: `src/stage/songs.h`. Unit test: `theSongsAreTheComposers`. | "Knights from another galaxy" by Jack Le Hamster, read from the composer's MIDI file (`src/levels/solstice/knights.mid`, whole and untouched) and played by the game's own instruments: slow on the title and the credits, a different band for each great duel (`BANDS` in `src/stage/knights.h`, `music duel_ice` in `story.txt`). The Seamstress keeps her own loom. No recording. |
| S23 | The way on, and a hand for whoever insists | After a duel, visit a side place and come back: an arch called "The road goes on" stands at the north. Lose four times in the same fight. | The main road's exit is an arch like the others, and is named again on the way back; standing still in a side place names the arch out. After four defeats in one fight the wounds already given stay, and Desiris breaks the ice under Spirolo herself. The Seamstress must still be read. |
| S24 | Hiri, and nobody else | Fight Hiri: hit her, then stand and watch where the blows fall. | Nothing shows her two servants: no ghost, no shadow. The snow keeps a few of their steps, and two deep prints where one plants his feet to strike: that is the hint. Only the golden circle of the coming impact, then a hand printed in the snow. Any blow aimed at Hiri finds nobody: she leaps away. A servant is still standing where his blow fell: strike there, or throw a bomb into the circle. Once struck he is seen for a moment, then slips away. Hints come one per mistake. Hiri is a woman (`nobodyTouchesHiri`). | Hiri has no ghost of the future: her arms tell the blows, one for each servant. A servant who is struck is a white shape for a blink. After the fight, seen from the ground, both are sewn into sight behind her, and fall.
| S25 | Desiris Winter is an enemy | Chapter VI. | She means to keep Clare under her lake. She freezes the water under Spirolo out of spite, then turns on Clare. Her ice armour refuses plain cuts except just after a spell (a bomb or a rushed cut always goes through); at half life a ring of ice comes up with a single gap. Neither wins: both end on their knees, and somebody they did not foresee arrives. |
| S26 | The white city, for real | Chapter VII. | Clare wakes in our world. Nothing is sewn: real materials, light and shadows, adults with real proportions, film subtitles in a plain typeface. No music at all: neon hum, a monitor, traffic, sparrows, bare feet, a wheelchair that squeaks. She pushes Desiris down the same street three times; each thing noticed tears reality a little, with the noise of cloth, and embroidery shows underneath. When it gives way, the music comes back |
| S27 | Dr. Mad | Chapter VII, the end. | The same room as it really is. He leaps away from the sword; a bomb makes him stagger, Desiris freezes him, then the sword bites. Every third attack a beam turns round the room: leap over it. |
| S28 | Bodies that move | Everywhere. | Crisp embroidered figures with a cord along their edge. They breathe, sway, their hair and cloak trail behind whoever runs, they flatten when struck |
| S29 | Living portraits | Every dialogue. | A portrait fades in, breathes, turns a little, the hair hangs in a wind and light runs down it, the medallion turns. Each has its own air (`MOODS` in `director.cpp`): snow, embers, petals, sparks. The Seamstress moves by ticks. In the real world of chapter VII Clare and Desiris have real faces and no medallion. To look: `SOL_FACES=clare:smile,king:cold` |
| S30 | Things to leap over | The road (a trunk, then a hole), the bridge (three holes, with the hands behind you), most side places. | Everybody else steps over them. From one path to another a leap also makes a short cut. |
| S76 | A large White City | Chapter 7 (`SOL_CHAPTER=7`), or `SOL_PLACE=square` (`stalls`, `lobby`, `corridor`, `buffet`, `roof`, `park`, `beach`, `outskirts`). | Out by a till, whose cashier says that they were in a game. A square with a winged statue and a museum, a market, a tower with a lift (7th floor, free buffet on the 12th, roof), a park with dogs, the sea. Everybody can be talked to; musicians are heard. Desiris remembers things; Clare refuses all of it. Nothing says that the place is false. |
| S77 | The sea | Chapter 7, from the park. Optional. | Clare carries Desiris into the water and lets her float. The water cuts both bodies where it should. |
| S78 | The edge of the world | Chapter 7, the road out of town. | A green crack; behind it a world of green lines; they turn round and the town falls to pieces, the winged statue last. Then the laboratory. |
| S79 | The great waves strike Desiris too | Dr. Mad (chapter 7), the King (chapter 11). | A wave or a circle that passes where she stands throws her on her back; she gets up again. |
| S80 | The ground bends | Chapters 1 and 5, the sea and the last road of chapter 7. | The land falls away towards the horizon, as on a small planet, and everything on it with it; round Clare it stays flat. At the end of the last road it falls away more; while the town collapses it rises round them instead. |
| S31 | The man with the cat | Chapter IV. | A snowy persimmon orchard. A handsome villain in a red cape walks about; fire falls round him, and he believes that it is his (he used to sell combs). He strides round her, has a ghost, and lifts his arms when fire falls: he is a decoy. His cat has no ghost: he hides it. The man steps aside from every blow without noticing. Mochi jumps down to cast (fire from the sky, a taut thread of wool, the steps of a giant cat that is never seen, only its prints), then washes his ears: strike him then, leap and cut, or bomb his ghost; at any other time he slips the blade. He is not killed. `theCatIsTheWizard`; `SOL_BOT=2` (hammering) does not beat him without the help given after four defeats. |
| S32 | The way home | Chapter IV, after the duel. | Clare takes Mochi to his family on the back of the patchwork whale: follow him to the hut. He tells her how the King holds people, and what to do in front of him. Met earlier on the button market, he only says "Meow". |
| S33 | The snowflake | From the end of chapter VII to the last scene. | Desiris stays on her lake, and gives Clare a snowflake that does not melt: a small six-armed star beside her shoulder, which listens. Her voice comes through it in every chapter after that (her portrait, no body: a `say desiris` with no actor of that name), it grows brighter while she speaks, and after a defeat she has a word about it (`barkfall`: a jibe, then a real clue). She cannot help against the Seamstress: brass has no blood to chill. The King never knows that she is there. Under her own ice it goes quiet (`?flake`); in the attic, the house, the well and the reverse she has a word too, once she has first spoken on the bridge (`?flake ?voice`; the name of a place fades while somebody speaks). From the other world on she is DESIRIS, no longer DESIRIS WINTER. |
| S34 | Across the lake, the two of them | The north ending. | Clare brings the snowflake back, and they walk across the lake side by side (`beside`): Desiris has stopped holding the ice. The home ending keeps the snowflake, and an invitation. |
| S35 | The great techniques | The duels of chapters II, IV, VI, VIII, IX and XI. | When a great one falls to half their knots: the camera drops to the ground and looks up at them, arm raised under the sky; then two drawings, the gesture held (their emblem is sewn like a constellation) and let go; then a great pattern on the ground, all in gold, that can be read. Whoever cast it is out of breath afterwards: three free cuts. After a defeat only the short version plays. Hiri has three, closer and closer together as her servants weaken: The Hands of God (rows with a hole), The Ovation (every other square of the floor, then the others), Three Hundred Duels (the whole floor but one square, and that square walks). |
| S36 | The two of them against the King | Chapter XI, the second half of the duel. | The King catches Clare's best blow between two fingers. It snows indoors: Desiris steps out of the snowflake. She lays frost between him and Clare; when he crosses it, he freezes. The end is cast together. |
| S37 | The eyes of the cat | Chapter IV. | Mochi never raises a paw to cast: he sits upright and his eyes twinkle, one after the other. |
| S38 | The fights from near the ground (trial) | Every fight, with `SOL_LOW=1` (web: `?SOL_LOW=1`). | The camera goes down behind the fighters and looks up at them, under the sky. It comes closer when a great one begins a spell, then draws back. A blow that lands throws the body back and it bounces; the camera rises over Clare. Gold threads come down from the sky round every place that is about to be struck: the blow falls when their needles touch the ground. Walking about keeps the usual camera. |
| S39 | The garden under the city | Chapter III (`SOL_CHAPTER=3`). | The dyers' sewer: gutters of red dye to leap over, a river too wide to leap (a bomb on the mended wall, on the left, sends it elsewhere), a washerwoman who knows whose toys these are. Flowers with a button for a heart follow Clare with their heads; when something is about to hurt her they turn their backs. |
| S40 | The Half-Sleeper | End of chapter III. | A she-bear with two heads, asleep, over a music box. One head fights while the other sleeps: the first rears up and brings both paws down (they stick in the mud: strike), the second draws in the air and Clare with it, then breathes out fans of dye (out of breath: strike). A bomb thrown at her while she breathes in is swallowed. She sits down on whoever stays behind her. Below half her life nobody sleeps: two blows before each opening, and now and then she lets her whole weight fall: a golden wave crosses the arena, too fast to run from; Clare leaps over it. She is put to sleep, not killed. Unit test: `theBearSleepsByHalves`. |
| S41 | What Clare becomes | The end of every chapter but IV, VI, XI and XII (fast: `SOL_CHAPTER=1`). | A room drawn in chalk, a tall woman with a tape over her eyes, three objects on reels. Come near one: she says a word about it, and what it does is written above it; the sword button takes it, for good. Thirteen exist, drawn by chance, never the same twice, each changes one thing by a lot (walk twice as fast, leap much farther, hit twice as hard, three more lives, see two seconds ahead...). The pause page lists those she holds. The King has twice the life he had. |
| S42 | Taking nothing | The same room: walk out by the door that is ajar, on the right of the back wall. | Nothing in the game says that one may. The next three objects are always others, and she remarks on it. Whoever refuses to the end gets one more scene before the credits (fast: `SOL_CHAPTER=12 SOL_VARS="no9=1;"`). |
| S43 | The house, the dungeon, the cliff | Chapter 0. | After the dream, a house at night; the bombs are in the attic; the mended wall leads down into a dungeon (needles, arrows, shears, a turning thread, great bobbins, a floor that comes undone). Blue knots keep one's progress. It ends on a cliff, at dawn, with the sword and the whole forest in view. |
| S44 | Bombs stun | Any fight. | A bomb no longer kills: three lights turn round the head of whoever it caught, and the sword finishes. A great one wakes at the first cut. |
| S45 | The Clock Hand | One of the fourteen objects. | Strike at a ghost, in the empty air: a blue blow stays there, and hits whoever walks into it, half as hard. |
| S46 | The washing lines, the lanternman's village | Start of chapter II (`SOL_CHAPTER=2`). | Leaps from sheet to sheet over the forest, arrows, rolling bales; then a village without a light, a bed in the square, and what the mitten was for. |
| S47 | Darius and his cat | Chapter IV (`SOL_CHAPTER=4`). | The cat strolls all over the orchard; struck at, he goes back to Darius and stays near him. In the green circle nothing reaches him. Strike at Darius: he draws back, shuts his eyes, lifts one finger, and Clare is thrown on her back. |
| S48 | The way home | Chapter V, with Mochi. | The great plain under the feet of the Tall Ones (gold circle, then a thimble; they crush the scouts too); the cloud shepherdess; the valley of tall flowers, a hill that opens an eye, the moth keeper and the postman; the last house, where one does not open at night; the pass, its rolling snow and its keeper; the whale rises behind them. The people are optional; the chapter runs from the plain to the whale without a stop. | 
| S49 | The ice of Desiris; Spirolo learns | Chapter VI (`SOL_CHAPTER=6`). | Spirolo: after his first fall he avoids the holes; break the ice on his gold line AFTER he has chosen it. Desiris: 16 knots, spells two by two below half; three times she opens her hand (a 3D flake, an immense light, only her hair moves): the pieces do not wound, they hold. Press anything while held: Clare tries and trembles. Small piece: free just in time to leap over her blow, then strike. Big piece: everything stops, she walks up slowly and slaps Clare: the ice flies in pieces, Clare is on her back. |
| S50 | The sunset at the edge of the cloth | End of chapter 0, once the dungeon is crossed. | A sky in needle painting, from gold to rose, violet and night; the sun behind the ridge, stars, the other moon and its ring; the mountains gold on one side, violet on the other. |
| S51 | The slowed world is smooth | Walk over the blue ball of thread in a fight. | Everybody moves slowly but in every picture, as fluid as at full speed. With the object QUICKSILVER (`SOL_VARS="gifts=8192;"`) Clare walks at her usual speed among them. |
| S52 | A great technique cannot be skipped | Hammer the sword during one. | It is shown to the end, and in full again after a defeat. |
| S53 | The story is told in plain words | Start any chapter (but the seventh, which has only its title); read nothing but the title and what is under it. | One sentence says where Clare goes and why; it can be read on snow, and is gone before anybody speaks. The bar of chapter 4 says THE SORCERER. |
| S54 | The cat only watches | Chapter 4, before striking at the cat. | He sits, watches, takes a few steps, and gets out of the way when Darius and Clare fight beside him. |
| S55 | The sound never dies | `make test-sound-solstice`; kill an enemy at the edge of the screen. | One still hears everything afterwards. |
| S56 | Darius looks at his hands | Beat the cat in chapter 4. | He lifts a finger, nothing falls; one sees his empty hands through his own eyes, the cat between them; he kneels. Clare, he and the cat are all in the picture. |
| S57 | Desiris is harder | Chapter 6, second fight, with nothing held. | Four incantations (at 17, 12, 8 and 4 of her 20 lives); her spells chain by two, then by three. Her face stays bored even while the flake bursts. |
| S58 | The journal | Win or lose a fight, then read `localStorage['solstice.journal']`. | One line per fight: length, blows, leaps, bombs, incantations, things held. Nothing leaves the machine. The title shows the date of the program. |
| S59 | The giants of the bridge | Chapter 8 (`SOL_CHAPTER=8`). | The two dolls walk beside Clare; their vicious faces come in from the sides and laugh, more so when she is hurt. |
| S60 | The Garden of Lies | Chapter 9, the duel with Amblico, at 8 of his lives. | Ten of him in a ring, ten swords: only one has a shadow, him and his sword. That one wounds. Watching the shadow, one is never hurt. |
| S61 | The spring breaks | Chapter 10, the Seamstress, at 4 of her lives. | She stops; her face opens on its works, the pictures snap faster and faster; a clock hand of needles goes round; from then on she keeps her quickest pattern. |
| S62 | Hammering is answered | Chapters 8 and 11: strike without stopping at the twins or the King. | They parry and strike back; one cannot win that way. |
| S63 | Desiris against Dr. Mad | End of chapter 7. | She fights: frost on his way. He is caught in it, then the sword goes in. |
| S64 | Clare's own hands | End of chapter 11, after Desiris says "I asked you. On the lake." | Through her own eyes: the King at the end of her blade; then her own face in it. |
| S65 | They have legs | Chapter 7, the street. | The passers-by walk; Clare pushes the chair with both arms. |
| S66 | A chapter played again starts fresh | Play the dolls' game (chapter 8), then start chapter 8 again. | They explain their game as if they had never met her. |
| S67 | They strike at Desiris too | Second half of the King's duel (chapter 11), Dr. Mad's duel (chapter 7). | The first blow meant for her throws her on her back: she kneels, gets up, says a dry word. The next one she glides aside from. Stun him in time and it never lands. |
| S68 | The other drawer | Bring back four loose ends, or leave the Haberdasher's room with nothing; then go back to her. | Three RARE things in violet light, and she says why. After one is taken, ordinary things again until the next price is paid. |
| S69 | Where to go at the end | Chapter 12, left: the lake with Desiris. | A light on the other side of the lake; Clare has no sword any more ("I left it at the King's feet"). |
| S70 | They wake up | End of chapter 6, after Desiris. | The Doctor walks up to Clare ("Playtime is over, both of you. Time to come back to reality."), then very fast close-ups of their real faces on a pillow, a wire on each temple, eyes shut, then open. Only a breath and a heart are heard. |
| S71 | A walk in the real world | Chapter 7, the street. | One can cross the road, talk to anybody who walks by, and go into the cafe, the photographer's and the TV shop. No arch and no gold: a door, a bell, film letters. |
| S72 | The big piece of ice is for Clare | Desiris' great technique (chapter 6). | In each wave one big piece falls where Clare stands: whoever stays, or leaves too late, is frozen, and Desiris walks up and slaps her. A leap in time gets away. Her hand opens completely as the flake bursts. |
| S73 | The things she takes are fair | Take THE FLEA, then fight the King. | Leaping without a pause saves her, but only a leap after a rest sharpens the blade. Things that do not make her stronger no longer make the duels longer. |
| S74 | More big pieces of ice, and a backhand | Desiris' great technique (chapter 6); stand still, then run. | After the piece on Clare, three more fall round her, ahead of where she goes. Read the ground: one side always stays open. If she is caught, the camera drops to the ground at once, Desiris walks up very slowly and strikes with the back of her hand. |
| S75 | She wakes in a bed | Start of chapter 7. | Clare lies in a hospital bed, sits up, looks at the room, puts her feet down, and her legs give way. She gets up again, then looks for her sword. |
