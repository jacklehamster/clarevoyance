#!/usr/bin/env bash
# play.sh — play Clarevoyance from a terminal, one turn at a time.
#
# The simulation is deterministic, so a session is just its list of commands:
# each call appends your next commands and replays the whole list (fast, no
# window), then prints what Clare sees and saves a screenshot of it.
#
#   scripts/play.sh <session-dir> new                 start over (title screen)
#   scripts/play.sh <session-dir> "press space"       one command
#   scripts/play.sh <session-dir> "hold w 1.5; look"  several, separated by ';'
#   scripts/play.sh <session-dir>                     just show where you are
#
# Commands:
#   hold <keys> <seconds>   hold keys down together, e.g. "hold w,d 0.8"
#   press <key> [times]     tap a key
#   wait <seconds>          let time pass
#   look                    add a full description at this moment to the report
#   shot <name>             save a screenshot at this moment as <name>.png
#   cheat shards|coins|charms <n>, cheat teleport <x> <z>, cheat hp <n>, cheat beaten <mask>
#                           QA only — real players can't; use to reach late features
# Keys: w a s d (move, camera-relative), up down left right, space (talk / next /
# strike), enter, j (strike), q e (turn the camera 90°), v (top-down <-> dungeon).
#
# Output: the report (also <session-dir>/report.txt) and <session-dir>/now.png.
# Run from the repository root, after `make build`.
set -e
dir="$1"; shift || true
if [ -z "$dir" ]; then echo "usage: scripts/play.sh <session-dir> [commands]" >&2; exit 2; fi
mkdir -p "$dir"
touch "$dir/commands.txt"
if [ "$1" = "new" ]; then : > "$dir/commands.txt"; shift; fi
from=$(( $(wc -l < "$dir/commands.txt") + 1 ))
if [ $# -gt 0 ]; then
  printf '%s\n' "$*" | tr ';' '\n' | sed 's/^ *//' >> "$dir/commands.txt"
fi
CV_SCENE="${CV_SCENE:-src/levels/game.json}" CV_PLAYTEST="$dir/commands.txt" \
  CV_PLAYTEST_OUT="$dir" CV_PLAYTEST_FROM="$from" CV_MUTE=1 ./build/clarevoyance 2>"$dir/log.txt" || {
  echo "(the game failed — last log lines:)"; tail -5 "$dir/log.txt"; exit 1; }
