"""check_size.py MAX FOLDER: stop if a file of the web build is too big for Cloudflare Pages.

Pages refuses a file of more than 25 MiB, and then the whole deployment fails while our own build is green.
"""
import os
import sys

most, folder = int(sys.argv[1]), sys.argv[2]
bad = 0
for name in sorted(os.listdir(folder)):
    size = os.path.getsize(os.path.join(folder, name))
    if size > most:
        print(f"*** {name}: {size} bytes, Cloudflare Pages takes {most} at most")
        bad = 1
sys.exit(bad)
