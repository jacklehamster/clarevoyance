#!/usr/bin/env python3
"""Film the Tryll session: replay what Mochi really chose and said, frame-exact.

    scripts/make_video.py <tryll-out dir with mochi_transcript.txt> <output.mp4>

The Windows CI job ("tryll-session") plays scripts/mochi_session.txt with the
real Tryll Engine and writes mochi_transcript.txt (one line per whisper: words,
tool, argument, Mochi's reply). The simulation is deterministic, so replaying
the same inputs with those answers gives the very same game, which this records
(frames + synthesised sound) and puts between a title card and the credits.
"""
import os, shutil, subprocess, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
W, H, FPS = 1280, 720, 30


def font(size):
    for f in ("/System/Library/Fonts/Supplemental/Georgia.ttf", "/System/Library/Fonts/Helvetica.ttc",
              "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf"):
        if os.path.exists(f):
            return ImageFont.truetype(f, size)
    return ImageFont.load_default()


def card(path, lines):
    img = Image.new("RGB", (W, H), (14, 16, 30))
    d = ImageDraw.Draw(img)
    y = H // 2 - sum(s + 18 for _, s, _ in lines) // 2
    for text, size, col in lines:
        f = font(size)
        w = d.textlength(text, font=f)
        d.text(((W - w) / 2, y), text, font=f, fill=col)
        y += size + 18
    img.save(path)


def main():
    src, out = Path(sys.argv[1]), Path(sys.argv[2]).resolve()
    turns = [l.rstrip("\n") for l in open(src / "mochi_transcript.txt", encoding="utf-8") if l.startswith("mochi\t")]
    work = Path(os.environ.get("TMPDIR", "/tmp")) / "cv_film"
    shutil.rmtree(work, ignore_errors=True)
    (work / "rec").mkdir(parents=True)

    script, k = [f"record {work / 'rec'}"], 0
    for line in open(ROOT / "scripts/mochi_session.txt", encoding="utf-8"):
        line = line.rstrip("\n")
        if line.startswith("await-mochi") or line.startswith("#") or not line.strip():
            continue
        if line.startswith("whisper "):
            if k < len(turns):
                script.append(turns[k]); k += 1
            continue
        script.append(line)
    script += ["wait 2", "record off"]
    (work / "cmds.txt").write_text("\n".join(script) + "\n")
    print(f"{k} of {len(turns)} Tryll answers replayed")

    env = dict(os.environ, CV_SCENE="src/levels/game.json", CV_PLAYTEST=str(work / "cmds.txt"),
               CV_PLAYTEST_OUT=str(work), CV_MUTE="1")
    subprocess.run([str(ROOT / "build/clarevoyance")], cwd=ROOT, env=env, check=True, stdout=subprocess.DEVNULL)

    gold, white, grey = (255, 214, 120), (240, 240, 250), (160, 165, 190)
    card(work / "title.png", [("CLAREVOYANCE", 72, white), ("with Mochi, the cat wizard", 34, gold), ("", 10, grey),
                              ("Clare sees a moment into the future.", 28, grey),
                              ("Mochi understands what you whisper to him.", 28, grey)])
    card(work / "how.png", [("Everything Mochi chooses and says in this video", 30, white),
                            ("was decided by a Tryll Engine agent, on-device:", 30, white),
                            ("a ToolCall node picks his spell (the game is the tool),", 26, grey),
                            ("a Generate node gives his reply from the game's result.", 26, grey)])
    card(work / "end.png", [("Made with Tryll Engine", 56, gold), ("", 10, grey),
                            ("Clarevoyance - Tryll AI Companion Jam 2026", 30, white),
                            ("world, art, sound and music generated as you play", 24, grey)])

    def still(name, seconds):
        clip = work / f"{name}.mp4"
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-loop", "1", "-i", str(work / f"{name}.png"),
                        "-f", "lavfi", "-i", "anullsrc=r=44100:cl=stereo", "-t", str(seconds),
                        "-vf", f"fps={FPS},format=yuv420p,fade=in:0:12,fade=out:{int(seconds * FPS) - 12}:12",
                        "-c:v", "libx264", "-c:a", "aac", "-shortest", str(clip)], check=True)
        return clip

    game = work / "game.mp4"
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-framerate", str(FPS), "-i", str(work / "rec/f%05d.png"),
                    "-i", str(work / "rec/sound.wav"), "-vf", "format=yuv420p", "-c:v", "libx264", "-crf", "18",
                    "-c:a", "aac", "-shortest", str(game)], check=True)
    parts = [still("title", 4), still("how", 5), game, still("end", 4)]
    (work / "list.txt").write_text("".join(f"file '{p}'\n" for p in parts))
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", str(work / "list.txt"),
                    "-c:v", "libx264", "-crf", "20", "-c:a", "aac", str(out)], check=True)
    print("video:", out)


if __name__ == "__main__":
    main()
