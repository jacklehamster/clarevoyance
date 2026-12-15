# Playtesting Clarevoyance from a terminal

`scripts/play.sh` lets anyone — a person or an AI agent — play the real game one turn at a
time, with the same rules, world and timing as the web build. Each call adds your next
inputs to the session and replays the whole session from the start (the simulation is
deterministic, so the replay is exact). You get back:

- a **text report**: the screen (title / playing / conversation / fallen / the end), hearts,
  coins, shards, foresight, which way the camera faces, where you are, the dialogue box and
  its choices, everything nearby with direction and distance, and an ASCII map rotated so
  that *forward is up*;
- a **screenshot** of exactly what the game shows, `<session>/now.png` (and any `shot`
  you asked for). Look at it — the picture is the real game; the text is a helper.

Run everything from the repository root after `make build`.

```bash
scripts/play.sh /tmp/me new                      # a new game, at the title screen
scripts/play.sh /tmp/me "press space"            # begin
scripts/play.sh /tmp/me "press space 8"          # read through the introduction
scripts/play.sh /tmp/me "hold w 1.5"             # walk forward for 1.5 s
scripts/play.sh /tmp/me "hold w,d 0.8; look"     # forward-right, then describe
scripts/play.sh /tmp/me                          # just show where things stand
```

## Commands

| Command | What it does |
|---------|--------------|
| `hold <keys> <seconds>` | Hold keys down together for that long (`hold w 2`, `hold w,a 0.5`). |
| `press <key> [times]` | Tap a key, optionally several times. |
| `wait <seconds>` | Do nothing for a while (the world keeps going). |
| `look` | Add a full description at this moment to the output. |
| `shot <name>` | Save a screenshot at this moment as `<session>/<name>.png`. |
| `cheat shards|coins|charms <n>` · `cheat teleport <x> <z>` · `cheat hp <n>` · `cheat beaten <mask>` (ZODIAC: animals beaten, bit per animal Rat=1 … Pig=2048; 4095 = all twelve, opens Mochi's door; hub door positions: `doorPos` in game.cpp) | **QA only** — a real player can't. Use only to reach a late feature you were asked to test, and say so in your report. |
| `whisper <words>` | Press T, type the words, Enter: ask Mochi. Waits for his answer and reports the spell he chose, its result and what he said. With the Tryll bridge (`tools/mochi_bridge`) a real Tryll Engine agent answers; otherwise the offline keyword brain. |
| `await-mochi [seconds]` | Wait (game paused) until Mochi's Tryll mind is loaded. Without a bridge it returns at once. |
| `mochi<TAB>words<TAB>tool<TAB>arg<TAB>reply` | Replay one recorded answer (a line of `mochi_transcript.txt`) exactly: same order, same tick, same words. Used to film a Tryll session. |
| `record <dir>` / `record off` | Write every other frame to `<dir>/f00000.png…` (30 fps) and the synthesised sound to `<session>/sound.wav`. |
| `fight <seconds>` | A deterministic autopilot plays the fight for that long: steps out of lunge lines, strikes dazed creatures, keeps a lunge's length otherwise. For filming, not for judging difficulty. |

With `CV_HEADLESS=1` the game runs with no window (no GL: no screenshots), as on a CI machine.

Several commands can go in one call, separated by `;`. A line starting with `#` is a note to
yourself and is ignored.

## Keys

| Key | Action |
|-----|--------|
| `w a s d` (or `up down left right`) | Walk — relative to the camera: `w` is away from the camera (up on the map). In a conversation, up/down (`w`/`s`) move the choice cursor. |
| `space` (or `enter`) | Talk to someone next to you / next line / confirm a choice. With nobody to talk to: **strike**. |
| `j` | Strike. |
| `q` / `e` | Turn the camera a quarter turn left / right. |
| `v` | Switch between the top-down view and the dungeon (behind Clare) view. |

## Things worth knowing

- Time only passes through `hold`, `press` (about 0.1 s each) and `wait`. Creatures act
  while you hold keys or wait.
- North is −z. The report's map shows `@` for Clare, forward is always up.
- Pale blue ghosts are **shims**: where a creature will be a moment from now.
- Sound and music exist in the real game but can't be heard here.
- The session folder keeps `commands.txt` (your whole game so far) — edit it to undo.

## Filming the jam video (Zodiac)

- `scripts/zodiac_session.txt` is the session played on CI (Windows workflow, job
  `tryll-session`) with the real Tryll Engine piloting the animals: a look around the hall,
  then the Rat and the Monkey, fought by the `fight` autopilot (a few fireballs from
  afar first). Waits are long because a model turn takes 5–25 s on a CPU runner. `cheat
  teleport 80.5 4.3` (walk out through the open door) only skips a walk that depends on how
  the fight went.
- Get the result: `gh run download <run-id> -n tryll-session -D work/tryll-out`, then
  `python3 scripts/make_video.py work/tryll-out` → `build/jam/zodiac.mp4` (title, how-it-works,
  the replayed game with the game's own `sound.wav`, credits). `--offline` films the same
  session with scripted animals; `python3 scripts/make_video.py --cover <frame.png> <out.png>`
  makes the 630×500 itch.io cover. `CV_BIN` picks another game binary.
- A frame-exact replay needs each animal move and taunt in `mochi_transcript.txt` with the sim
  tick it was applied at (`animal<TAB>tick<TAB>order|say<TAB>…`) and the `animal-replay <file>`
  playtest command; `make_video.py` puts that command first whenever the transcript has
  `animal` lines.
- With the bridge, a playtest asks the room's animal for a move every 150 ticks and time
  stands still until it answers (a CPU runner takes 5–25 s; the real game never waits); the
  report shows each turn. `fight <seconds> won` stops the autopilot as soon as the animal is
  beaten, so the session holds whatever the balance and the model's choices.
- `await-mochi` waits for the Tryll mind (at once when there is no bridge).
