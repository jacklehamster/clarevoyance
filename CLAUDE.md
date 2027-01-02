# CLAREVOYANCE — Project Context for AI Agents

For full narrative and character context, see [STORY.md](docs/STORY.md).

---

## What This Is

Clarevoyance is an action RPG built in C/C++ using SDL2 and OpenGL, targeting desktop,
browser (via WebAssembly/Emscripten), and Nintendo Switch. The game features a
third-person perspective, grid-based movement with smooth transitions, and a
sprite-heavy aesthetic inspired by DOOM-era engines.

The game's central mechanic mirrors the protagonist's supernatural gift: players see
translucent "shims" (ghosted previews) of incoming attacks moments before they occur.
Upgrading Clare's foresight is the entire RPG progression system — every upgrade
changes how the game *feels*, not just what numbers say.

---

## Characters

**Clare** — protagonist, young woman with clairvoyance since birth. She sees both
long-range visions and split-second foresight. Her power is the core RPG progression
system: upgrades widen the preview window and improve shim clarity.

**Desiris Winter** — ice witch, major antagonist who becomes a reluctant ally. Complex
character with a significant narrative arc. Not a physical fighter — relies on powerful
magic and cunning. More magically powerful than Clare. Has a backstory involving a
hero named Aiden and a lost past that quietly defines her throughout.

**Hiri** — the Hands of God. Undefeated champion. Appears to have telekinesis. Secret:
he has no power at all — he is protected by two invisible helpers and is a masterful
deceiver.

**Mochi** — a small cat with ancient, knowing eyes, carried by an ordinary oblivious
man. The cat is the real wizard; the man is an unwitting puppet. Mochi was never evil
and eventually switches to the good side. Clare helps him find his way home to his
family before continuing her mission.

**Spirolo** — impossibly fast, a blur of lethal accuracy. Weakness: water slows him
significantly, making him manageable. Stopped entirely when Desiris freezes water
around him.

**The Twin Dolls** — two sisters, unnamed, who appear as enormous figures in deep
crimson and black Japanese doll kimonos on either side of a long dark bridge. Porcelain
white faces with painted red lips in fixed grins. When Clare reaches the end of the
bridge they are revealed to be two remarkably short girls — same faces, same kimonos,
equally dangerous. Their attack pattern is perfectly mirrored — dodging one leads into
the other.

**Amblico** — the Mindbender. Clare's closest childhood friend, now her most personally
threatening enemy. His power corrupts her clairvoyance directly — showing false shims
and hiding real attacks. Secret: he turned evil under the influence of his younger
sister Skivana.

**Skivana** — Amblico's younger sister. Has hated Clare since childhood out of jealousy.
Deliberately influenced Amblico's fall. Her power warps all perception: gravity,
sound, touch, images — everything becomes unreliable except Clare's gift itself.

**Dr. Mad** — a one-off, mysterious antagonist who belongs to no faction and is
connected to no one. Anachronistic — a scientist operating entirely outside the
fantasy world's logic. Captures Clare and Desiris mid-battle and subjects them to
experiments in his lab, transporting them to an illusory version of the modern world.

**King Donovan** — the final boss. No magical power. His rare and dangerous gift is a
complete understanding of how Clare thinks — he fakes attacks, manipulates her shims
psychologically, and speaks to her during combat to find where doubt lives. Responsible
for Clare's father's death. His unchecked ambitions would fracture the kingdom.

---

## Tech Stack

- **Language:** C/C++
- **Windowing / Input / Audio:** SDL2 (Switch-compatible)
- **Low-level Graphics:** OpenGL (desktop) / WebGL via Emscripten (browser)
- **Sprite Art:** Aseprite
- **Target Platforms:** Desktop, Browser (WebAssembly), Nintendo Switch

---

## Core Architecture Decisions

### Camera System
- Third-person perspective — the player character is always visible on screen
- Camera rotation is locked to 90° increments only (no 45° diagonals); in SOLSTICE it is 45° (`CAM_STEP`, eight ways: the user asked for it, to see things aslant), and the characters have eight drawn directions
- Character/player movement is FREE — not grid-locked; the 90° lock is a camera constraint, not a movement one
- Smooth transitions: camera lerps between positions and angles, never snaps
- Dynamic camera shift: large open dungeon rooms may transition to overhead/isometric view
- The smooth turn system is non-negotiable — do not simplify to instant rotation

### World Structure

**Outdoors:**
- Long linear roads with forks — not a maze
- Forks lead to different areas; the road ahead is always the primary path
- No minimap — navigation is by landmark and memory
- Pacing is deliberate: long stretches build tension before encounters or decision points

**Dungeons:**
- More complex layouts than outdoors
- Third-person maintained throughout
- Large open rooms trigger the overhead camera automatically based on room size, with a manual player override

### Rendering Philosophy
- Sprite-heavy: characters, enemies, and NPCs are billboard sprites in a 3D world
- Sprites always face the camera (billboarding)
- Environment is 3D geometry; characters are 2D sprites — DOOM-engine-inspired aesthetic
- Frame-by-frame sprite animation is handled entirely in the shader — no extra draw
  calls per frame. Animation state (frame index, timing) is passed as uniforms;
  the GPU selects the correct frame. This is a core engine optimization — preserve it.

### Data-Driven Architecture
- Game logic (worlds, enemies, dialogue, events) is defined in data files, not code
- The C++ engine is a black box that runs any game defined by those files
- This allows future games to be built on the same engine with no engine changes
- Event/trigger logic (e.g. "when player talks to NPC, check inventory, unlock door")
  is handled via a data-driven event/condition system — exact format TBD

### Tile Caching / World Generation
- A spatial caching system loads surrounding tiles and discards distant ones
- Designed to support infinite or very large world generation from data definitions
- Keep this system simple — complexity here caused problems in prior prototype

### Clairvoyance Mechanic (Core Gameplay System)
- Translucent "shims" appear as ghost outlines of incoming enemy attacks before they land
- Players read shims and position Clare to dodge — this is the primary gameplay loop
- Shims are a visual system rendered in the 3D world, not a UI overlay
- Shim clarity and preview time expand as Clare's power upgrades — this IS the RPG system
- Every upgrade should change how the game *feels*, not just what numbers say

### Shim System — Deterministic Simulation Requirement
- The shim system works by running a lookahead simulation of the game state N seconds
  ahead, then rendering future entity positions as translucent ghosts in the present frame
- **The entire game simulation must be deterministic from day one** — same inputs always
  produce same outputs. No frame-rate-dependent physics. Seeded RNG only.
- The lookahead pass is a simplified simulation: no player collision, no full physics —
  just enough to predict enemy attack positions
- Enemy AI must be deterministic by design — this is non-negotiable

---

## Folder Structure

```
/src
  /engine       — core engine systems (renderer, camera, entity manager, collision)
  /game         — game-specific logic (combat, clairvoyance system, enemy AI)
  /levels       — level data, dungeon layouts, road definitions
/assets
  /sprites      — character and enemy billboard sprites (Aseprite source + exports)
  /textures     — environment textures and tiles
  /audio        — music and sound effects
/docs
  STORY.md          — full narrative, character arcs, boss designs, themes
  ARCHITECTURE.md   — engine layer: renderer contract, Instance/WorldState/Diff/Camera API
  GAME_LAYER.md     — game layer: combat, AI, clairvoyance system, event format, world structure
  /specs            — requirements specs (scene coordinator, world building, map editor, shims)
CLAUDE.md           — this file (repo root)
```

---

## Build & Run

### Prerequisite (WebAssembly only)

The Emscripten toolchain must be sourced before any WASM target:

```bash
source ~/emsdk/emsdk_env.sh   # adds emcc / emrun to PATH for the session
```

Install once if needed:
```bash
git clone https://github.com/emscripten-core/emsdk.git ~/emsdk
cd ~/emsdk && ./emsdk install latest && ./emsdk activate latest
```

### Desktop

```bash
make build    # compile → build/clarevoyance
make run      # bundle into build/Clarevoyance.app and open it
make clean    # remove build/ and tools/imgdiff
```

### WebAssembly (browser)

```bash
make build-wasm   # compile → build/web/stress.{html,js,wasm,data}
make run-wasm     # build-wasm + emrun (serves on localhost, opens browser)
```

### Automated tests

```bash
make test          # desktop: render 120 frames at t=2.0s, capture screenshot
make test-wasm     # web: same via emrun + Chrome (closes automatically)
make test-parity   # pixel-diff desktop.png vs web.png — exits 1 if images diverge
```

Screenshots land in `build/test/` (`desktop.png`, `web.png`).
Test config is controlled by `TEST_FRAMES` and `TEST_TIME` in the Makefile.

### Deploy (Cloudflare Pages)

The live site is hosted at **https://clare.dobuki.net** (also https://clarevoyance.pages.dev).

Cloudflare Pages is configured with no build command — WASM must be pre-built locally because
Emscripten is not available on Cloudflare's build machines. The built output is committed to
`docs-web/` and Cloudflare serves it directly.

The browser has fewer functions of OpenGL than the desktop: after a change of `gfx.cpp`, compile it for the web too (`make build-solstice-wasm`) before the push.

**A file of more than 25 MiB makes the whole Pages deployment fail, while our own CI is green.** So the web build of
Solstice has three packages: `solstice.data`, `solstice.drawings.data` (portraits and pages of the great techniques) and `solstice.town.data` (the white city: `TOWN` in the Makefile);
`scripts/check_size.py` stops the build if one is too big. They are in `tv/`: the whole game is the page of Dobuki TV, and no page links to it.
At the root, `solstice.html` is the demo (`make build-site-solstice` makes both), since the whole game is sold on Steam. After a push, look at the live site itself, or at the
"Cloudflare Pages" check of the deploy commit (`gh api repos/…/commits/SHA/check-runs`).

```bash
# Full deploy (build + commit + push → CF auto-deploys)
source ~/emsdk/emsdk_env.sh && make deploy
git add docs-web/ && git commit -m "Deploy: update WASM build" && git push origin main
```

Or use the `/deploy` slash command in Claude Code.

**Cloudflare config:**
- Pages project: `clarevoyance`
- Account: Vincent (`1fe1ef92444f52ef8d7ff09c175d034e`)
- dobuki.net zone: `849149529f0b407bc3215d3f0986d08d`
- Output directory: `docs-web/`
- Dashboard: https://dash.cloudflare.com/1fe1ef92444f52ef8d7ff09c175d034e/pages/view/clarevoyance

**Cloudflare MCP (for AI agents):**
The `cloudflare-api` MCP plugin is configured in `~/.claude/settings.json` globally. It authenticates
via OAuth and exposes `mcp__plugin_cloudflare_cloudflare-api__execute` for direct API calls.
The plugin is from the `cloudflare/skills` marketplace (`cloudflare@cloudflare` in `enabledPlugins`).
If the MCP needs re-authentication, call `mcp__plugin_cloudflare_cloudflare-api__authenticate`.

---

## GitHub Push — Known Issue with Remote Sessions

**`git push` may fail with 403 in Slack-initiated or other remote sessions.** The built-in
git proxy is provisioned read-only in these environments. This is a known limitation.

**Workaround:** Use the `GITHUB_PAT` environment variable (a classic GitHub PAT with `repo` scope).

- If `GITHUB_PAT` is set, use the `/push-github` skill — it will push via the token and restore
  the original remote URL afterward.
- If `GITHUB_PAT` is not set, ask the user: *"The git proxy is read-only in this session.
  Can you provide a classic GitHub PAT (github.com/settings/tokens, repo scope) so I can push?"*
  Once they paste it, use it as `GITHUB_PAT` and invoke `/push-github`.

The user's local `~/.claude/settings.json` should have:
```json
{ "env": { "GITHUB_PAT": "<their token>" } }
```
This makes it available automatically in local sessions. Remote sessions need it re-entered
each time (or configured in the environment at code.claude.com).

The `/push-github` skill documents the full procedure.

---

## Agent Working Style — Be Proactive

Agents working on this repo should drive tasks to completion without waiting to be asked:

- **Finish the loop.** After pushing, verify CI (`Build and Deploy WASM` workflow) actually
  succeeds. If it fails, read the logs, fix, and push again — don't report a failure and stop.
- **Deploys must land.** A change isn't done until it's visible at https://clare.dobuki.net
  (the GitHub Action builds WASM → commits `docs-web/` → Cloudflare auto-deploys). The deploy
  commit must NOT say `[skip ci]`: Cloudflare Pages obeys it and skips the deploy. Check with
  `curl -sL https://clare.dobuki.net/ | grep <something new>`.
- **Fix small blockers autonomously** (build errors, missing files, path issues, CI config).
  Only stop to ask when the decision is architectural, destructive, or changes scope.
- **Keep demos isolated** — one demo per layer/feature (`make demo-events`, `demo-controls`,
  `demo-menu`, stress test). When adding a layer, add its demo and a card in `web/landing.html`.
- **Scenes live ONLY in `src/levels/`** — the WASM build maps them into the virtual FS as
  `scenes/` via `--preload-file src/levels@scenes`, so web URLs keep using `scenes/...` paths.
  There is no separate `scenes/` directory to sync.
- **Verify before claiming done**: run `make build` (and `make test` when relevant) before
  every push.

---

## Coding Conventions

*(To be expanded as patterns emerge — add decisions here as they're made)*

- Prefer clear, readable C over clever C
- Engine systems must be decoupled from game logic
- Camera logic lives in `/engine`, not `/game`
- Clairvoyance shim rendering lives in `/engine` (it's a visual system), triggered by `/game`
- No magic numbers — named constants for grid size, turn speed, shim opacity, etc.
- All game simulation logic must be deterministic — document any RNG usage with its seed
- **Doc sync rule:** any change to `Instance`, `WorldState`, `Diff`, or `Camera` must update `docs/ARCHITECTURE.md` first. `docs/GAME_LAYER.md` references those contracts and must not duplicate or contradict them. When the two docs conflict, `ARCHITECTURE.md` is authoritative.

---

## Hard Constraints — Do Not Change Without Discussion

- Third-person camera is non-negotiable — Clare must always be visible on screen
- No minimap under any circumstances
- Camera rotation locked to 90° increments (45° in Solstice, at the user's request); character/player movement is free (not grid-locked)
- Shim system must be a 3D world visual effect, not a HUD/UI element
- Engine and game logic must remain in separate layers
- Game simulation must remain fully deterministic (required by shim lookahead system)
- Shader-based frame animation must be preserved — do not move animation to CPU
- Do not refactor core engine architecture without explicit instruction

---

## Current Status

**The new game — Clarevoyance: Solstice** (`make solstice`; online `solstice.html`, first card of the
landing page, is the free demo, and the whole game is `tv/solstice.html`): a bilingual (EN/FR) story game in fourteen chapters (0 to 13) and two endings (and a hidden third one, A WHOLE LIFE below), in an
**embroidered world**. Rule: *two weapons*. The sword hits now: strike the enemy. The bomb goes off
one second late: throw it at the ghost of where he will be. The bomb does NOT kill (the user asked for it, to make the game harder): it stuns (`stun`,
`Enemy::dazed`), and the sword finishes. It does not use `src/engine` or `src/game`:
- `src/stage/` — its renderer (silk-stitch shaders, 8-direction billboards, shadows, fog,
  bloom, procedural synth). Un-sewn cloth = future not yet written; blue dashed ghost = a
  possible future; gold couched ghost = a certain one (it does not depend on what you do).
  Each place has its own stitches: a ground's `snow` value is the hand that sewed it (`HAND` in `sets.cpp`, `hand` in `FS_MESH`).
  The modern world of chapter 8 (`src/solstice/modern.cpp`: `street`, `ward`; `Frame::real`) is NOT sewn, and that is its point: real materials (`M_TAR`… drawn by `FS_REAL`), adults
  with real proportions, film subtitles in Inter, no music, only noises (`synthDin`, `Director::noises`), except what somebody plays there, and the sea (below). Reality tears into embroidery as `sewn` goes under 1. Never use any of it elsewhere
  One can STROLL in it (the user: "je veux donner vraiment l'impression qu'on est sorti du jeu"): the whole width of the street, people who stop when spoken to (`Actor::held`), thirteen shops one can enter (`shops.h`, `shops.cpp`: one line of `LOOK[]` each, its front, its inside; `place`s of `world.txt`), each with its own din (`DIN_CAFE`…). A door there is a door: a fade, a bell, its name in film letters (`streetUi`), never an arch. They are known there, as patients; the game itself runs on a television
  The user wants ALMOST EVERYTHING OPEN there: café, photographer, hifi, bakery, optician, toys, dojo, laundry, ramen, hairdresser in the street; tea room, arcade, cinema on the square.
  THE ARCADE (`arcade.cpp`, the user's idea, in place of a music shop): four small games that are really played (`arcade moths|roofs|claw|ice`), 160 x 120 points, original ones. While Clarisse plays, Deborah WAITS BEHIND HER: her face is in the dark glass, more and more bored (`murmur SECONDS [face]`, var `waited`), and in the end she goes away to look at a white cat, in the claw machine. The two-seat game is played against her.
  They are HARD AND SHORT (the user: "plus dur, pour pas s'attarder"): about half a minute at each machine. Never the claw: the white cat must be won. ONE GAME AND SHE LETS GO (the user: "après le jeu, on sort, pas d'option de rejouer, sauf si on revient"): no "again" on the screen; the same machine only answers once she has walked away from it (`Cab::left`).
  THE TELEVISION OF THE HIFI SHOP (the user's idea; `src/solstice/relay.cpp`, command `telly`, actor `screen`): from near, one sees THE GAME ITSELF, played live by somebody (`streams`, called Kouglof). It is no film: a second `Director` runs in it, and a bot holds his pad; `Frame::tube` and `FS_TUBE` draw the glass (curved, lines, snow), `synthTelly` its small loudspeaker: his voice, the noises of the game, not loud (`BOX_GAME`), and NO MUSIC (the user asked for both), as everywhere else in that world. He, his room and those who write to him are invented: nothing comes from anywhere, nothing is sent.
  He plays BADLY, so as to make whoever watches impatient; every try ends in a real game over, at one great one or another (`DUELS`), and he begins again FROM THE BEGINNING with other things and another plan (`PLANS`). HE NEVER BEATS DESIRIS, nor anybody who counts (`World::least`): so he never gets to the White City. He makes a remark from time to time, aloud (`remark WHEN` in `world.txt`).
  Both of them are in the glass THE WHOLE TIME, with what they think of it on their faces (`relayEvent`): Clare is sorry for the girl in the box, Deborah is on the witch's side. THEIR REFLECTIONS STAND STILL (`STAND`; the user: "la fais pas bouger dans le reflet"): once, Deborah's slid over to lie on the witch's face: never again, only what their faces say changes. When the picture is black one sees them better. What they say (`asideme`, `asideher`) is said once.
  He does not know that the cat is the sorcerer, nor what Hiri is; the two of them do. A Director on television prints nothing (`tells`, never `printf`, in `src/solstice`). `SOL_PLACE=hifi SOL_BOT=1 SOL_VARS="watch=60;"`: the bot looks at it for so long
  THE WHITE CITY IS LARGE (`src/solstice/city.cpp`, `TOWN[]`; `docs/specs/white-city.md`; the user: "un effort énorme pour faire croire au joueur qu'ils sont sortis du jeu"): out of the clinic by a till (`set till`: the cashier says that they were in a game and that memory comes back little by little), the street, then ten `place`s joined by doors and by lifts:
  `square` (the winged lady, the museum, the belfry), `stalls` (the town's market; `market` is the BUTTON market of the embroidered world, never mix them), `lobby`, `corridor` (7th floor; their key turns in one door), `flat`, `buffet` (12th, free), `roof`, `park`, `beach`, `pier` (one walks to the end of it; the man of the big wheel lets them see the town from above), `outskirts`. It gets later as one goes (`hour`): afternoon in the square, sunset at the sea and at the end of the road.
  NOTHING THERE MAY SAY THAT IT IS FALSE: no odd sign, no repeated words. Only Clare feels it, and she refuses it: nothing comes back to her. Desiris NEVER admits that it could be false, not even at the crack, nor among the green lines (the user insists): for her it is home, she begins to like her life there, she pushes on only to show that there is nothing, and she loses it. She REMEMBERS (the accident, a yellow kitchen, strawberries). She also remembers something about Clare, is ashamed of it, and never says what: nobody ever knows, and no text may hint at it. The sea is optional, but it is ANNOUNCED (the user would be sorry for whoever missed it): a big sign in the park, a child who runs up to say that ice cream is free at the beach, a word from Desiris at the end of the road if they have not been there. What happens there is not announced: Clare carries her into the water and lets her float (`carry`, `afloat`; `Frame::water` cuts a body at the waterline).
  They may go back INTO THE WATER as often as they like (the user asked for it): other words the second and the third time, none at all afterwards, only the tune (vars `swim`, `swim2`, `swim3`; the later rule comes first in the file, or one scene would start the next).
  THEY KNOW NOTHING OF THE MODERN WORLD (the user found "he will be scolded" about a school bag): neither of them may name or explain a modern thing. They say what they SEE: iron carts, a cupboard that swallows people, somebody in a box. No school, car, photo, bulb, lift, fridge or clinic in their mouths, nor in a `think` (that is Clare).
  Their HANDS may know what their heads do not (the user: "on peut garder des mémoires mécaniques"): Clare puts the record on, Deborah plays. What is written on a thing is SHOWN, never only said in a subtitle (`page dadback_`: a name that ends with `_` has one picture for each language).
  Two exceptions only: a word that somebody has just told them, and what Deborah REMEMBERS (her mother, the yellow kitchen, the piano, the red roof of her school; never dinosaurs), which surprises her each time: she knows the word before she knows what it means ("I do not even know what it means, to drive"). Signs, hints and the names of places are not their voice
  THE ICE-CREAM CART IS UNDERSTOOD WITHOUT A WORD (the user: "on voit juste le cart, elle peut pas deviner autant juste sur ça"; `src/solstice/treat.cpp`, `treat SELLER CHILD X Z`, clips `give` and `lick` of `cityc` and `citye`): before Deborah says that it sells snow in a cup and that people pay, a child is served, pays and eats. Seen from the side, hands between them; whoever comes along stops and looks on instead of walking across the picture
  The clinic (`set till`): the doors slide open for anybody who comes near: NOBODY IS LOCKED IN (the user finds it odd that a clinic would). It is the CASHIER who calls them back each time ("You are leaving without your things!"), and they turn round (`stay VAR`); they leave once they have talked to her and she has given back their wallets. There they are **Clarisse** Martin and **Deborah** Lambert (the user's names); Clare refuses hers. From the moment each has her wallet, the subtitles name her so (`has_id_a`, `has_id_b`: the user asked for it), until the embroidered world comes back.
  The street is CROSSED (`traffic.cpp`): cars drive, and stop for whoever stands at the white stripes; the square is at the end of the little street on the other side. The odd noise behind the street stays as it is: the user likes it.
  NOBODY GOES BY THREE TIMES SAYING THE SAME THING (the user): twelve people share the four ways along the street, one after the other (`fly … turn N K`), each has a second line for whoever speaks to them again (`met_NAME`), and a voice. A new one needs a line in `people.h`, a face in `folk.py`, a voice in `CAST`.
  The cars SPLASH the puddles and leave rings on them (the user's idea; `src/solstice/puddles.cpp`, `Frame::ripples`): where the water lies is computed by `FS_REAL` (`M_TAR`), and `wet()` is the same sum in C++: change both together
  THE BAG (`bag.cpp`; the user's idea): nobody fights there, so the leap or the bomb key opens what they carry (`item`, `about`, `take` in `world.txt`; pictures `arc_NAME.jpg`, drawn by `tools/faces/things.py`). Small errands (Tom's school bag, a note for the roof, bread, change, a towel) are worth nothing on purpose: they make it look like a real game world.
  CLARISSE'S FLAT (place `flat`, 7th floor; the user wanted to go in): very full, and one wants to stay; the record player plays the user's "Falling from the sky" (`DIN_HOME`). Deborah plays a synthesizer there (clip `play` of `wheel`, `piano` in `synth.cpp`: the user's "Your Corner of the Galaxy", `corner.mid`, the tune in one hand and the bass in the other, no drums) while Clare walks about ALONE and looks at everything; she stops for the record. On the fridge, a picture of the two of them, happy, holding each other (`page us`). The picture of her father has a black ribbon across its corner and a candle that has been blown out: he is dead there too, and the PLAYER sees it. Clare does not understand (the user: she does not have to): she finds the ribbon pretty, nobody explains it, and no text may say that he is dead there. They push the chair again when they leave. Things to look at are actors made `unseen`, with `when talk`. Stairs of light go up from the buffet to the roof: a wheelchair takes the lift.
  THE MUSEUM (`museum`, `museumHall` in `city.cpp`; the user asked for a ramp and for something to see through the glass): the ramp is the only way up (`museumAt` gives the height, `herGround` lifts Clare with it), the window is a real hole with a lit hall behind it, and in it the skeleton of a whale: Deborah saw it on Wednesdays, Clare saw one that flew (chapter 4). No picture there may show the two of them
  THE SHOPS GIVE THINGS, and one may EAT some of them (the user's idea): `take`, then in the bag {strike} looks closer and {strike} again eats, in three bites; `meal NAME … end` is what is said then. The key of the bag is written small in the corner while they walk (`bag.cpp`).
  DEBORAH'S GLASSES (the user's idea): the optician had her order ready. She had thought that far away was blurred for everybody; now she sees the leaves of the trees one by one, and she says it once more among the green lines. Var `sees`: she then wears them everywhere there (sheet and face `wheelg` instead of `wheel`), except in the sea.
  They EAT at the ramen shop, face to face, the chair at the end of the table where no seat is in its way, out of real bowls, and they PAY (the user's three remarks): Clare gives "a picture, on paper, with numbers" out of the wallet, for they do not know what paper money is, and it is the cook who tells her to look there (clip `eat`, sheet `eats`; `Model::cone` for whatever is round and flat above; whoever eats has the legs UNDER the table: `Sprite::near`, `AT_TABLE`) and Clare TRAINS at the dojo in white (sheet `gi`), a scene the user asked for: she blocks a blow that she had not seen coming, and she smiles.
  When somebody speaks to them THE CHAIR STAYS WHERE IT IS (the user): Deborah turns her head, so far and no farther (clip `look`, `headK`), Clare a little; the chair only turns for somebody behind it (`BEHIND`).
  One goes IN now (place `museum`, `src/solstice/museum.cpp`; the user asked for works of art with a story, on Korean culture): moon jar, celadon, tiger and magpie, patchwork cloth, whales of a cliff, bell. What Mrs Han tells is TRUE of such works (the pictures, `tools/faces/works.py`, are our own); check a fact before changing it. A blue thread mends one piece of the cloth: that is where Deborah says Clare "found" it. The bell has the very sound of the great techniques (`sfx bell`): it was chance, the user loves it: never change it, never say it
  THE PARTY (place `party`, 7th floor, `src/solstice/party.cpp`; the user's idea): a door that is open, everybody is welcome, and they watch a film with dinosaurs on a sheet. The film is drawn at each frame (`partyDraw`, 46 seconds; `reel S` puts it at that second). People's homes may be entered when they are as welcoming as that one.
  Whoever walks between the machine and the sheet throws a shadow on the film (the user's idea; `partyShade`, `Sprite::certain` = 3: a black shape cut to the sheet by `FS_SPRITE`), larger near the lens, and people complain (`heckle`), each in turn, without stopping her
  The three balloons over the square drift slowly (`ALOFT[]`, `balloonsDraw` in `city.cpp`)
  The pigeons of the roof, of the square and of the market (the user's idea; `pigeons.cpp`, one line of `YARDS[]` each) fly up when somebody comes too near, turn over the roofs, and come back once there is nobody left
  A WHOLE LIFE THERE (the user's idea; `docs/specs/a-whole-life.md`, `src/levels/solstice/life.txt`): the bed of Clarisse's flat may be used twice; whoever sleeps in it wakes up some weeks later, and so on for eight mornings, two or three minutes each (`life` counts them, `age` 1 to 3 dresses the two of them: sheets and faces `cla1..3`, `deb1..3`, `Director::aged`).
  THE WHOLE TOWN IS OPEN EVERY MORNING (the user, who found one single door per morning broken: "on sort, on est dans l'immeuble. On joue comme on joue le jeu normal, c'est tout"): their door gives on the corridor, and every ordinary place is there; no shortcut. What is waiting for them that day is found where it happens (`DAYS`, `todays` in `places.cpp`: the gate to `stalls` leads to `day1` until the evening), and it is the morning's talk that says where.
  EVERYTHING CHANGES WITH THE YEARS (the user: "faut que toutes les scènes évoluent"): `?life>=3`, `?life>=4`, `?life>=7` in `world.txt`: everybody has another sentence, people grow up, marry, get old, and some are no longer there (a coffee on an empty bench; nobody says it). From the third morning on nothing is a first time any more (`?life==3 let` in `block sleep`). AT THE DOJO SHE GETS BETTER: one blow in three, two, all of them; then she teaches, then two against one, then it is Tom who teaches (`dj1`…`dj7`). What is eerie in the noises of the town fades away (`synthEase`, `atHome`) and comes back on the last road.
  Deborah only has her glasses if they went to fetch them (`aged`; sheets and faces `debn1..3` without them: the user noticed).
  They grow up first, for years; then they marry on the beach, a child comes who is called Lou, and they are old. Nothing announces it, and every other evening one may leave by the door (`roadout`). NO WORD OF LOVE IS EVER SAID; Deborah never admits that the town is false; Clare had seen the green line every morning and never told her.
  Whoever goes to the end has `lived`: Dr. Mad is surprised that they do not come out mad, Desiris is no longer furious but calm (`mad/desiris`), and later, where a line of hers would ring false, it has a second version (`!lived …`, `?lived …`): VERY PROTECTIVE OF EACH OTHER, AWKWARD, A LOVE THAT NEITHER NAMES (the user: no "girlfriends", no odd words). In the ordinary story they stay the best of friends: change nothing there.
  THE THIRD WAY (chapter 13, lines that begin with `third`): behind Clare, a green light in the snow, only for whoever has `lived`. The lab, Desiris who plays the tune of the synthesizer on the buttons of his machine, "It was false", and one kiss (sheets `closea`, `closeb`), seen as it begins and no more. `make test-life-solstice test-third-solstice`
  A SCENE IS NEVER PLAYED TWICE (the user): whoever looks again at the film, or at a work of the museum, only looks at it (`!sawfilm say …`); a shopkeeper with a long scene has one short line for the next time
  Everybody who speaks there has a PORTRAIT in the style of that world (`tools/faces/folk.py`, 41 of them). A face is found by the NAME of the actor, everywhere in the game: never give one of them a name that somebody of the embroidered world has (a passer-by called `man` once took the face of Darius). The market's guitarist plays the real notes of Knights, slowly (`guitar` in `synth.cpp`).
  THEY HAVE VOICES, in both languages: `src/solstice/voice.cpp`, `art/solstice/vo_<language>_<hash of the line>.mp3`, `tools/voices/README.md`. CLARISSE, DEBORAH AND THE KIND MAN SAY THEIR LINES WHOLE in that world (and in the whole life there), with voices that the user chose by ear (vidIQ; `_c` and `_d` at the end of the name for the two of them; Deborah must not sound like a child: the user); everybody else says the FIRST WORDS of a line, when they are few and stand alone, and the rest is only read. But whoever has a REAL CONVERSATION there says it whole (the user: "les moments où on limite les voix, c'est les répliques courtes et uniques"): the cashier, Mrs Han, the cook, the optician, the teacher of the dojo and nine others (`TALKS` in `tools/voices/lines.py`), and everybody in `life.txt`. Children who have grown up have another voice (`KIDS`, `NAME_g` in `CAST`); a new name goes at the END of `CAST`, or everybody else changes voice. `NEW=1` makes only what is missing. Nobody speaks aloud in the embroidered world, but for ONE: THE KIND MAN, from his first word on the lake, before the White City (the user's idea: "la voix commence avant le monde moderne, dès que Dr. Mad parle pour la première fois (et y'a que sa voix, pas Clare ou Desiris)"). His lines are said WHOLE (`WHOLE` in `tools/voices/lines.py`), there, in the clinic and in the trailer (where Clare has a voice too, there only). With his true face, in the lab, he has no voice.
  THE LIPS FOLLOW THE VOICE of whoever is heard (the user: "quand Dr. Mad parle, on devrais syncer la voix"): `readLips` in `synth.cpp` reads the mouth from the recording (how much A there is in it; drawn wide or rounded), `mouthNow` in `voice.cpp`, `says` in `FS_BUST` brings the lower lip of the open mouth to where it is. Where each mouth is: `src/solstice/lips_index.h` (`tools/faces/lips.py`, run by `make faces`). What is only read moves the lips as before.
  In the trailer Clare's voice is her INNER voice (`tools/voices/inside.py`, a cloud round it that is no room): her mouth is shut, and the man answers her as if he had heard. The user loves it; no text explains it.
  A line of the three of them that is CHANGED is silent, and recording it costs the user's credits: ask first (`MUTE` in the log of a test says which one). Anybody else's: make it again with `make voices MODELS=folder VPY=python` (`tools/voices/make_voices.py`: what to install, who has which voice in `CAST`; it runs on this computer). The credits name the recordings: they must
  Small bugs there are welcome (the user: "ça fait vraiment monde déglingué"): repair only what stops somebody.
  The way out is the end of the road: a green crack (`cross` ends the walk and gives the story back), then a world of green lines (`set wires`), they turn round (`turn 2`) and the town falls to pieces behind them (`collapse`; `Frame::hollow` takes the sky, the winged lady falls last). `towards()` shows the bot the way.
  THE KIND MAN (the user's idea): Dr. Mad does not arrive as a mad doctor. On the lake he is an elegant man, serious and sensitive (sheet, actor and face `doctor`; `folk.py`, body `h`), who says that he came to fetch them because they went too far; they protest, and the player must BELIEVE HIM. He is the only one there who is not sewn (`Sprite::certain` = 2, `lifelike` in `FS_SPRITE`: he stands in a daylight that is not of the lake), and his shoes are heard. As he comes, THE SNOW STOPS IN THE AIR (`snowfall 0`): nobody says so. There his name is only A MAN, he says that he is "not from here", and NOBODY SAYS "GAME": they know nothing of one, the cashier is the first to say it. He comes once more in the clinic (`met_doc`), kind and tired. Nothing may look wrong in him. His true face, his name and his machine are shown in the lab, once they have come out through the crack.
  In a talk between three people Clare does not turn at every line (the user, who found it odd with Dr. Mad): `heed NAME` … `heed off`: she does not take her eyes off him, whoever speaks, and follows him gently as he walks
  THE CHAIR IS WHAT TURNS (the user: "faut tourner autour de la chaise, pas autour de Clare"; `World::chair`, `wheels` in `sim.cpp`): it turns on the spot, Clare walks round behind it, and it only rolls the way it faces: `theChairTurnsOnTheSpot`. In a scene that walks her somewhere (`walk`), the old way holds
  One TALKS from the chair: whoever is nearest to the CHAIR answers, not to Clare behind it (the user; `listener` in `places.cpp`)
  Clare and the chair are in one line (`PUSH_SIDE` = 0: the user saw at once that they were not), and its handles are IN her hands, standing or walking (`PUSH_GAP`)
  Statues are carved by a program (`make statues`, `tools/statues`) into `art/solstice/statues.bin`; the sea and lawns are materials (`M_SEA`, `M_LAWN`). At most 10 sheets in one place, `clare` and `sheath` included: one more and somebody is invisible (`too many sheets` in the log): it happened at the beach, only for whoever had been to the optician (her glasses are one sheet more); the tests go there with them (`beach-g`) and fail on that line
  Just before it (end of chapter 7), THE WAKING, a scene the user asked for: the man's line (see THE KIND MAN), then fast close-ups of their real faces (`page wake_a cut`, `din wake`; `tools/faces/wake.py`). With the man himself, it is the only place where that look comes into the embroidered world. Never explain it. Chapter 8 then opens with Clare IN A BED of the ward (`HER_BED`): she sits up, and falls when she gets out of it (an actor `her` plays it, clips `abed`, `situp`, `edge`, `slip`, `rise` of the sheet `gown`; `stance away` hides Clare herself)
  No gold and no dashes in sewn ground: those belong to danger and to ghosts
- `src/solstice/sim.*` — the fight: copyable, deterministic World; `foresee()` steps a copy.
  The dash is a LEAP (`P_DASH`, `takeOff`): over blows, beams, holes and whatever is `Solid::low`, if there is ground behind (`leap log|rip|wire`, `sheLeaps`).
  Reading beats hammering: a leap over a blow sharpens the next cut, bombs (`BOMB_*`)
  break guards and ice, and the Seamstress (chapter 11, `PATTERN`) is a pure machine — nothing the
  player does may ever change her pattern (`theMachineNeverChangesHerMind`).
  THE LAST CHANCE AND THE GAME OVER (the user's idea; `src/solstice/over.cpp`): after `lastAt()` defeats against somebody great, time does not go back as far: he keeps his wounds, Clare comes back with one life less ("I cannot go back as far any more. This is the last time."), and Desiris breaks Spirolo's ice (`World::help`).
  Whoever dies THERE sees the game over: she begins her usual sentence ("No. That is not how it happ…"), time begins to go back, and the thread breaks; the cloth comes undone round her, down to the pattern. "This time, it happened." Then THE MAIN MENU, with no choice before it (the user: "après Game Over, y'a pas reprendre. On sort dans le main menu"); THE SAVED PLACE IS THROWN AWAY and one begins that chapter again, from its beginning (the user: "notre partie sauvée devrait être jartée"). The last chance comes one defeat sooner after each game over.
  TOO LATE (the user's idea: "genre le docteur réalise que c'est trop tard… C'est terrible, mais ça fait vraiment le jeu encore plus intéressant quand on perd"; `src/solstice/late.cpp`, from chapter 9 on): after the White City the game over is another one. White, Clarisse's face asleep (`page wake_g`), her heart on a machine, slower, then one long note (`synthFlat`); the ward at night (`lateWard`), THE KIND MAN comes running, understands, switches the machine off, sits down on a chair beside her bed (never on the bed: his body went through it), takes his glasses off (sheet `late`) and says "One hour too long" (his own words of chapter 8).
  THEY HOLD HANDS from one bed to the other (the user), to the end; once the machine is off he turns to the two beds and looks at them. NO CLOSE-UP of the hands (drawn five times, never good enough: the user gave it up), and no other camera: the bodies are not made to be seen from their feet. In that silence HER heart is heard going on. It is SLOW (the user: too quick at first; above all he must not switch the machine off at once: he looks for a pulse, he waits, his hand stays on the switch).
  The sheets `dozes` and `gone` are seen from the mirrored side: their arms are baked the other way round. One does not know any more which world was the real one: NO TEXT MAY EVER ANSWER, and nothing says that this scene exists: only those who lose see it. His two lines are `block late` of `story.txt`, with his voice. The fight stays untouched underneath. The second time a key goes on at once. `SOL_VARS="giveup=1;"`: the bot leaves for the title there
  NEVER AGAINST THE KING (the user: "je veux une armée de squelettes si le joueur n'y arrive jamais"): he has all his life each time, and more old guards. Soldiers have no game over (their wounds stay after `HELP_AFTER`)
  THE BASE GAME IS BALANCED WITHOUT ANY GIFT: that is how the user plays, and prefers to. `make balance` (`scripts/balance.py`) plays every fight of the real game for four kinds of players; look at it after any change of a fight
  Whoever throws a great one to the ground (THE THREE DIAMONDS, below) is answered at once: an incantation, or a rage of `RAGE` blows (`getUp`, `answer()`, `RIPOSTE`).
  They strike at DESIRIS too when she fights beside Clare (the user asked for it; the King, Dr. Mad): one blow in `HER_TURN` is hers (`herTurn`, `World::herT`). The first throws her on her back (`E_HURT`, `EV_DOWN`, `barkdown` in `story.txt`), the next one she glides aside from; she never dies. Meanwhile nobody watches Clare, and she can stop the blow by stunning him. What is thrown at everybody (the great waves, circles, blades in the air) throws her on her back too (`floored`)
  Dr. Mad sits in a MACHINE WITH SIX LEGS (the user's idea; `doctor()` in `sim.cpp`, drawn by `src/solstice/walker.cpp`). High on its legs it strolls round the room and nothing reaches him (`Enemy::aloft`; Desiris tries all the same, she leaps at him); it has to SIT DOWN each time he casts, and then one plain cut goes in: the machine gets up and strides straight away from Clare, without looking where. Whoever drives it onto the frost of Desiris (or puts a bomb under it) has him, frozen, for a moment (`FROZEN`, `madLands`); then his machine breaks the ice and a wave goes out (`SHOCK_*`), one leaps over it: `theDoctorIsDrivenIntoTheCold`
  That fight is HERS, not Clare's (the user asked for it: "le combat c'est plus entre elle et lui"): Desiris runs at him, strikes with her hand, throws her ice, lays her frost (`hunts`, `spar`), and two spells in three are for her (`HIS_ROUND`). None of what she does wounds him: only what Clare does counts.
  HER WAVE (the user's idea): each time his machine breaks the ice and his gold wave goes out, she ANSWERS it with a wave of ice (`wave`, `icy`, `iceWave` in `spikes.cpp`), which leaves her feet as his reaches her: so his always comes first, wherever Clare stands, and there are two leaps to make. Hers wounds nobody: it holds Clare for a second and a third (`WAVE_HOLDS`; the pieces of her flake there, one to one and a half: `FLAKE_HOLDS`, `FLAKE_BIG`; the user: it must be a real danger; at 105 ticks only a perfect player still won) and rattles him (`RATTLED`). She fights him, and she is as dangerous for Clare as he is. One wave in three throws her on her back instead
  SHE NEVER TAKES HER EYES OFF HIM (the user), whatever she is doing, during the great technique too: `sheNeverLooksAway`
  THE RED BUTTON (the user's idea; `arcanahp … mad mad/fury`, `K_MAD` in `grandStep`): he lifts his fist and slams it on a red button, with joy (`tools/faces/lit/first/mad.py`: his arm is one piece with his shoulder, the user insists), and Desiris answers straight away, the only time she is FURIOUS and not bored (`FURY=1 flake.py`, pages `arc_fury_*`). Then both attacks go off AT THE SAME TIME: his lightning in lines, and her ice EVERYWHERE, as on her lake, aimed at nobody (`FLURRY`; the user asked for it), which Clare must avoid too.
  Each is visibly struck by the other: his lightning (`drawBolts`) throws her on her back, her ice shuts on his machine (`CRYSTALS`), and that is the opening. It must be plain that her ice is what helps: each time it bites (`World::bitten`) more of it stays on him and he PANICS (`panics`, clip `panic`, `cries`, `barkheld`: arms in the air, hands in his hair, every button, his alarm). The camera of this fight is lower than the others, and comes down nearer when he is held or when she falls, never while something is about to fall on Clare (`Director::keen`)
  Hiri's helpers take one plain cut per opening, then guard; the other great ones follow the rule of the three diamonds, below: `theGreatOnesAreRead`.
  Check with the threads held at that point (up to nine), not only without: hammering must never win a duel faster than reading
  A hole that a bomb leaves in the ice hurts Clare too, and it must be PLAIN (the user, who did not understand why it hurt): an EXPLOSION THAT FROZE AS IT WAS (`src/solstice/spikes.cpp`; picture only): broken slabs on edge, twisted tongues of water, splinters stopped in the air, all in disorder (a neat crown of spikes looked like a trap that somebody had set: the user), lower than her leap; out of the very place that hurts, small cut crystals of ice fly straight up into the sky between hair-thin threads of light (the user's idea, "à la Saint Seiya"; needles like spears were too big; a leap goes over the hole all the same), and a thin ring on the ground (the user wants it kept). Her bombs themselves never hurt her. The holes are there in the duel with DESIRIS too, and they are in the way of Clare alone: Desiris glides over them (the user wants it: unfair, but a bomb stuns her all the same, so each one is a choice): `theHolesAreForClareAlone`
  Spirolo LEARNS (the user asked for it): after his first fall (`Enemy::var`) he runs where there is no hole (`chooses`), so either fill the lake with holes, or break the ice on his line AFTER he has chosen it (`WARY_WIND`, longer than a fuse): `spiroloLearns`.
  Desiris' great technique (all the user's idea): bored, she opens her hand, a perfect 3D snowflake turns over it and bursts in an immense light; her face hardly changes: her eyes close as it bursts, with the same bored mouth (furious, she only narrows them); her hair is blown back. It does NOT wound, it FREEZES (`P_ICE`, `freeze`, `H_ICE`), and it is meant to be almost impossible to dodge: the many small pieces hold Clare just until she can still leap,
  and in every wave one BIG piece is thrown at the very place where Clare stands (`ICE_HERS`, `FOR_HER`: the user wants it straight on the player), then `ICE_MORE` more of them round her, where she is likely to go (`ICE_AROUND`, `ICE_ASIDE`): one side and the way back always stay open, and the ground says which; whoever does not leave in time is held for good. The big ones do not let go: everything else stops, Desiris WALKS up to her, very slowly, and SLAPS her with the BACK of her hand (the user's idea; `slapStep`, clips `walk` and `slap`; the camera cuts at once to the ground, on Clare: `slapLow`): then the ice flies in pieces and Clare is thrown on her back. After a small piece, or none, she glides to Clare and strikes (`iceBlow`). Whoever leaps over that blow has her within reach. While she is held, whatever the player presses must SHOW (`Player::tug`: the ice creaks), but HER BODY DOES NOT MOVE (the user): only her head struggles, and with {strike} the blade gives by a hair's breadth (`Sprite::live` = -1, `gives` in `FS_SPRITE`): `theIceHolds`. The duel is meant to be very hard; her spells come two by two after her first flake, then three by three (`chained`), four incantations in all, and after one she only leaves an ordinary opening
  Desiris starts as an enemy (chapter 7) and is an ally against Dr. Mad (chapter 8): `theWitchAndTheDoctor`.
  Clare and Desiris are the heart of the story (the user likes them best): she stays on her lake, but from the end of chapter 8 Clare carries her snowflake (`flake`, a small star beside her shoulder) and her voice comes through it in every chapter (`say desiris` with no actor of that name), with a word after each defeat (`barkfall`). She stays dry and proud, never sweet; she cannot slow the Seamstress. The King must not know that she is there until the middle of his duel: he catches Clare's best blow, then Desiris steps out of the snowflake and FIGHTS beside her (`friend`, `World::join`, `beside()` in `sim.cpp`): she lays frost (`H_FROST`) on his way to Clare, he walks into it and freezes: `theTwoOfThemAgainstTheKing`. Clare still makes the last choice alone. In the north ending they cross the lake side by side (`beside`).
  Mochi (chapter 3) is the wizard and hides his ghost: never draw one for the cat. His man is **Darius** (the user's name for him; `K_MAN`, `passerby`), a DECOY (the user asked for it): he strides about, has a ghost, and SHUTS HIS EYES AND LIFTS ONE FINGER when the cat casts (clip `cast`, `arc_man_b`). He looks and talks like a manga villain (red cape, long black hair, a cat's paw for a clasp: the user asked for it) and believes that the magic is his; he has none.
  Once the cat is beaten he finds out (the user asked for this scene): filmed from the ground with the three of them in the picture, he lifts his finger and nothing falls, he looks at his hands (`page man_c`, `man_d`: a full-screen drawing through his own eyes, `pageUi` in `arcana.cpp`), and his knees give way. Few words, no music. From then on he KNOWS: he sells combs again and warms some milk every evening
  Darius never teleports (only Hiri does): struck at, he draws back fast, facing Clare (`recoil`), then a blow from the ground throws her on her back (`H_PUSH`, `throwPlayer`, `Player::fell`, clip `fall`). As long as nobody has struck at him the cat hardly moves: he sits, watches, takes a few steps, and makes room when the two of them fight beside him (`watches`, `seat`); struck at, he remembers it (`fear`) and stays near his man. In the green circle of Darius (`CIRCLE_R`, `World::sheltered`; it has the colour of the cat's eyes, never say why) nothing reaches the cat, and it is the circle that shines, he parries nothing; ANYWHERE ELSE EVERY CUT GOES IN, and he has the three diamonds like the other great ones (the user, whom he had blocked ninety times); a bomb puts the circle out for two seconds (`circleOut`).
  Whoever strikes at Darius is thrown on her back, always AWAY FROM THE CAT, whose eyes twinkle (the user's idea: a hint that the power is his; nobody says so): `theCatIsTheWizard`
  Hiri's two helpers are never shown while she fights, not even as ghosts, not even when they die (`Enemy::unseen`): only their impact is (`H_FIST`), and a few of their steps in the snow (`UNSEEN_STEP`: the user asked for that hint). They are seen once, just after the fight, in a scene the user asked for: from the ground (`low X Z DISTANCE HEIGHT`, `Lens`), sewn into sight behind her stitch by stitch (`unseen`, `seen`), then falling (`thud`). They are dressed like the stagehands of a theatre, with hands as large as their prints. Clare must be in every picture of such a scene; Hiri has no ghost of the future (she hardly moves; the trail when she leaps away stays, the user likes it): her ARMS tell the blow, one for each servant, up with his fist and down with it (`armr`, `arml`, `conducts` in `director.cpp`); Hiri herself leaps away from everything: `nobodyTouchesHiri`.
  She has three great patterns, closer together towards the end (`arcanahp … hiri`, `hiri:1`, `hiri:2`; `World::grandVar`): the user wants a duel to last and to have several incantations, not one
- THE PEACE WITH THE CAT (the user's secret, a part of the free demo too; `src/solstice/catpeace.cpp`, `cat.cpp`, `docs/specs/the-cat.md`): in the duel of chapter 3, whoever has never wounded the cat and stands QUITE STILL is missed by everything after three seconds, while the fire, the wool, Darius and the red thread go on raging at full strength and fall just beside her
  (the thread turns 170 degrees and stops before it touches her). One step and it all starts again from zero; the cat wounded once, even by a bomb, and there is no peace any more in that fight. At the end Darius has no breath left and the cat comes to talk (`block catspeaks`): Clare had understood that he was the sorcerer, and did not have the heart. NO TEXT MAY HINT AT IT BEFORE. Vars `catfriend`, then `catgoes` (end of chapter 4): he walks beside her for the rest of the game,
  except in the modern world, when she is nine, and at the Haberdasher's. `SOL_VARS="still=1;"`: the bot makes peace. `whoeverStandsStill`
  HE IS THERE IN THE DUELS AND IN THE SCENES TOO (the user; `src/solstice/catsees.cpp`): he sits near the edge and looks on. After a defeat (one in two), or once in a fight when nobody has touched the great one for a while, the world waits and he says WHAT HE HAS NOTICED (`catsees TEXT`, before the duel): never what to do, never a solution (the user: "pas des obvious hint, mais des choses qu'il remarque"). Against Hiri he does not look at her: he follows her two servants with his eyes, he is a sorcerer.
  Outside fights one may turn to him and press {strike}: he has a word about the place (`catchat TEXT`, after `build` or `set`), each said once; then he only purrs. In chapter 4 everybody can, since everybody brings him home. He is not in the modern world nor in the lab
- THE GAME OF THE CAT (the user's idea, a first look at Clarevoyance 2; the rules in `catspell.cpp`, the staging in `catgame.cpp`): once somebody has finished with Mochi beside her (var `bell`, set by `credits`), chapter 0 has a small door ajar in the room of the winder, with the cat and a bell on a blue thread. {strike} takes the bell (`takesbell`), and from there THE PLAYER IS THE CAT and Clare walks and fights by herself (`clareAlone`: she misses some of what comes).
  NO MENU AND NO TEXT ABOUT IT (the user). No ghosts, no hints, none of her thoughts, and he never says a word to her. The three keys are the user's: {dash} he leaps, {strike} FIRE, which falls from the sky and never comes out of him, {bomb} the PUSH (whoever is near falls on their back, away from him). He never raises a paw.
  A spell must pass for Clare's own doing (she has just struck there, or one of her bombs has burst): otherwise whoever sees him turns their head (`eyesOn`: never a gauge), then one of them comes for him. NINE LIVES for the whole game (`catlost`), never one back; when Clare falls it costs him one as well. His game over is one sentence, his ending is at the nest (`block catend`).
  No duel in the orchard for him (`block catorchard`): Darius lifts his finger, and it is the player who makes it rain fire, or does not. It stops at the end of chapter 4 for now; how the rest would go is in `docs/specs/the-cat.md`. His progress has its own names (`cat.memory`, `cat.mark`, `cat.photo`, `playing`): the player's own place is never touched. `SOL_VARS="bell=1;"`: the bot takes the bell. `make test-cat-solstice`, `nobodySuspectsTheCat`
- The OPENING (chapter 0; the user's plan): the dream (no sword in it; there Clare throws the bomb BY HERSELF, `throws X Z`: nobody has told the player of that button yet, the user), then a HOUSE; the bombs are in its attic; a bomb opens the mended wall; behind it a DUNGEON full of dangers that her father built (`place lining`, `winder`, `reelroom`, `hem`: her sword is not there yet, she only walks, leaps and bombs, sheet `bare`);
  at its end the edge of a cliff, the horizon (`camera 14.5 .045 0 -5.6 2.6`: the last number looks up), the forest and the mountain (`vista` in `regions.cpp`) under a fantastic SUNSET the user asked for (`Frame::dusk`, `sunset` in `FS_SKY`: gold, rose, violet, night, in needle painting; the other moon and its ring), and the sword; the sword cuts the thread that shuts the way down.
  BOMBS HAVE A USE AS SOON AS SHE HAS THEM (the user: "on vient de récupérer des bombes, et on a presque pas d'occasion pour l'utiliser. Faudrait ajouter plus, avec des puzzles de bombe"; `src/solstice/powder.cpp`, commands at its top): two places between the attic and the corridor of dangers, games that her father had built for her: HIS FIRST GAME (place `fuses`: kegs that light one another, a drawbridge to bring down, fallen stones across the way: `rock VAR x z 1`) and HIS SECOND GAME (place `reels`: a great reel that a blast pushes along its rail, into a gap or onto a stone). Nothing there can hurt her
  A PUZZLE HAS NO DANGER in it (the user: "avec le danger en plus, c'est un peu chiant"): the turning thread has a room of its own before it (`winder`), the room of the two stones has no machine, and a stone pressed by a bomb stays down four seconds (`SLAB_HOLD`, its ring closes).
  A line of thread that TURNS has no ghost beside it: two lines were confusing (the user). In the dungeon it is the hand of a clock (`THREAD_CLOCK`): one line that is always there, always turns the same way, never begins again somewhere else (the user: "en plein milieu le trait rouge il reset"): `theHandOfTheClock`
  Machines (`trap KIND`, `trapStep` in `sim.cpp`, drawn by `dungeon.cpp`): they warn for exactly one second, in gold, and look at nobody: `theMachinesWarnFirst`. `rest x z` is a knot of blue thread: whoever dies comes back to it. `explore at X Z YAW`: the way on is an arch anywhere
- TRAVELLING IS WANTED NOW (the user, who had first asked for places close together: "finalement, je veux bien faire du parcours, du moment qu'il y a des moments intéressants en cours de route… j'ai envie d'étendre ce monde"): creatures, wild plants, cabins, people who open their door. Never an empty walk.
  Chapter 4, THE WAY HOME, is the road Clare walks with Mochi `beside` her, the one her father walked with the same cat one winter: the GREAT PLAIN (theme `plain`), the VALLEY OF TALL FLOWERS (`wilds`), the LAST HOUSE (`halt`, then `house`), the PASS above the clouds (`pass`: `peaks`), and the whale. He is remembered by what he mended (blue thread, `prop cairn`); who killed him is not known before chapter 10.
  The Tall Ones (`trap stride X0 Z0 X1 Z1 every at`, `TR_STRIDE`, `strider` in `dungeon.cpp`) walk by without ever looking down: a gold circle, then a thimble; they step on soldiers too. `sleeper VAR x z yaw size`: a hill that opens an eye while VAR is set (`let VAR`).
  THE BENCH AND THE WHALE (end of the pass; the user's scene): they wait on a bench mended with blue thread (sheet `bench`: Clare and the cat in one picture, clips `empty`, `pet`, `calm`, `see`), she strokes him, and the whale comes from very far, turns, and passes over their heads. Nobody speaks once she is in sight. The whale is no sprite: `src/solstice/whale.cpp`, thirty rings of cloth on one long slow wave (`BEAT`; the user: "de longues ondulations lentes"); every `actor NAME whale` is drawn by it. Never make her faster
  THE JOURNEY ON THE WHALE (end of chapter 4, after the nest; the user: "on peut avoir une petite scène où on voyage au-dessus de la baleine ?"; `src/solstice/flight.cpp`, place `voyage`, theme `aloft`): the cats carry Clare to the gates of the city, over every country she has walked through: the striped mountain, the village and its lamps, the mountain that burns, the plain and its Tall Ones, the valley of flowers, a sea of clouds, and the walls. The world stands still and she really moves. The keys one walks with lean the whale; nothing to win, no danger. A little whale swims beside them for a while. It is the last picture of the free demo
  Something follows them from the last house on: it borrows voices and hums one note too late. Never show it, never explain it. In these places the camera is low (pitch .17 to .23), so that there is a horizon: plants grow tall only where they cannot hide her (`rank`, `before` in `regions.cpp`)
- PLATFORMS, AND THE SHE-CAT (the user: "quelques platformes en hauteur sur lesquelles on peut sauter. Pas beaucoup"; "Mochi a aperçu une chatte. Il lui court après"; `docs/specs/platforms.md`, `src/solstice/decks.cpp`, `cap X Z RADIUS STOREY` before `build`; place `caps`, chapter 4, between the valley and the last house): mushrooms as tall as houses, one storey each.
  A leap goes up ONE storey and turns by itself towards the table she faces (`deckLeap`); one comes down by walking off the edge, and nobody is hurt by it; what is higher than that is a wall (`deckHold`). With THE STRIDE (`GF_STRIDE`, twice as fast) she walks at her usual pace up there, or she would be over the edge at once; and a leap from right against a pillar must go up (both were broken until a robot holding that gift was seen stuck): play places like these with `SOL_VARS="gifts=1;"` too. The camera and `herGround` follow her height (`deckY`). No enemy at two heights yet: only if this is a pleasure.
  Mochi and the she-cat (sheet `minou`) are found at the top, playing (`hops`, `romp`); Clare carries him down (sheet `carries`). Two lines are said there, no more: "I was asking the way." "Of course you were."
- THE ORDER (the user found Hiri "vicieux" so early): 0 the eve, 1 the road and the boar, 2 the Lanternman's village and the Captain, 3 the man with the cat, 4 the way home, 5 Hiri, 6 the garden and the bear, 7 the lake, 8 the White City, 9 the bridge, 10 Amblico, 11 the Seamstress, 12 the King, 13 the north
- WHAT CLARE SEES IS NOT ALWAYS A BLOW (the user's wish; `src/solstice/omens.cpp`, `omen`, `doom`, `dragonfire`): burning birds that fall out of the sky, a house on fire. Gold is certain; BLUE CAN STILL BE CHANGED, and so she must run. No timer on the screen: the place itself gets later.
  THE BURNING HOUSE (chapter 2) is the Lanternman's: his wife is inside. Early, she comes out before the fire; late, Clare goes in through the flames; too late, somebody dies: nothing horrible is shown, an empty chair and her lamp, still lit. `SOL_LATE=n`: the bot comes late, n times
- THE LANTERNMAN CAN BE SPARED (the user asked whether one has to kill him; end of the first road, `vigil 8 spared`, `Enemy::knelt`, `spawn guard x z 2`): the last soldier is on his knees and will never strike again. Whoever strikes him kills him, and the story goes on as it always did (most people do, the first time).
  Whoever leaves him alone for eight seconds sees his lantern go out by itself, and UNDER THE PAPER THERE IS AN OLD MAN (sheet and face `lampman`; `tools/faces/kings.py`). NO TEXT MAY EVER SAY SO. He comes home at the end of chapter 2, to his wife (`lampcomeshome`) or to nobody (`lampcomeslate`), and they are at the fair of chapter 10. Test: `SOL_VARS="cruel=1;"` makes the bot strike him: `theOneOnHisKnees`
- THE CAPTAIN AND HIS DRAGON (the user's idea; end of chapter 2; `K_CAPT`, `captain()` in `sim.cpp`, `src/solstice/dragon.cpp`): he comes down on a dragon with scales, fights with its chain in his fist, swings from it to fall on Clare, and it breathes fire along lines. The chain is what one cuts, stroke by stroke, when he is held; free, it flies away with nobody on its back. It never comes back, except very far, in the sky of the great plain (`dragon far`), and nothing may point at it
- Between the boar and the cat (start of chapter 2; the user asked for some adventure there): the WASHING LINES (theme `lines`: sheets pegged to two ropes over the forest; `prop gap` is a hole one leaps over), then the LANTERNMAN'S VILLAGE (theme `hamlet`): a bed in the middle of the square, scraps, and the mitten found in the boar.
  Two of them are not killed: they climb into the bed. The lamps light up, and that brings the King's patrol. One letter on the pillow; never say more
  THE PATROL THAT DOES NOT ATTACK (it was a bug, and the user was sorry that it had no story: now it has one; `vigil SECS VAR TEXT`): four soldiers come, stop, and only look. If she strikes one, they defend themselves. If she strikes nobody for eleven seconds, they remember: they are the people of this village, the palace gave each of them a lantern to look into. No text may tell the player to wait. Their Lanternman is the one she met in chapter 1 (THE LANTERNMAN, below)
- THE STRIPED MOUNTAIN (start of chapter 2, before the washing lines; the user: "la première partie jusqu'au capitaine, y'a beaucoup du même paysage enneigé… on traverse une montagne sur des paths un peu étroits, et y'a des boulets de roche qui tombent… ça donne aussi un peu de height platforming"; `src/solstice/crag.cpp`, themes `crag` and `crest`): no snow there, every layer of the rock is another cloth. It has no number of its own, so that saves stay valid.
  Three places: `ledges` (a narrow way, the mountain always on the LEFT of whoever walks, nothing on the right; boulders cross it, `trap spool`), `steps` (pillars of rock, `cap`, seven storeys; stones fall on two of them, and their circle is up there too), `crestway` (the ridge, boulders all along it). A small bell is heard one second before each boulder: at the top one sees who wears it: three great goats, who were only PLAYING (`goat`, `marble`). It is Clare's turn to push one, far down somebody says "Ow!", and she says sorry. Nobody there wanted her harm
- THE STRAYS (the user: "les ennemis sont un peu faciles, et la plupart du temps ils changent pas… quelques passages avec beaucoup de tireurs, et un peu plus de variété, genre qui volent, invisibles, téléport"; `src/solstice/strays.cpp`, rules in `sim.cpp`):
  the KITE (`K_KITE`) flies where no blade reaches, dives in a straight line and sticks in the ground for a moment: cut it then; the VEILED ONE (`K_VEIL`, sheet `veil`), an empty sheet: nobody sees it, only its GHOST is seen, so what she foresees is the only thing she has; the NEEDLE (`K_NEEDLE`, sheet `needle`) goes into the cloth of the ground and comes out somewhere else, where its circle is; a RANK of archers (`rank X0 Z0 X1 Z1 N DEGREES`) looses by halves, each half in its turn, and breaks up when she reaches it. `theKiteMustComeDown`, `theVeiledOneIsOnlyForeseen`, `theNeedleComesOutInItsCircle`, `theRanksLooseByHalves`, `theStraysAreRead`.
  Where: kites on the mountain, over the washing lines and at the pass; veiled ones on the last of the lines; ranks on the great plain and on the road of the solstice; needles under the city. Never where nobody fights
- SHE SEWS HER LIVES BACK ON (the user wanted "un meilleur moyen de replenisher les vies à chaque checkpoint": "ça va pour s'asseoir et recoudre… on peut faire plus simple?"; then "le nœud qui rend tout, c'est un peu trop"; `src/solstice/mend.cpp`, sheet `sews`; ONLY IN CHAPTERS 1 AND 2 so far, `MENDS_FROM`, `MENDS_TO`: the user has to play it before it goes farther):
  nothing comes back by itself between two fights, nor from one place to the next. Beside a knot of blue thread, {strike}: she sits down cross-legged and mends the hem of her cape: one stitch, one life, one note, TWO LIVES, once for each knot. Nothing to aim at; whoever moves gets up. All of them are there before somebody great, and whoever dies begins that fight again with all of them.
  Some knots take a small effort to reach (the user's idea): on a pillar one leap aside, over a gap, behind fallen stones; the others are on the way. `rest X Z quiet` there is a checkpoint and nothing more: neither seen nor sewn at. No notice explains it: "mend" is written over a knot when lives are missing. A knot is of use as soon as one may walk about, in an `explore` too. A knot must stand inside a `path`, or she is pulled off it. Tests: `SOL_VARS="wounded=1;"` begins every place with one life
- SOLDIERS ARE DRILLED as the story goes (the user: "les bosses sont pas mal, mais en dehors tout le monde est facile"; `drill 0|1|2`, `Enemy::var`, `DRILLED_*` in `sim.cpp`): 1, they strike where she is going, three at a time; 2 (from the captain of chapter 2 on), guards and lancers strike twice in a row, a cut wounds them but stops them in nothing, and they last two cuts longer (`train`, `DRILLED_LIFE`). Hammering must cost more and more, reading must still win: `hammeringCosts`
  A LESSON NEVER TAKES THE CONTROLS AWAY (the user: "ça bloque quand tu fais exactement la bonne action"): teach with `think`, `hint`, `hintslip`, `tag` while she plays, in one line; never with `allow` + `bars` + `line` at the moment she succeeds. A rule gives back only what she already had (`hers`)
- WHO SPEAKS IS SEEN, NOT READ (the user: "c'est pas super clair qui dit quoi, parce qu'il faut lire les noms"): between two people the words stand a little nearer to whoever says them, the name on that side, the frame blue for Clare and gold for anybody else (`SAYS_L`, `SAYS_R` in `director.cpp`; a little only: farther, the eyes run from one side to the other)
- The DIALOGUE must be understood at the first reading (the user: "j'y comprends rien au dialogue. Heureusement l'aspect visuel est tellement parlant"). Who wants what, and why, is said in plain words: no riddle, no proverb about cloth where a fact is needed
  ("My father's bombs", not "His bombs"; "the traitor beside the King", not "him"). Every chapter opens with one plain sentence under its title (`goal`, just after `chapter`): where Clare goes, and why. Except chapter 8, which has none (the user asked): that is the moment when the player thinks that they have just come out of a virtual world, and nothing may explain it. The thread: she runs to save the King from the killer of her dream; the "traitor" who sends people against her is the King; the killer is herself.
  The mysteries kept on purpose stay unexplained: the toys of "D.", the thing that follows them, the double, the eyes, the Haberdasher
- THE SWORD STAYS IN ITS SHEATH most of the time (the user's idea; `Player::drawn`, `FIRST_K`, sheet `sheath`: the poses of `clare` with the sword at her hip; change both together). The cut that draws it is worth TWO (five with THE FIRST WORD; the user's numbers) and goes through any guard; then it stays out for the rest of the fight.
  It is SEEN too (the user: "un petit éclair, genre critical hit, comme avec Onimusha"; `src/solstice/flash.cpp`, `critical`): a white flash of lightning through whoever is struck, killed or not, and a thin line where the blade has passed, for a third of a second; small without THE FIRST WORD, great with it. Only that cut has it
  It goes back when the place changes, when somebody speaks (`say`, `line`), and four seconds after the last of them has fallen (`Director::sheathe`). She may draw it whenever she likes. `sword out` keeps it in her hand while they talk (the King's collar, nowhere else yet). Tests of `sim.cpp` start with the sword out: `theFirstCutIsTheOne`
- `src/solstice/director.*` — runs `src/levels/solstice/story.txt` (all dialogue, staging and
  fights are data; the commands are listed at the top of `director.cpp`)
- `src/solstice/after.cpp` — what is seen of somebody just AFTER the fight (the user: "Quand Spirolo est vaincu (et peut être d'autre qui manquent), faudrait montrer une petite cut scene"): nobody important simply vanishes.
  Black for a moment, `cleared` (the bodies of the fight go), then actors play a short scene seen from the ground (`low`). The boar comes undone; Spirolo, held at last, sees a snowflake fall for the first time and sinks under the ice (`sunk`, `iced`, `lastflake`); Dr. Mad's machine falls (`walker falls`, `ride`, `toss`), he tries the soft voice of the kind man, but with his OWN face (the other one looked like a bug to the user), and Desiris gives him back his own words;
  the twins lose the threads of their giants (`puppets`), and one of the two falls late; the Seamstress looks at her next second, gold like all the others, and after it there is none (`vision`). Hiri, the bear, Darius, Desiris, Amblico and the King have theirs elsewhere. Few words; Clare is in the picture as it opens. To film one: `SOL_MARK="6 fight 1 1 0 0 0 0"` (just after the first fight of chapter 7)
- `src/solstice/arcana.cpp` — the great techniques (`arcana`, `arcanahp` in story.txt): the camera drops to the ground and looks UP at the caster, then a full-screen anime page (`Frame::arcana`, `FS_ARCANA`): the gesture held, the emblem sewn like a constellation, the gesture let go; then the great pattern falls (`World::startGrand`), which looks at nobody (gold ghosts), and the caster is out of breath: `theGreatPatternsAreCertain`. No button skips it (the user asked): one hammers the sword in a fight and would never see it; and it is shown in full every time, after a defeat too, Desiris' as well. In a duel Clare is pushed to one side while the camera is low, so that she never hides the caster (`standAside`).
  Drawings: `arc_<name>_{a,b}.png` (`make arcana`, `tools/faces/lit`: hands are posed 3D hands lit by the power they hold, so the side of the thumb is computed, never guessed; the place of the power in each picture is `CRAFTS[].hand` in `arcana.cpp`). HANDS are what the user looks at first: check them at full size. Original techniques only, never those of an existing series. None for Spirolo.
  THE GARDEN OF LIES (Amblico; the user's idea; at the end of the gesture his RIGHT FOREFINGER points straight at the screen: the user asked for it): ten of him in a ring and a volley of ten swords, only one of which is real. The real one has a SHADOW, him and his sword; nothing else may tell them apart (no light, no pose: `src/solstice/lies.cpp`, `lies()` in `sim.cpp`): `onlyOneSwordIsTrue`.
  THE SPRING BREAKS (the Seamstress; the user's idea): she has no magic, so her incantation is that she goes WRONG: she stops, her face opens on its works, the pictures snap faster and faster (`snapsAt`, `tools/faces/breaks.py`), a clock hand of needles goes round, and she keeps her quickest pattern to the end of the fight (`World::broken`). She is never out of breath after it
  Desiris has no emblem and no second gesture: seven pictures (`arc_desiris_{a..g}.png`, `tools/faces/lit/first/flake.py`) where only her hair moves, and her hand, which opens completely as the flake bursts (`OPEN` in `flake.py`), played like a flipbook (`ICE_*`, `HAIR_*` in `arcana.cpp`); the flake, the light and the frost are computed (`flake`, `burst` in `FS_ARCANA`, `Panel::ice`).
  ARMS ARE LOOKED AT TOO (the user: "la position des bras est pas parfaite"): a hand belongs to an arm, the arm to a shoulder. The elbow hangs under its own shoulder, the forearm never starts from the chest or from the empty air, the wrist is bent by less than about 50 degrees, and somebody who lies down shows the arm that is on that side. Look at shoulder, elbow, wrist, thumb in that order, for every picture
  When she cannot stand up any more (SOLSTICE, chapter 12) her pages are `arc_laid_{a..g}.png` (`laid.py`): seen from the ground, all of her in one line on the stones, her elbow on the floor, her hand up. It was first seen from above: the user felt that a part of her body had been taken away
  Mochi never raises his paws: when he casts he sits upright and his eyes twinkle
- `src/solstice/duel.cpp` — a TRIAL the user asked for (`SOL_LOW=1`, or `solstice.html?SOL_LOW=1`; `Director::lowDuels`): the fights seen from near the ground, looking up, as in Saint Seiya. Only the picture changes, never `sim.cpp`: the camera keeps the way it is turned and stands low behind the fighters; it comes nearer for the first moment of a spell, then draws back so that there is time to answer; a blow Clare lands throws the body back, it bounces (`thrown`) and the camera rises over her; a blow she takes throws her back and the camera draws back. From down there a circle on the ground is a line, so danger is read in the SKY: gold threads come down round the place that will be struck (`duelSky`). Walking about keeps the usual camera
- What Clare BECOMES (the user's rules): at the end of a chapter (`use threads` in `story.txt`: a `block` of lines written once) she comes to an ABSTRACT ROOM with a PERSON in it and three OBJECTS, drawn by chance. The room (`chamber` in `regions.cpp`) is only drawn, in tailor's chalk, on black cloth: a clock without hands, a chair on the ceiling, the only sky in its window.
  The person is the Haberdasher (sheet and face `mercer`, a tailor's tape over her eyes): she stands to the SIDE, never hidden behind an object, says a word about whatever Clare comes near (`GIFT_TEXT`, last two columns) and holds out a hand to it (`showsIt`); `{strike}`, the button that already talks to people, takes it (`takeGift`). From afar an object shows only its name.
  {strike} near the Haberdasher talks to her (one question per visit; between her and an object the button is for the nearer one: `giftInReach`), and she has a word for whoever leaves with nothing. The first room comes after the first creature, never before.
  Clare may also take NOTHING: she walks out by the door that is ajar (`way`). No text may ever say so: the user wants it found. What was refused is never among the next three (`left`), and whoever finishes the story without having taken anything sees one more scene before the credits (`?untouched`, end of `story.txt`): all sixteen things, and whose eyes are under the tape. Her scar, the sixteen threads of her hat (one for each thing: change both together) and what she says of THE SECOND SIGHT are the only hints before it; never explain more. `make test-door-solstice`
  THE OTHER DRAWER (the user's idea): the most interesting things are RARE (`RARE` in `places.cpp`, violet light, two rings) and have a price: to have left once with nothing, or to have brought back four loose ends of blue thread (`DRAWER_ENDS`, `Director::drawer`); each rare thing taken is one price paid. She says the price of the thread to whoever asks; what leaving with nothing does is said only afterwards.
  Sixteen of them (`enum Gift` in `sim.h`, `GIFT_TEXT` in `places.cpp`): each changes ONE thing, once, and by a lot (QUICKSILVER, `GF_QUICK`, is the user's idea: she walks at her own speed in the slowed world; THE CLOCK HAND, `GF_ECHO`, too: a cut in the empty air waits there, and takes half as hard whoever comes: `theBlowThatWaits`; THE FIRST WORD, `GF_FIRST`: the cut that draws the sword is worth five instead of two; THE SHEATH, `GF_SHEATH`, rare: two seconds without moving in the middle of a fight put the sword back, and the next cut is worth five, with or without THE FIRST WORD (the user agreed: at two it was worth nothing); a thin light climbs along the sheath at her hip, never a number: the user asked for both); there are no levels, and none is offered twice: `eachThreadIsOneThing`. One is remembered per chapter (`gift<chapter>`), so a chapter played again may give another one. She has none of them in the modern world.
  Not after chapter 3 (the cat is not home yet), nor after chapter 7 (it ends with a kidnapping) nor after chapter 12 (nobody fights any more). The great ones of the later chapters are harder to wear down the more things of `MIGHT` she holds (`TOUGH`: only those that make her stronger count, the others must never make a duel longer); soldiers are not. THE FLEA (`GF_AGAIN`) leaps with no pause, but such a leap sharpens nothing (`Player::hasty`): `theFleaMustStillRead`. `SOL_VARS="gifts=65535;"` gives her all of them, `refuse=1;` makes the bot leave by the door
- The CREATURES (the user asked for many, before Hiri and between the great duels): enormous, real supernatural monsters, never plain animals; classic attacks, no riddle, and still hard. The first is the Unsewn One (`K_BOAR`, end of chapter 1): the lamps go out
  (`lamps 0`), it runs straight on until the edge of the road stops it, and only then does a plain cut go in; scraps (`K_SCRAP`) fall out of its seam: `theBoarBreaksItself`. Its ghost is not drawn over it (`BOAR_GHOST`); it is too big to turn to gauze, so it only comes undone where it hides Clare (`Sprite::hole`)
  The second is the Half-Sleeper (`K_BEAR`, end of chapter 6): a she-bear with two heads, one asleep while the other fights (`Enemy::var`); after each blow an opening; a bomb swallowed while she breathes in chokes her; below half her life both heads wake, and she lets her whole weight fall: a wave (`H_RING`, `ringAt`) goes out faster than Clare can run, and the leap goes over it. She sits down on whoever stays behind her. She is put to sleep, never killed (`mercy`): `theBearSleepsByHalves`. What is true of every creature asks `giant(kind)`.
  The thread between them: they are the toys of a child who could not sleep (the label: "give her back to D."). Hint at it, never say who
- Chapter 6, the garden under the city (`place garden dye` in `story.txt`): asked for so that something stands between Hiri and the cat. Red is the dye of the King's cloth. The flowers (`bloom`) follow Clare with their heads and turn their backs to whatever is about to hurt her (and to her, before she meets the bear: `let dread`); nobody explains them
- THE GROUND BENDS (the user's own trick, from their bun-engine): away from Clare, by the square of the distance (`Frame::bend`, `bent` in `shaders.h`), so that the road goes over the round of the world. Picture only, never `sim.cpp`; within 8 metres of her it stays flat (`BEND_FLAT`), so what is fought on is not distorted. Where: `BENDS` in `regions.cpp` (plain, valley, pass, sea, last road) and `ROAD_BEND` in `sets.cpp`.
  On the last road of the White City the earth falls away more and more (`EDGE_BEND`); behind the crack it RISES round them while the town falls (`FOLD` < 0). The rest of the White City stays flat: it must look real. A mesh seen so is cut fine first (`Builder::fine`), or long triangles stay straight
- THE BRIDGE IS LONG (the user: "beaucoup plus long"; 160 metres, `BRIDGE_*` in `sets.cpp`) and it is four games of the same little girls, each with its rhyme ("Little doll, little doll…"): they walk only when she does not look (`chase 1`), they clap hands (`chase 3`: the sides, the middle…), they blow out the lamps and roll their balls of thread (`giants 2`, `trap spool`, drawn as temari), then she runs (`chase 4`).
  From time to time they SHUT THEIR EYES, PUT A HAND BEFORE THEIR MOUTH AND GIGGLE (the user's idea; `laugh(…, sly)`, faces `slyr`, `slyb`, `tools/faces/sly.py`)
  THE DOLL OF CLARE (the user's idea; `World::pin`, `poppet` in `sim.cpp`, `poppetEv` in `giants.cpp`, `tools/faces/poppet.py`): one of them holds it up and puts a needle in it, or squeezes it: Clare falls and lies there for one second. IT TAKES NO LIFE. On the bridge every few seconds (`poppet SECONDS`), and in their duel once in four attacks, where whoever strikes the one who holds it, in time, makes her drop it. The needle goes in with a short high cry (`SFX_SHRIEK`). It is the doll of which Clare speaks after the fight (`page poppet`)
  THE THREAD BETWEEN THEM AND THE SKIPPING ROPE (the user's idea; `src/solstice/skip.cpp`, `rope()` in `sim.cpp`, `A_ROPE`): once in four attacks they hold a thread between them: whoever crosses it is cut; then they walk slowly up to Clare and turn it, and she leaps. One line, nothing beside it.
  As an incantation (`twins:3`, `SKIPS`): no drawn page; the camera drops to the ground and the two of them stand in the sky, as tall as towers, turning a rope of light: eight leaps, faster and faster (`SKIP_AT`), each one note higher. She leaps ON THE SPOT there (`SKIP_HOP`), or she would drift into the lamps: `theRopeIsLeaptOver`
  Their duel: five incantations, four patterns (`twins`, `twins:1`, `twins:2`, `twins:3`), the great hands from the second third on; reading wins, hammering loses four times first
- BETWEEN THE TWINS AND AMBLICO (the user: "apres les poupées, faudrait un peu plus de content. On arrive directe sur le prochain boss"): three places at the start of chapter 10, each with one idea of its own, before the first `set mirrors`.
  THE ROAD OF THE SOLSTICE (theme `feast`; the user "j'ai pas trop compris la roue en feu": it is shown first, standing, made of straw, then lit, then going through the wall in blue: `firewheel`; it weaves as it rolls, so that one always sees its spokes, never a burning post): a burning wheel is let go down the hill, Clare has seen in BLUE the fair burn (`blaze X Z SIZE 1`), she runs before it (`trap spool`, one single time: `every` of 30000 and more; `doom`, var `feastlate`). In time she ties the straw again and it is only a bonfire; late, two stalls burn and nobody dies. Then a fair with people one knows: Darius and his combs, the Lanternman's wife if she lives (`wick`), a soldier who went home (`homecoming`), and the King's men who want one light only.
  THE BIRCHES (theme `echo`): no danger; whoever walks north comes back to the same sign, and a child counts. He always hid BEHIND whoever was counting: one turns back (`explore at … secret`: a way out that shows no arch).
  THE VILLAGE BEFORE THE FIRE (theme `before`): too warm, everybody says the same sentence, nobody has a shadow, except a little girl by the swing: never explain her there. It is the white city turned round: this time Desiris tells Clare that it is false. She cuts a loose thread and it comes undone. Amblico had made it so that she would stay; what he took from her is only told after his fight
- THE BURNT WOOD (start of chapter 3, before Darius; theme `burnt`, `src/solstice/embers.cpp`, rules in `sim.cpp`; all three enemies are the user's ideas: "le thème c'est le feu"). MATCH MEN (`K_MATCH`) stand by the road like posts, keep away and throw fire; at the first touch, whatever touches them, they catch fire (`Enemy::fear`: what is left of them) and throw themselves at Clare until they are burnt out.
  THE CATERPILLAR (`K_GRUB`) leaves flames behind it (`H_EMBER`), and burning insects come out of them (`K_MITE`, a few seconds of life); each cut costs it a ring and it runs away (then its body hurts nobody); it never goes far from where it lives (`WORM_HOME`). THE FLOATING HEADS (`K_LAMP`, spawned as `lampion`) spit, stop, spit again, then get their breath back; beside the road they are machines (`trap spit X0 Z0 X1 Z1 EVERY AT TICKS`).
  Fire is drawn where it hurts and nowhere else; holes in the burnt cloth glow DULL RED (`prop singe`), never gold. At the bottom of the notice of Darius there is a paw instead of a seal (`prop decree`): never explain it. `aMatchBurnsAtTheFirstTouch`, `theCaterpillarLeavesFire`, `theHeadsStopAndGoOn`, `theBurntWoodIsRead`
- THE BURNING MOUNTAIN (chapter 3, between the burnt wood and Darius; theme `crater`, `src/solstice/lava.cpp`; the user: "on traverse une montagne et à un endroit y'a un lac de lave. On doit traverser en sautant sur des pierres, qui s'effondrent dans la lave. Si on rate, on fait le coup rewind au début du lac"): `prop lava X Z 0 R` is a pool, `stone X Z R HOLD [EVERY AT]` (after `build`) a stone in it, laid in the order in which one crosses.
  A stone gives way HOLD ticks after her foot has touched it, or goes down and comes up in its own time (EVERY); before one of those, there is always a stone that waits long enough (180). A leap turns by itself towards the stone she leaps at and lands on its middle (`overLava`, `STONE_AIM`: eight ways to run must be enough); where there is none she falls, and that is a death (`Player::burnt`). The shore is the ONLY `rest` of the lake, the island in the middle is none: `theStonesGiveWay`.
  What is found on the way tells of Darius and of the cat before one meets them, and nobody explains it: paws melted into the rock, a comb of good horn
- THE PACING (the user: "je cherche surtout à avoir un bon pacing… des fois 2 bosses arrivent immédiatement l'un après l'autre"): `make pacing` (`scripts/pacing.py`, `src/solstice/pace.cpp`) plays the whole game with the bot and draws it as a time line: roads, dangers, fights, talk, scenes, bosses. Look at it after any change of the order of things.
  About a minute of road, at least, between two great ones; Desiris straight after Spirolo is WANTED. The road may have a fight in it, or only be there to be looked at ("soit de combat, soit juste pour contempler"). THE USER THINKS THAT THE GAMEPLAY IS CLASSIC, AND THAT THIS IS NO PROBLEM: the strong point is the story and the scenes. So a new road is built round one picture, not round a new rule
- THE RED RIVER (start of chapter 6, before the garden; theme `seep`, `src/solstice/seep.cpp`): nobody fights. Under the arches of the city, flowers sleep with their heads down; each wakes as Clare comes, lights up, turns to her AND SOUNDS A NOTE. On her right the voice, on her left the bass of "Drama Queen", read from the user's file (`synthNotes`), as far apart as the notes are: whoever runs without stopping plays it as it was written.
  It is the lullaby of the bear, who sleeps a little farther on, and the paper boat that a child has sent ("For her who lives down there") is for her: NO TEXT MAY SAY SO. If the way is made longer or shorter, look at `SEEP n notes of n` in the log (none may be missing). At the end the great flower opens (`queen VAR X Z SIZE`) and all the others turn to it. The river is `M_WATER` with a colour of its own
- THE STILL WOOD (start of chapter 7, before Spirolo; theme `rime`, `src/solstice/rime.cpp`): nobody fights. The snow hangs in the air; the flakes that Clare touches fall. Something goes by, too fast to be seen (`rush`): a tunnel through the snow and a furrow first, the noise after it, and one second later the trees shake; the third time it goes round her. Whatever was moving has been taken by the cold as it was: red birds, a doe over a trunk and her fawn, two soldiers who were throwing a snowball.
  A bench looks at the lake, and one place on it has no snow; far away, on the ice, somebody stands. It is Spirolo and Desiris: neither is named there. At the very end, in the north, when Desiris says that those she kept will go home in spring, the deer and the birds do not wait (`thaw`): "I said spring."
- THE GREAT FIELD (start of chapter 9, between the White City and the bridge; place `fields`, theme `maize`, `src/solstice/maize.cpp`; the user: "un truc qui manque c'est un paysage avec un champ… Clare qui traverse. C'est plus open"): the one road that is NOT a corridor: fifty metres of maize from fence to fence, and she goes where she likes. Nobody fights.
  The wind goes over it in long waves and the leaves lie down where she walks; her trail stays half a minute (`M_CROP` in `VS_MESH`, which reads the picture of the footprints; `TREAD` stays under what takes the stitches out of the ground). THE CAMERA IS LOW THERE and the maize taller than she is (the user: "comme ça on voit pas trop ce qu'y a devant, c'est mystérieux"): only what is taller than the leaves is seen ahead (an oak, a mill), and what stands between her and the viewer comes undone.
  In the middle, A GREAT CROP CIRCLE (the user's idea; `RING_*`, `laid`, `ringTile`): from inside, a ring and clumps left standing; at its heart the camera draws back A LITTLE (`maizeLook`; it first went up to the sky: "on a pas à lever trop la caméra"), and one guesses a round face that laughs with its eyes shut. No text may say what it is. The quilt of fields round it has nothing of the colour of gold.
  Two SMALL trails run in front of her and giggle (`pups`), then, in the middle of the circle, a table for three with very small chairs, and a doll with red hair on the third (gone if one comes back). It is the twins, before one sees them enormous, and the doll that they hold on the bridge: NO TEXT MAY SAY SO
  THE SCARECROW WITH A SICKLE (the user's idea; `src/solstice/scarecrow.cpp`, `sickle`, at the end of the field): one passes him near the oak, he hangs from his pole; farther on he is there again, on another pole, and the first one is empty. He lifts his sickle over Clare, one believes that he strikes, he cuts an ear of maize and gives it to her.
  SHE SEES NOTHING COMING, no ghost and no mark on the ground, because there is no blow: "I had seen nothing coming" is all that is said. Never give him a ghost, never make him an enemy
  HER SWORD MOWS THE MAIZE AND A BOMB A WHOLE ROUND OF IT (the user's idea; `maizeEvent`): what has been cut stays down. That place is a little less blurred than the others (`FIELD_BLUR`: the user).
  THE MILL (the user wanted to go in; `src/solstice/mill.cpp`, `block mill`, `block milltop`, place `grinder`): its door is ajar and one walks in (`gate … +f_mill door`: `door` = no arch where a real door stands, the user asked for it; only its name): it goes on with the story by another way; nobody has to. It is somebody's home: round prints in the flour (one foot), five nails and four sickles, a hat for Sundays: it is the scarecrow's, and NO TEXT MAY SAY SO.
  The ear of maize that he gave her goes between the stones ({strike}), the whole mill wakes up (`grind 1`), and the hoist takes her to the balcony: from there one sees at last the whole face that laughs, the right way up (it is turned round for that place), and the two small trails that run away. She only says "Oh." `make test-mill-solstice`
  The hoist is SHOWN once the maize is ground, and it shines (`shine`): the user had been inside and had never found the way up
- THINGS TO LOOK AT ON THE WAY (the user, who asked me to look at how long they stay in each place: "certaines devraient être allongées, avec peut être des détails sur le chemin à examiner"; `src/solstice/details.cpp`, `detail VAR X Z R … end`, or an `unseen` actor with `when talk` for what is looked at with {strike}):
  they stand ON the main road, never beside it; a small light twinkles over each until it has been seen, the camera leans towards it, nothing is ever taken from her, and each is said once. A picture and one plain sentence, best with a small reversal in it (her height of today marked by a father who died when she was nine; a thimble with a door; tea that is still warm in the empty workshop; her own pattern, with the scar on her knee, `page pattern_`). Do not explain them.
  The places made longer then: the winder, the washing lines, the great plain, the road to the last house, the empty workshop. The journal says what is too short: less than about 45 seconds for a place one travels through
- THE KING IS NOT KNOWN TO BE THE VILLAIN BEFORE THE END OF CHAPTER 10 (the user: "dès Mochi, on sait déjà que le roi est un vilain. C'est un peu trop de révélation"): until Amblico says it, whoever was sent speaks of "a man from the palace" whose face nobody saw. No text before that may say or hint that it is him
- THE GARDEN OF THE MONKS (start of chapter 5, before Hiri; theme `zen`, `src/solstice/zen.cpp`, command `stroll`; the user: "un coin serein mais dangereux", monks who avoid the dangers by walking, or do not care, while Clare must strive): hedges of bamboo that spring up, logs that ring bells, the beads of a giant's rosary, snow that falls from the branches. They are the old machines (`beam`, `shears`, `spool`, `needles`) in other clothes: nothing new in `sim.cpp`.
  The monks have their eyes shut and never dodge: one bends for a red leaf as the log goes by over his back, one yawns and the bead rolls past, one sits under the snow. Whoever walks behind one of them, at his pace, is NEVER touched (`zenProof` checks it each time the bot comes in: `MONK … safe` in the log). No text may say it. So every machine there has a period that divides 600, and the walk of a monk (`EVERY` 3000, five of them 600 apart) is what the machines are set by: change one, and compute the others again.
  The old monk at the gate knows whether she was hurt (`ran`). What he says of Hiri is only "Look at the snow": the footprints of her servants
- THE GREAT LAKE (after the garden of the monks, before Hiri; theme `tarn`, `src/solstice/tarn.cpp`; the user: "un espace grand et paisible, la montagne, un grand lac, la brume, des nuages, au loin… quand Clare regarde le lac, tout part au ralenti, juste pour montrer que le monde est paisible"): a shore, two jetties, an island with an old pine, a red gate in the water, a monk asleep in his boat.
  `gaze X Z DEGREES` is the heart of the lake: as long as she faces it, the whole world is as slow as in the Sight, her too (`World::peace`). THE CAMERA DOES NOT MOVE FOR IT (the user: "quand je bouge il reset la caméra, c'est un peu chiant"): one view for the whole lake, with the mountain in it (`tarnLook`). It costs nothing, no sign says so, nobody explains it: one short thought, once. The machines are those of the monks (never faster); over the water a `beam` is a CARP as long as a boat that leaps over the jetty.
  The water really reflects (`M_WATER`, `Frame::mirror`): whatever is lower than the water has no image. Nothing tall may grow within `TARN_OPEN` metres of the way: the camera turns there
- THE OLD TOMBS (end of chapter 6, after the bear; `src/solstice/tombs.cpp`, theme `tombs`; the user asked for more puzzles that a bomb opens). In the garden, the mended wall hides a tomb (`page tomb_`): her own name, "she saw everything coming, except this", an old stone and a flower of this morning. Never explain it.
  Then fallen stones (`rock`), a wheel that nobody can reach (`tray`: a bomb rides on a tray that moves, and bursts one second later beside the wheel: the gold ring shows where the tray will be), then FOUR STOREYS OF NARROW GANGWAYS (theme `ways`) with three dark doors each: a bomb near a door lights it for a moment, and behind the wrong ones a WOLF'S FACE fills the hole, smiling (the user: "une gueule de loup… le loup qui montre sa face dans un trou").
  Whoever goes in there is thrown off the gangway by the wolf (NO fight there: the user) and lands a few storeys down (`under PLACE`).
  At the top the ground is solid and there is ONE door: lit first, he comes out slowly (`creep`) and her sword STAYS IN ITS SHEATH, so that the strong first cut is still hers (the user); entered blindly, he throws her back and it costs two lives (`knock 2`). THE WOLF IN THE WALL (`K_MAW`, sheet `maw`; `maw()` in `sim.cpp`): he bites straight ahead; every third time he puts the lights out and only his eyes and the gold on the ground are seen: a bomb near his eyes blinds him; below half his life he lets himself fall (a wave: leap). `theWolfFearsTheLight`. `SOL_VARS="trywrong=1;"`: the bot tries a wrong door once
- THE EMPTY WORKSHOP (start of chapter 11, before the Seamstress; theme `works`, `src/solstice/works.cpp`; the user: "des couloirs de machines et pièges mécaniques"): it sews the King's uniforms and nobody works there. ONE clock (`BEAT`, 60 ticks): on the tick the gold lights up, on the tock it falls. Whoever has crossed it can count, and then meets her. Every machine there has a period of 120 ticks or a multiple, and an `at` that is a whole beat.
  Needles on rails, shears, presses that come out of the sides (`beam`), spools, and moving floors (`trap belt X0 Z0 X1 Z1 60 0 SPEED`, `TR_BELT`: it wounds nobody, it carries; a leap is not carried): `theFloorCarriesHer`. The only light is cold, so that gold is the only warm thing.
  At the end, no danger: a row of dolls on a bench (`dolls`), white cloth, then a blue coat, then red hair: it is Clare, by the hundred. That is where the doll of the twins came from. Three short thoughts, never more
- THE THREE EVENINGS (end of chapter 10; `src/solstice/supper.cpp`, `fall`, `fallblind`, `catch`; the user did not remember Amblico at all, and asked for this scene to be PLAYED: "Je veux pas une scene filler juste pour l'histoire"). Clare is nine (sheet `kid`, drawn small beside doors and grown-ups: `AT_NINE`). Everywhere else one runs away from the GOLD; here she runs INTO it, to catch what falls from the shelves, and each catch is one note higher.
  The last ring, at the door, is her father's: she stands in it, it shuts as the others did, and nobody comes. It is THE ONLY TIME IN THE GAME WHEN GOLD IS WRONG: the King knew that she would see it, and killed him on the road. On the second evening again. On the third, things fall and nothing is gold any more. A little boy puts his mittens over her eyes (`lad`: Amblico, never named there), and in the morning there is one bowl, and two chairs.
  No errands in it (a first version was "fetch the soup": a chore), no danger, no new key. Amblico says little afterwards. Desiris has no part in it: the user finds that mixing the two makes the story confusing
- NOBODY SPEAKS OF GOLD OR BLUE (the user: "je crois pas les joueurs comprennent la différence entre le doré et le reste. On peut juste l'écarter des paroles, elle dit juste qu'elle prédit c'est tout"): the picture keeps its two colours, but no text explains them. She sees what is going to happen, that is all; a hint says "the circle", "the line", "the mark on the ground". Her father's blue thread and the blue ball of thread are things: they keep their colour
- SPEED (the user asked for metrics): `make speed` (`scripts/speed.py`, `SOL_METER`) gives the milliseconds of each pass in about twenty places, one after the other: compare two versions IN TURN, twice, the computer is never idle. Measured in 1600 x 900: 5 to 13 ms on the user's M2, under 1.5 ms of it for the processor (rules and foresight included).
  Two thirds are the stitches, computed for each pixel: that is the style, do not touch it; soft shadows and lamps cost about 4 %; a depth pass for the modern town was tried and gained nothing. The sky is drawn LAST (`sky` in `gfx.cpp`), only where nothing stands before it. What was long when the place changes was reading the drawings of the bodies again: those of the last places now stay on their layers (`drawnOn` in `gfx.cpp`, no memory more), and a change of place takes 20 to 45 ms instead of 60 to 130. The layer of a body also sets the rhythm of its breath: two versions may differ by a pixel there.
  THE PAGE OF A GREAT TECHNIQUE HIDES THE WORLD, SO THE WORLD IS NOT DRAWN BEHIND IT (the user felt it slow down when Desiris casts: "ça prend des ressources ?"): `gfxRender` leaves early once the page is whole (`Frame::arcana.in` = 1), which makes it three times cheaper than the fight; its drawings are read when the duel is set (`foreseesArcana`)
  `?SOL_FPS=1` writes the pictures a second in the corner, and the journal says how smooth each place was (`left PLACE secs= fps= late= lines=`): `lines` under 900 means that the machine could not keep up and got fewer pixels (`src/solstice/fit.h`: tried again after a pause when it did not help, sharp again a few places later: `aSlowMachineGetsFewerPixels`). Look at `uptime` and at the swap before you believe a measure: a full memory costs half as much again
- WHAT IS SEEN IN THE ICE AND IN WATER (the user asked for reflections): a real mirror image (`Frame::mirror`), in which the ice itself is never drawn (`vP.y<.012`), or it hides everything. On the lake of Desiris the aurora and the moon are in it when all is calm (`ICE_CALM`), and all but gone in a fight (`ICE_FIGHT`, `Frame::mirrorSky`), where only those who stand there are seen: no gold on the ground but danger. Keep it DARK (the user: "pas mal, mais ça distrait. Plus sombre alors")
- THE THREE DIAMONDS: ONE RULE, SEEN BEFORE ONE PRESSES (the user, after finishing the game: "j'ai commencé à me demander pourquoi des coups passaient et d'autres bloquaient"; then: "ça donne envie d'atteindre les 3 losanges… dès qu'on a 3 losanges, le prochain coup enlève plus de points de vie, la victime se retrouve à terre, mais immédiatement lance une incantation… et un peu de temps pour porter le coup suivant"; `lights`, `World::row`, `getUp` in `sim.cpp`, `src/solstice/guard.cpp`):
  NO CUT IS EVER PARRIED. A plain cut at a great one goes in and lights a diamond under their name (they go out when she breathes, `BREATH`). Once the three are lit they beat for `FULL_T`, and the next plain cut is THE BIG ONE: `BIG_K` times as much, CLARE GETS ONE LIFE BACK (the user's idea; `EV_MEND`), they fly and fall on their back (`World::fellT`, nobody can touch them there), and they get up CASTING: the next `arcanahp` of the chapter, or the last one again (`Director::fellCasts`). An `arcanahp` waits for the end of the fall.
  Who has no incantation gets up in a RAGE (only the Captain, `RAGE` blows, and his dragon breathes fire); his face comes in, large, he says one thing, and the world waits meanwhile (`barkfell`, `src/solstice/shout.cpp`; the user's idea). The twins fall together. The Seamstress does not fall: she is a machine, the big one only hurts her more. Just after their blow, stunned or frozen: a WHITE ring at their feet: no risk at all. White is for that alone. A bomb, a friend, a waiting blow light nothing.
  Mochi, the twins, Desiris, Amblico, the King, the Captain, the Seamstress; never the creatures nor Dr. Mad, whose fights are riddles. Hammering is the QUICKER way and the more dangerous one, and whoever only hammers a great one loses (`theBigOneFellsThem`, `theGreatOnesAreRead`). A cut in the empty air never hurries the Seamstress: she is a clock. (Before it: a guard always up, a guard that wore out, plates that stopped "some" of the cuts, a fourth cut always parried: all confusing)
- NOTHING MORE ON THE SCREEN IN A FIGHT (the user: "Essaye de limiter les visuals pendant les combats. Les ombres et les traces sur le sol ça va, mais si on ajoute plus on va plus pouvoir s'y retrouver"): ghosts, marks on the ground, the white ring, the diamonds, and that is all. When something is confusing, make the RULE simpler: never explain it with one more sign. One danger is ONE shape: the thread that turns is a single line on the ground, with no ghost and no glow beside it (`H_THREAD` in `director.cpp`)
  A HINT NEVER HIDES THE PICTURE (the user: "évite les notices qui cachent l'écran, comme le hint sur les 3 losanges. Peut être on a pas besoin de le dire"): small, in the corner on the right, on the line of her lives (`HINT_*` in `director.cpp`), never in the middle. Nothing explains the three diamonds: they light up, they say it. A great duel begins with no advice (`unsay`).
  NOTHING TO READ IN A FIGHT (the user: "en pleine action les gens n'ont pas le temps de lire"; `src/solstice/advice.cpp`): no hint is shown while one fights, except in the first lessons (chapters 0 and 1, `LESSONS`). After a defeat, once time has gone back, THE WORLD WAITS a few seconds and ONE thing is told, large; a key goes on at once. Each is told once; what belongs to the end of a fight (`hinthp`) only to whoever fell there. On the road only a danger (`hintrisk`) stops the world, once; a plain `hint` there is a direction. Such advice names what to DO, never a key: ATTACK, LEAP, a BOMB (the user: "dis pas ESPACE, plutôt ATTAQUE"); only the first lessons, which teach the keys, name them
- WHAT THE USER REMEMBERS OF THE STORY, after having finished it: never a line, always a REVERSAL or a PICTURE. Hiri has no power, Darius finds out that he is no wizard, Desiris gets up and fights beside Clare, the kind doctor and the White City ("tellement bizarre, on commence à suivre tout le monde"), the two dolls, the face of the Seamstress that opens. The White City is where they listen to people; the other dialogues they hardly follow. The King was "assez classique"; they did not name Amblico at all. So: fewer words, and one such moment in every chapter. The side places are distractions to them (some people like that): add no more of them
- THE KING'S INCANTATION, EACH OF YOUR STEPS (the user: "il lui en faut"; `arcanahp … king read`, `read:1` once he is half beaten; `READ_*`, `K_KING` in `grandStep`): he has NO magic. He shuts his eyes, one finger at his temple, and opens them (`king_a`, `king_d` of `poses.py`: the same picture to the stitch): he has read where she is GOING. Three swords fall along her way, again and again; whoever changes her mind is somewhere else.
- AMBLICO CAN BE STRUCK IN HIS GARDEN OF LIES (the user: "si on la frappe, ça devrait faire des dégâts"): whoever cuts the one who has a shadow wounds him (`LIE_HURT`), the nine others break, and that ring is over. He is the only one who can be wounded during his incantation; it never kills him
- ONE BLOW OF THE KING IN THREE BENDS (the user: "au lieu de partir droites, de temps en temps ça part en courbe. Juste pour varier"; `Enemy::arc`, `ARC_*` in `sim.cpp`): it leaves to one side and comes round; its lane on the ground bends too, and inside the bend one is safe: `theKingsBlowBends`
- THE OLD GUARD (the user's idea: with Desiris it is two against one, so the King wakes skeletons; "plus on a perdu, plus il en apparaît", "1 squelette si on a jamais perdu"; `src/solstice/bones.cpp`, `K_BONE`, `wake`, `bone` in `sim.cpp`, command `bones`): they sleep under the flagstones, they swore to serve the crown and nobody ever told them that they could stop (the King still has NO magic).
  How many: `BONES[]`, by the number of defeats against him (`kinglost`, both duels). Only three fight (`BONES_FIGHT`; the user: "plus de 3, ils font n'importe quoi"); one has lost his way, two quarrel, others play dice, court each other, sleep, play the harp (badly) (`boneRole`). Nothing is ever foreseen of them (the user: "sinon y'a trop d'UI"). One plain cut each; others get up later; the King's own blows scatter them; frost does nothing to them. Once he is beaten they fall, dismissed: `theOldGuardIsNoArmy`
- THREE BLOWS, ONE IS TRUE (the user: "Il balance 3 predictions, il ne suit que celle qui a le plus de chance d'attaquer Clare… de temps en temps"; `Enemy::fork`, `FORK_*`): one plain blow of the King in five shows three ghosts at once; near the end he takes the lane where she stands. Never while Desiris is there (too much on the screen), nor in the last quarter: `theKingShowsThreeBlows`
- THE LONG GALLERY, before the King (chapter 12; `place longgallery`, theme `kings`, `src/solstice/kings.cpp`, `royal()` in `sim.cpp`; the user: "il faut de l'exploration avant le roi… des portraits sur le mur, et chacun fait sortir des rois déchus qui combattent et parlent. Tous différents. Des reines aussi", "couloir, pas salle", a low camera, the ground bent downwards):
  they stand in their frames (`prop frame`; an actor made `lift`), take Clare for somebody who wants the crown, step out, fight, and go back and say how they lost it. ONE thing each: Oswin throws dishes, then his belly (a wave: leap; he lies there like a turtle); Isaure, three lunges and a curtsy; Anselm runs away, throws his crown (it comes back) and trips; Bruno and Berthe strike each other one time in two; Hilde, the only great one, three diamonds and a rage.
  King Pip is seven and does not fight: his guardian was Donovan. The last picture is Donovan with the hood of the dream behind him, and the paint is wet (`page portrait`, `tools/faces/lastking.py`). Not one of them may look like him: `theKingsBeforeHim`. Fights that begin while she walks are measured with `scripts/balance.py --walk 12 longgallery`
- THE LAST QUARTER OF THE KING (the user: "Desiris tombe, ne se relève plus. Les squelettes ne se battent plus, ils regardent. Il ne reste plus que Clare et le roi… il est plus rapide, les prédictions plus courtes"; its own `fight`, so its own checkpoint): he cannot read two people at once, but he knows what Desiris will do if he strikes at Clare: she takes the blow (pages `fallen_a`, `fallen_b`, sheet `fallen`: she lies there, looks, lifts one hand).
  The old guards stand in a ring and lower their swords (`hush`, `World::last`, `Enemy::watches`), and fall as the crown does (`dismiss`): their oath was to the crown. He is quicker (`ALONE`), Clare sees `LAST_SEES` ticks ahead instead of a second. SOLSTICE is cast with Desiris on the ground: only her hand moves. There Clare says "tu" to her for the first time (French), and keeps to it. She lives: `theLastQuarterIsTheirs`
  Where she lies (`World::laid`, sheet `fallen`), nobody walks or leaps over her, and none of the King's blows comes near: they bend round her, his blades and his swords fall beside her (the user asked for both; `spare`, `sparesHer` in `sim.cpp`): `nobodyTouchesHerOnTheGround`. Her hair is ONE sheet: in separate locks it looked like a glove
- THE KING IS CALLED DONOVAN (he was "Dev" until the user saw that it sounds like a developer who forgot to change a name). None of the kings before him may look like him (brown skin, long black hair, black beard, ermine, balls on the crown)
- THE PATH TO HER DOOR (end of chapter 12, just after the King; the user found the end too short there and asked for a word about her father; `src/solstice/salute.cpp`, place `homepath`, theme `lane`): the King says where he left him: a hundred paces from her door, and he was running, because he was late. So what she had seen at nine was TRUE.
  Mochi sits before the old satchel; in it, the present of the button market (chapter 3): a bomb "to be lit together, the evening I come home". THE PLAYER lights it ({bomb}), nothing happens ("Wait. It is one of your father's."), then it goes up. By its light one sees the house at the end of the same path: that is the point of the scene, keep Clare, the cat, the house and the sky in ONE picture. The last piece draws the two of them hand in hand, standing on the roof, and nobody says a word about it.
  SHE STOPS AT THE DOOR (place `homedoor`): she lays his satchel there ("There. You are home.") and does NOT go in: she wants to see the morning come. In chapter 13 home is still one of the two roads, so she must never be shown inside.
  "You are late, Father." answers to "It runs in the family", in the north. No danger, no gold there
- THE BLADE AT HIS COLLAR (end of the King's duel; `tools/faces/mirror.py`, pages `mirror_a` to `_d`; the user found the first version, two big hands and a face stuck on a sword, odd: "avec une autre composition et des meilleurs dessins, ça pourrait passer"): no hands; the blade goes right across the picture, the King out of focus behind it; in the steel the hood of the dream, empty, and at the next beat of the heart Clare in it, then only her eyes.
  The faces there are those of the dialogues, enlarged, under the shadow that `relief.py` computes: a face must be the same everywhere (the King has brown skin and dark hair, on his sheet too)
- HIS CROWN FALLS once he is beaten, BEFORE HIS LAST BLOW (the user's idea; `crown` in `after.cpp`): just after SOLSTICE it rings on the stones, rolls between the two of them, turns like a coin and lies still, and the old guards fall with it. Nobody says a word.
  From then on he is bareheaded: on the ground (clip `bare`), in the picture of the blade, in the dialogues (face `kingbare`), and when he runs at her for the last time (`barerun`, `barewind`, `barehit`)
- WHEN DESIRIS COMES, THE KING HAS ALL HIS LIFE AGAIN (the user wants it: "La vie qui revient, c'était pas un bug"; `mend king`): the bar fills up as the fight begins again, and he says why ("until now I was only reading you"). `scripts/balance.py 12` measures it so
- WHO PEOPLE ARE (the user: "c'est plus dans le monde moderne. Dans le monde fantasy, on est pas obligé d'y mettre autant"): in the White City everybody has their own skin, hair and clothes, one line each in `src/solstice/people.h`, which the bodies (`Sprite::dye`, `colours` in `director.cpp`) and the portraits (`tools/faces/folk.py`) both read: change it there, then draw the faces again.
  In the gallery Queen Hilde is black and her son, King Pip, is mixed. Nobody in the game ever mentions it; the villages of the embroidered world stay as they are
- THE CREDITS (`src/solstice/credits.cpp`): three pages in turn, the end, who did what (ART DIRECTION is the user's, story and characters too; the drawings are made by programs under that direction; the user is named VINCENT there, at their request, no longer Jack Le Hamster), then the music: every song has its line, with where it is heard; a song added to `songs.h` does not compile without one
- AFTER THE CREDITS (the user's idea, for the next game: "j'aimerai que le roi avait objet qui le rendait puissant… et on voit la flamme dans ses yeux", then "je préfère Amblico… peut-être Skivana est à ses côtés"; end of `story.txt`, after `credits`; `leaveCredits`, `epilogue`, `thetitle`): the King had no power, HIS CROWN HAD: it is what told him where Clare would go, and the old guards swore to the crown, not to him.
  Everybody sees it: {strike} on the credits goes on to it (so does the end of their three pages); ESC goes to the title. The palace in the dark (`lamps 0`), the crown is the only light. Amblico comes ALONE, to throw it into the lake. His sister is behind him, as the first time ("Big brother."). He puts it on; the old guards get up out of their bones and kneel (`rise`, clip `bow`; `crown at`, `crown on NAME`).
  Then the last picture, his PORTRAIT and no hand (`tools/faces/heir.py`, pages `heir_a` to `heir_e`): eyes shut, open, and a flame in them that does not keep still. Then one word on black, "Fin" (the user: "le mot de la fin, juste fin c'est suffisant"). Nothing more is ever said of it in this game. No text elsewhere may say that the crown did it (Hiri, the King himself and the rest believe that he only understood people).
  SKIVANA HAS A FACE now (`skiv` in `faces.py`: her brother's hair, a fringe cut as for a child), in her side place too
- `src/solstice/dread.cpp` — what the night hides (the user: "montrer un peu moins… une atmosphère très inconfortable même si c'est plaisant d'y jouer", so that it does not look like every classic video game). Clare walks in a small
  pool of light (`Frame::dread`, `pool`, `uHer` in `fogged`); beyond it, outlines and what a lamp lights; black boughs hang between the viewer and the road (`woods()`); pairs of eyes between the trees, more of them when she stands
  still; her own black double under a far lamp, which goes out when she comes near; one step too many behind her; a low drone, creaks, and the music farther away (`synthDread`). The knots of life and the keys are shown only when they are of use (`hudK`).
  Picture and sound only, never `sim.cpp`. In a fight (or a chase) the light widens, the boughs draw back and nobody watches: gold and blue marks are the brightest things on the screen. Bright places (dawn, orchard, home) and the modern world have none of it. Nobody ever explains the double or the eyes
- `src/solstice/places.cpp`, `regions.*` + `src/levels/solstice/world.txt` — the world off the road:
  12 side places (ribbons of ground, people, puzzles, minigames, 20 loose ends), entered by `gate`s
  while an `explore` waits on the main road. Commands: top of `places.cpp`. Never needed to finish,
  and never a new control. The way on is an arch too (`ONWARD`): every `explore` of the main road shows its exit. The bot tries every place (`SOL_PLACE=name`) and every gate (`SOL_SIDE=1`)
- `src/solstice/giants.cpp` — the bridge of the twins (chapter 9; the user asked for both things): the two enormous dolls really WALK beside Clare, lift their feet, lean over the rail; and their faces come in from the sides of the picture to laugh at her (expression `laugh`, `SFX_LAUGH`), above all when she is hurt
- What people remember is dated by chapter (`@name` in `Director::vars`, `dates()`, `goesBack()` in `places.cpp`): whoever plays a chapter again goes back to before it, and nobody says "you again". Loose ends and what the Haberdasher gave stay
- `src/solstice/prompts.h` — the names of the controls for the keyboard and for Xbox, PlayStation and Switch pads. A text
  never names a key: write `{strike}`, `{bomb}`, `{dash}`, `{walk}`… The last device touched decides (`theScreenNamesTheRightButton`).
  Whatever a key can set, a pad can set too (Steam's "full controller support"): on the title and in the pause, the bomb button is the sound and the right stick, pressed, the full screen (`{full}`).
  Three keys, side by side, and no more: SPACE the sword, X the leap, Z the bomb (the user asked for it, then had the sword and the leap swapped, and finds one more button a nuisance).
  A KEY THAT NOBODY HOLDS IS LET GO (the user was stuck: "la touche bas croyait qu'elle était appuyée"; `src/solstice/stuck.h`): the system forgets to say that a key went up (CMD, the window of Steam), so what is held is compared with the keyboard itself: `nobodyHoldsThatKey`. Read held keys through `Keyboard`, never from SDL directly
  The older keys (SHIFT, B, J, K, the mouse buttons) are GONE, the user asked for it: never put one back. ENTER and a click only say yes.
  A second set, asked for too: WASD, SPACE the sword, O the leap, P the bomb. Both are always alive; `KEYSET` is the one the screen names (TAB changes it: arrows, WASD, ZQSD; so does using the other; remembered). Q and E turn the camera: one press, one eighth; held, it goes on turning at an even pace and comes to rest on the next eighth (`TURN_HOLD`, `spin`; the user asked for it; also the shoulder buttons of a pad). `PRINTED` is what is really written on each key; an AZERTY keyboard is recognised by the system, the browser, or the first letter typed (`learned`)
  Slowed, the world steps once in `SIGHT_SLOW`, but everybody is drawn on the way to the next step (`between.h`; the user wants the same frame rate as ever): `theSlowWorldIsSmooth`. Draw from `B` and `ghosts`, not from `w`.
  The Sight (slow world) therefore has NO button: it is a thing on the ground, a blue ball of thread (`World::gem`, `dropGem`), that falls beside Clare once her meter is full, only where there is somebody to fight; walking over it slows the world. Never give it a button back
- AFTER A FIGHT THE MUSIC IS CALM (the user): `music after` (Knights, slow, no drums) after a great duel, never the tune of the fight again; after soldiers the drums are silent for `AFTER_FIGHT` seconds
- The MUSIC is the user's own (`src/stage/songs.h`). `knights.mid` ("Knights from another galaxy") is the best one, they say: the title, the great duels, the credits, and nothing else may take its place. Others: `city.mid` (the court), `garden.mid` (chapter 6), `drama.mid` (Drama Queen, played faster than written: the creatures; slow, as a music box: the bear asleep), `castle.mid` (the King's castle) (careful: `castle.mid` is their song "Sewer Garden" and `garden.mid` is "Abandoned Castle": the titles in `songs.h` are right, the names of the files only say where they are heard), `corner.mid` (Deborah's synthesizer, and slowly, very softly, when the two of them are in the sea: `sea`; nowhere else), `rain.mid` ("Cheeky Rain": the bridge of the twins, and faster, in two voices, their duel).
  The MIDI files are read as they are (`src/stage/midi.h`) and played by the synth. Never retouch the notes; `songs.h` only says who plays them: one `Band` per tune (tempo, an instrument per voice, drums). Two songs exist only as recordings (`TAKES`: `army.mp3` for the Seamstress, `fall.mp3`); a MIDI file would replace them
- Bodies are crisp and move (`moved` in `FS_SPRITE`): breath, sway, hair and cloak that trail (`Sprite::vel`, `burst`, `loose`, set in `Director::trail`). Swarms of threads
  were tried: the user found them weird. Do not bring them back
- Portraits are alive (`Portrait` in `gfx.h`, `FS_BUST` and `VS_DUST` in `shaders.h`; who has what air: `MOODS` in `director.cpp`). `SOL_FACES=name:expression,name:expression` shows two of them
- `tools/faces` — draws the dialogue close-ups from curves, in silk thread (`make faces`), in three pictures: the person, the medallion (`_b`), the map of the hair (`_h`); a line of `story.txt` picks its
  expression with `[sad]` or `[angry>tears]` (speaker > Clare). No picture generator is used anywhere.
  `faces.py` draws them flat; `relief.py` (what `make faces` runs) turns the drawing into a relief and COMPUTES the shadow on it from one light (`LAMP`), soft: never paint a shadow by hand, the user sees at once
  that it is wrong. It also gives each one their look (`GAZE`): heavy lids, almond eyes; the user finds big round amazed eyes innocent and wrong, for everybody. Dr. Mad has a moustache and magnifying goggles; the twins have
  the wide round face of a child, and thin vicious eyes. The faces of the modern world (`gown`, `wheel`) are not touched by it. Portraits "from fate cards" were tried: deformed, rejected
- A chapter added between two others shifts the saves: raise `EDITION` in `main.cpp` (and look at `shifted`: the threads she holds are remembered by chapter). The itch zip (the demo) is about 11 MB
- THE FREE DEMO (the user: "tu peux mettre la version demo sur itch.io?"): chapters 0 to 4, chapter 4 included, on itch.io; the full game is for Steam and Dobuki TV. It is the SAME program with fewer files: `scripts/make_demo.py` cuts the story after "Drink your milk first, child.", keeps the side places that can be reached from there,
  and leaves out every text, drawing and voice of what follows, even the lines that wait for something that only happens later. `demo` at the top of its story is how the program knows; its last screen is `src/solstice/demo.cpp` (nothing there may say who the King is). Whoever has gone farther in the whole game keeps that apart (`slot` in `main.cpp`).
  `make test-demo-solstice` plays it from its own folder, so a file that is missing is seen; `make build-demo-solstice` makes the page (`build/demo/web`, to be zipped). The same demo is `solstice.html` on clare.dobuki.net
- `tools/bake` — paints the character sheets in `art/solstice` from 3D models (`make bake`; one: `./build/bake FOLDER desiris`). 38 poses at most for a character: the texture stops there (`MOST_FRAMES`)
- Tests: `make -j4 test-solstice` (a bot finishes every chapter, sees what follows the credits (`SOL_EPILOGUE=1`: straight to it), starts again, and visits every side place, no window) and
  `tests/test_solstice.cpp`. Hooks (`SOL_CHAPTER`, `SOL_BOT`, `SOL_SHOTS`, `SOL_EAT`…): top of `main.cpp`.
  `SOL_BOT=2` only hammers the sword and `3` reacts slowly: check balance with all three (`4` stands still in a fight: to film what happens then)
- PLAYING IT FROM OUTSIDE (the user: "y'a des moyens pour les agents de faker le gamepad?"): `tools/pad/fakepad.js`, pasted in the page of the game (in its iframe, on Dobuki TV), is a gamepad that any browser game believes. `SOL_SLOT=name` keeps everything apart (ALWAYS, on a machine where somebody plays), `SOL_TELL=1` puts in `window.solstice` where the game is. Nothing of it leaves the page.
  THE REMOTE OF A TELEVISION is a TRIAL (the user: "donne moi un control télécommande juste pour tester. Si je vois c'est jouable, on pourrait le considérer"; they think of this game as one for a gamepad): `SOL_PAD=remote` (`D_REMOTE` in `prompts.h`) only changes the words, OK, PLAY, >>, <<; it is Dobuki TV that turns those buttons into SPACE, Z, X and E
- STEAM (the user asked for it; `docs/STEAM.md`): `packaging/solstice` and the workflow `solstice-desktop.yml` build the Windows and Mac programs (`SOLSTICE_SHIPPED`: full screen the first time) and start them for real. There, and only there or with `SOL_QUIT=1`, ESC on the title asks whether to leave the game.
  Losing the window opens the pause. The pictures of the store are in `docs/steam` (made by `tools/steam` from the silk PORTRAITS of the dialogues, which the user finds the best of the art: never the drawings of the great techniques nor the small bodies on a cover; the name CLAREVOYANCE is never cut in two; on the cover, the user's idea: Clare, the elegant man in the middle, and Desiris with a needle of ice over her open hand; there, and only there, Clare has no braid and Desiris is darker, or they looked like Frozen: `COVER=1`). The films (two trailers, four short ones: `docs/STEAM.md`) are on YouTube, UNLISTED: public needs a yes of the user. A SHORT FILM HAS NOTHING TO READ: the story is shown by what people do, or it is only beautiful; and whoever plays in it plays WELL (robots are cast: `tools/steam/cast.py`), never standing still so as to lose (the user). THE STORE PAGE SAYS NOTHING OF THE MODERN WORLD (the user: a few ambiguous pictures are fine), nor boasts of two endings (no strong point: the user), nor who the killer is, nor that the King is the villain
- THE ACHIEVEMENTS OF STEAM (the user asked for them; `src/solstice/feats.h`, `steam.cpp`, `tools/steam/feats.py`, `make feats`): 25 of them. `feats.h` says when (a variable of the story, or a chapter reached), `feats.py` has their words in both languages and draws their pictures from the silk portraits; both lists must be the same.
  Nine are hidden, and WHAT IS SECRET STAYS SECRET: their words never say how they are earned. NONE IS TOLD TO STEAM IN THE WHITE CITY, in a scene or in a fight (`Director::mayTell`): a sign in the corner would say that it is a game; it waits until one is out.
  The library of Valve is looked for when the game runs, and is NOT in this repository (it is public): it is put beside the program just before the upload (`docs/STEAM.md`). Without it, and on the web, nothing happens. They are the only thing that ever leaves the machine, and only towards Steam; the journal still goes nowhere
- LEAVING LOSES NOTHING (the user lost a chapter by pressing ESC twice): ESC only opens and shuts the pause, and never leaves; in an installed game its last line leaves the game, and asks first (`P_QUIT`); the pause offers to go on, to leave for the title, or to start the chapter again (the user asked for it; it asks first, `P_AGAIN`). `src/solstice/bookmark.cpp` keeps the place (`Director::mark`: the last landmark, `set`, `place`, `explore`, `fight`…, and where Clare stood), even when the browser is shut, on the player's own machine; `goOn()` sets the scene again silently (`seek`) and plays on from there.
  The title offers it first, with a small picture of the place (`gfxPhoto`, key `photo`); starting another chapter asks before it is lost (`sure`). A new command of `story.txt` that SAYS or PLAYS something once must be added to `once()`; one that changes how the scene stands must not. `make test-marks-solstice` goes back to every landmark
- The JOURNAL (the user asked for some tracking, to see how they play and make the game harder): one line for each fight won or lost and each thing taken (`Director::note`), with the place, and the time spent in each place (`left PLACE secs=`), with the date of the program, which the title screen shows in a corner. It is kept on the player's own machine (`solstice.journal` in the browser's `localStorage`, the file `journal` on a desktop) and is SENT TO NOBODY: the game is public, keep it so. The user plays without taking anything: the base game must be hard enough for that

The engine demos and Zodiac, below, are untouched by it.

The engine core, a data-driven script layer, and an explorable world are implemented and
live at https://clare.dobuki.net (landing page with demo cards).

**The game — Zodiac** (`src/levels/game.json`, `make play`, the "Play Zodiac" card; the
engine keeps the name Clarevoyance): Clare enters a hub hall with 12 doors, each leading to an
arena with one of the 12 Chinese zodiac animals. All rooms are open; clear them in any order
(each victory grants that animal's signature power), then a 13th door opens on the final boss:
Mochi, the cat wizard, the animal the zodiac forgot (the Rat tricked the Cat out of the Great
Race) — he fights with the twelve powers and false foresight ghosts, Tryll-piloted, not truly
evil. One attack key: close = melee, far = fireball. Dying restarts only the current
room. The animals are piloted by the Tryll Engine on Windows (`tools/mochi_bridge`: a ToolCall
node picks the move, a Generate node voices a taunt, nothing pauses); elsewhere they follow
scripted patterns. Entry for the Tryll AI Companion Jam (`docs/JAM.md`; Windows build in
`.github/workflows/windows.yml`). See `docs/GAME_LAYER.md`, `docs/FEATURES.md`, and
`docs/PLAYTEST.md` for playing from a terminal (`scripts/play.sh`).

**What exists:**
- Renderer: instanced quads, motion + frame animation evaluated entirely on the GPU from
  `uTime` (see `docs/ARCHITECTURE.md`). Passes: optional sky gradient, opaque, optional x-ray
  silhouettes (the hero stays readable behind a wall), translucent (shims)
- Per-instance `tint`, pivot `offset` (stand a sprite on its feet; billboarded labels), and
  "grounded" billboards that never sink into the floor
- **Village demo** (`src/levels/village.json`, `make demo-village`): the flagship — talk to the
  villagers and collect things, as one small quest (herbs → key, coins → lantern, guard →
  gate → crown). SPACE talks. The whole quest is data in the scene file
- Conversations (`src/game/dialogue.*`): old-school window with the speaker's face in a badge
  and text typed out. A dialogue is a **flat list of lines**; each line may have an `if`
  filter over variables and the inventory, and may offer `choices` that set variables — which
  is how a linear list plays as a dialogue tree. Lines can `set` variables and `give`/`take`
  items; the window closes after the last passing line
- Objects: entities with a `pickup` are collected by walking into them; the inventory
  (`item → count`) is in the SimState, shown on the HUD, and readable from any condition
  (`has`, `lacks`, `item` + `op`)
- Screen overlay: `Instance::layer = 1` puts an instance on a flat 1280×720 layer drawn last —
  dialogue window, portrait, HUD and text are all ordinary instances built by the game layer
- **Explore demo** (`src/levels/explore.json`, `make demo-explore` / `make demo-dungeon`): a
  hand-drawn core (walled ruins, roads, a hedged village, a pond) set in endless
  procedural wilds, walkable in two views: **top-down at 45°** and a **third-person dungeon
  crawl**. Q/E turn the camera 90°, V switches view. No interactions yet — it is a furnished
  world to walk around in
- Terrain (`src/game/terrain.*`): an ASCII tile map + legend in the scene JSON; every other
  cell is generated from `hash(seed, x, z)` (biomes, ground variants, plants), so the world is
  infinite and nothing is saved; cells are streamed in around the hero
- Deterministic collision against walls, water, solid plants and solid entities (slide along)
- Follow-camera rig (`src/engine/camera_rig.h`): two views, eased quarter turns, pulls in
  front of walls; its state lives in the SimState, movement is camera-relative
- Placeholder art convention: **every character is the penguin**, with a small label under its
  feet saying what it stands for (`HERO`, `ENEMY`, `BOSS`, `NPC`, `OBJECT`, `DECOR`). Ground,
  walls and plants come from `art/terrain.png`, drawn by `scripts/gen_terrain.py`
- Patrols driven by the tick counter, with a `phase` that makes a translucent twin a true
  one-second-ahead shim
- Data-driven scenes (`src/levels/*.json`): entities, cameras, events
  (trigger/condition/action), archetypes with named clips, flags/conditions, key bindings
- Bitmap-font text (`src/game/text.h`): `scripts/gen_font.py` → `art/font.png` +
  `src/game/font_metrics.h` (proportional widths). `scripts/gen_ui.py` → `art/ui.png`
- Quest demo (`src/levels/quest.json`, `make demo-quest`): 3 keys, a counter-gated door, a
  patrolling enemy with a shim ghost, and a win room — the event system as a small game
- Scene hot-reload on desktop: edit the JSON while `make demo` runs and it reloads
- Web shell (`web/shell.html`): full-window 16:9 canvas with a controls reminder
- Cross-platform: desktop (OpenGL 3.3 Core) and browser (WebGL 2), built with
  `-ffp-contract=off` so both compute the same floats

**Make targets:** `solstice`, `build-solstice`, `build-solstice-wasm`, `test-solstice`, `bake`, `faces`, `build`, `run`, `play`, `demo` (SCENE=…), `demo-village`, `demo-explore`, `demo-dungeon`,
`demo-quest`, `demo-world`, `demo-events`, `demo-controls`, `demo-menu`, `build-wasm`,
`run-wasm`, `deploy`, `test`, `test-unit`, `test-wasm`, `test-parity`, `clean`.

**Next up:** whatever the playtest rounds turn up (`docs/FEATURES.md` tracks each feature's
status), then see `docs/specs/` — scene coordinator,
in-engine map editor, and the general shim lookahead (fork the sim N ticks ahead).
