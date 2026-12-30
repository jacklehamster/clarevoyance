#!/usr/bin/env python3
"""Where the time of a picture goes. Plays the heavy places of the game, one at a time (never two: they would share the graphics card),
and prints for each what a picture costs in milliseconds, pass by pass. 16.7 ms is 60 pictures a second.
  python3 scripts/speed.py [--game ./build/solstice] [--width 1600] [--only 7,8] """
import argparse, os, re, subprocess, tempfile, statistics as st
# chapter, mark, from, to, every (seconds)
PLACES = [("1", "", 20, 50, 10), ("2", "", 20, 60, 10), ("3", "", 10, 60, 10), ("4", "", 10, 90, 10), ("5", "", 14, 58, 8), ("6", "", 10, 60, 10), ("7", "7 fight 1 0 0 0 0 0", 3, 9, 2), ("7", "7 fight 2 0 0 0 0 0", 3, 9, 2), ("8", "", 12, 130, 8), ("8", "8 fight 1 0 0 0 0 0", 3, 12, 3), ("9", "", 6, 60, 9), ("10", "", 10, 60, 10), ("11", "", 6, 50, 9), ("12", "", 6, 60, 9), ("12", "12 fight 7 0 0 0 0 0", 3, 12, 3), ("13", "", 8, 30, 5)]
PASSES = ["shadow", "mirror", "scene", "sky", "overlay", "air", "bloom", "composite", "ui"]
a = argparse.ArgumentParser(); a.add_argument("--game", default="./build/solstice"); a.add_argument("--width", default="1600"); a.add_argument("--only", default=""); o = a.parse_args(); rows = {}
for ch, mark, f, t, e in PLACES:
    if o.only and ch not in o.only.split(","): continue
    with tempfile.TemporaryDirectory() as d:
        env = dict(os.environ, SOL_MUTE="1", SOL_BOT="1", SOL_METER="1", SOL_CHAPTER=ch, SOL_MARK=mark, SOL_SHOTS=d, SOL_FROM=str(f), SOL_TIME=str(t), SOL_EVERY=str(e), SOL_W=o.width)
        for l in subprocess.run([o.game], env=env, capture_output=True, text=True, timeout=300).stdout.splitlines():
            m = re.match(r"METER (.*?) whole=", l)
            if m: rows.setdefault(re.sub(r":.*", "", m[1]), []).append({k: float(v) for k, v in re.findall(r"(\w+)=([\d.]+)", l)})
g = lambda r, k: st.mean(x.get(k, 0) for x in r)
print(f"{'place':<16}{'WHOLE':>7}{'worst':>7} |" + "".join(f"{p[:8]:>9}" for p in PASSES) + f" |{'asks':>6}{'compose':>8}{'step':>6}{'longest':>8} |{'draws':>6}{'tris':>9}{'spr':>5}{'lamps':>6}{'fx':>5}")
for k, r in sorted(rows.items(), key=lambda q: -g(q[1], "whole")):
    print(f"{k[:15]:<16}{g(r,'whole'):7.1f}{max(x['whole'] for x in r):7.1f} |" + "".join(f"{g(r,p):9.2f}" for p in PASSES) + f" |{g(r,'asks'):6.2f}{g(r,'compose'):8.2f}{g(r,'step'):6.2f}{max(x['longest'] for x in r):8.2f} |{g(r,'draws'):6.0f}{g(r,'tris'):9.0f}{g(r,'sprites'):5.0f}{g(r,'lights'):6.0f}{g(r,'fx'):5.0f}")
