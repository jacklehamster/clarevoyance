#!/usr/bin/env python3
"""gen_voices.py — pre-render the animals' fixed lines with Kokoro TTS.

    python scripts/gen_voices.py            # (in a venv with `pip install kokoro soundfile`)

For every "z_*" grammar line in src/levels/game.json, writes
    assets/voices/<voice>_<fnv1a32(text)>.mp3
(voice: 0 Rat .. 11 Pig, 12 Mochi — the room index; mono 24 kHz MP3 via ffmpeg).
"z_<animal>_*" lines are rendered for that animal; "z_any_*" lines for all 13.
Lines with grammar expansions are skipped (the game falls back to live TTS).
At run time, speech.cpp hashes the line it is about to say and plays the clip if
one exists. Idempotent: existing clips are kept, stale ones removed.

Model: Kokoro-82M (hexgrad, Apache-2.0), fetched by the `kokoro` library from
Hugging Face. ffmpeg (libmp3lame) must be on PATH.
"""
import json
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SCENE = os.path.join(ROOT, "src", "levels", "game.json")
OUT = os.path.join(ROOT, "assets", "voices")
SAMPLE_RATE = 24000
BITRATE = "32k"

ANIMALS = ["rat", "ox", "tiger", "rabbit", "dragon", "snake", "horse", "goat",
           "monkey", "rooster", "dog", "pig", "mochi"]

# voice index -> (Kokoro voice, speed, pitch factor)
VOICES = [
    ("am_puck",    1.20, 1.12),   # Rat: quick, sly, higher
    ("am_onyx",    0.85, 0.88),   # Ox: deep, slow
    ("am_fenrir",  1.00, 0.95),   # Tiger: proud, strong
    ("af_sky",     1.20, 1.08),   # Rabbit: bright, fast
    ("bm_george",  0.88, 0.85),   # Dragon: grand, deep
    ("af_nicole",  0.90, 1.00),   # Snake: soft, sibilant
    ("bm_fable",   1.05, 1.00),   # Horse: dramatic
    ("bf_emma",    0.95, 1.05),   # Goat: gentle
    ("am_liam",    1.15, 1.10),   # Monkey: cheeky
    ("af_jessica", 1.15, 1.15),   # Rooster: shrill, vain
    ("am_michael", 1.10, 1.00),   # Dog: warm, eager
    ("am_santa",   1.00, 0.95),   # Pig: jolly
    ("bm_lewis",   0.85, 0.92),   # Mochi: old, dry
]

EXPANSION = re.compile(r"[#{}<>\[\]]")


def fnv1a32(text):
    h = 0x811C9DC5
    for b in text.encode("utf-8"):
        h ^= b
        h = (h * 0x01000193) & 0xFFFFFFFF
    return "%08x" % h


def find_grammar(o):
    if isinstance(o, dict):
        if any(k.startswith("z_") for k in o):
            return o
        for v in o.values():
            r = find_grammar(v)
            if r is not None:
                return r
    elif isinstance(o, list):
        for v in o:
            r = find_grammar(v)
            if r is not None:
                return r
    return None


def wanted():
    with open(SCENE, encoding="utf-8") as f:
        grammar = find_grammar(json.load(f))
    jobs = {}
    for key in sorted(grammar):
        if not key.startswith("z_"):
            continue
        who = key.split("_")[1]
        voices = range(len(ANIMALS)) if who == "any" else [ANIMALS.index(who)]
        for line in grammar[key]:
            if not isinstance(line, str) or not line or EXPANSION.search(line):
                continue
            for v in voices:
                jobs["%d_%s.mp3" % (v, fnv1a32(line))] = (v, line)
    return jobs


def main():
    os.makedirs(OUT, exist_ok=True)
    jobs = wanted()
    for name in os.listdir(OUT):
        if name.endswith(".mp3") and name not in jobs:
            os.remove(os.path.join(OUT, name))
    todo = sorted((n, j) for n, j in jobs.items() if not os.path.exists(os.path.join(OUT, n)))
    # Optional parallel runs: VOICES_SHARD=i/n renders every n-th clip from i.
    shard = os.environ.get("VOICES_SHARD")
    if shard:
        i, n = (int(x) for x in shard.split("/"))
        todo = todo[i::n]
    print("%d clips wanted, %d to render" % (len(jobs), len(todo)))
    if not todo:
        return
    import numpy as np
    import soundfile as sf
    import torch
    from kokoro import KPipeline
    torch.manual_seed(0)
    if shard:
        torch.set_num_threads(2)
    pipes = {}
    with tempfile.TemporaryDirectory() as tmp:
        for i, (name, (v, line)) in enumerate(todo):
            kv, speed, pitch = VOICES[v]
            lang = kv[0]                       # 'a' American, 'b' British
            if lang not in pipes:
                pipes[lang] = KPipeline(lang_code=lang)
            parts = [r.audio.numpy() for r in pipes[lang](line, voice=kv, speed=speed) if r.audio is not None]
            if not parts:
                print("  no audio for", name, line)
                continue
            wav = os.path.join(tmp, "line.wav")
            sf.write(wav, np.concatenate(parts), SAMPLE_RATE)
            af = "asetrate=%d,aresample=%d,atempo=%.4f," % (int(SAMPLE_RATE * pitch), SAMPLE_RATE, 1.0 / pitch) \
                if abs(pitch - 1.0) > 1e-3 else ""
            af += "silenceremove=start_periods=1:start_threshold=-50dB"
            subprocess.run(["ffmpeg", "-v", "error", "-y", "-i", wav, "-af", af, "-ac", "1",
                            "-ar", str(SAMPLE_RATE), "-c:a", "libmp3lame", "-b:a", BITRATE,
                            "-map_metadata", "-1", "-id3v2_version", "0", "-write_xing", "0",
                            "-fflags", "+bitexact", "-flags:a", "+bitexact",
                            os.path.join(OUT, name)], check=True)
            if i % 25 == 0:
                print("  %d/%d %s" % (i + 1, len(todo), name))
    total = sum(os.path.getsize(os.path.join(OUT, n)) for n in os.listdir(OUT) if n.endswith(".mp3"))
    print("done: %d clips, %.2f MB" % (len(jobs), total / 1e6))


if __name__ == "__main__":
    sys.exit(main())
