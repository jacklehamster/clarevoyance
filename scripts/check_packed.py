"""check_packed.py FOLDER SCRIPT: stop if a picture of the game is in none of the packages of the web build.

The web build of Solstice has two packages (see SOL_WASM in the Makefile). What one leaves out, the other must hold:
the wallets and the photographs (.jpg) once went missing online, and the page behind them was black.
"""
import os
import sys

KINDS = (".png", ".jpg", ".bin")   # what the game opens
folder, script = sys.argv[1], open(sys.argv[2], encoding="utf-8", errors="replace").read()
lost = [n for n in sorted(os.listdir(folder)) if n.endswith(KINDS) and "/" + n + '"' not in script and "/" + n + "'" not in script]
for name in lost:
    print(f"*** {folder}/{name} is in no package of the web build")
sys.exit(1 if lost else 0)
