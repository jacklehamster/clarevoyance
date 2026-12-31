"""check_packed.py FOLDER... SCRIPT: stop if a picture of the game is in none of the packages of the web build.

The web build of Solstice has three packages (see SOL_WASM in the Makefile). What one leaves out, another must hold:
the wallets and the photographs (.jpg) once went missing online, and the page behind them was black.
"""
import os
import sys

KINDS = (".png", ".jpg", ".bin", ".mp3", ".mid", ".txt")   # what the game opens
folders, script = sys.argv[1:-1], open(sys.argv[-1], encoding="utf-8", errors="replace").read()
lost = [f"{f}/{n}" for f in folders for n in sorted(os.listdir(f)) if n.endswith(KINDS) and f"/{f}/{n}" not in script]
for name in lost:
    print(f"*** {name} is in no package of the web build")
sys.exit(1 if lost else 0)
