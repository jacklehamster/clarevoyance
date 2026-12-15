#!/usr/bin/env python3
"""Film the Tryll session of ZODIAC: replay what the animals really chose and said, frame-exact.

    scripts/make_video.py <tryll-out dir> [output.mp4]       (default build/jam/zodiac.mp4)
    scripts/make_video.py --offline [output.mp4]              (no transcript: scripted animals)

The Windows CI job ("tryll-session") plays scripts/zodiac_session.txt with the real
Tryll Engine piloting the animals and writes tryll-out/mochi_transcript.txt. The
simulation is deterministic, so replaying the same inputs with the recorded moves
(`animal<TAB>tick<TAB>...` lines, injected at the very tick they were applied, via the
`animal-replay` playtest command) gives the very same game, which this records
(frames + the game's own synthesised sound, work/sound.wav) between a title card, a
how-it-works card and the credits.

Env: CV_BIN (game binary, default build/clarevoyance), CV_SESSION (default
scripts/zodiac_session.txt), CV_FILM_WORK (work folder, default $TMPDIR/cv_film); cover: CV_COVER_TOP / CV_COVER_X pick the crop.
"""
import os, shutil, subprocess, sys
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
W, H, FPS = 1280, 720, 30
GOLD, WHITE, GREY = (255, 214, 120), (240, 240, 250), (170, 175, 200)


def font(size, bold=False):
    for f in (("/System/Library/Fonts/Supplemental/Georgia Bold.ttf",) if bold else ()) + (
            "/System/Library/Fonts/Supplemental/Georgia.ttf", "/System/Library/Fonts/Helvetica.ttc",
            "/usr/share/fonts/truetype/dejavu/DejaVuSerif.ttf"):
        if os.path.exists(f):
            return ImageFont.truetype(f, size)
    return ImageFont.load_default()


def draw_lines(img, lines, centre_y):
    d = ImageDraw.Draw(img)
    y = centre_y - sum(s + 18 for _, s, _ in lines) // 2
    for text, size, col in lines:
        f = font(size, bold=size >= 56)
        w = d.textlength(text, font=f)
        d.text(((img.width - w) / 2, y), text, font=f, fill=col, stroke_width=2 if size >= 40 else 0,
               stroke_fill=(10, 10, 20))
        y += size + 18


def card(path, lines, background=None):
    if background and Path(background).exists():
        img = Image.open(background).convert("RGB").resize((W, H))
        img = Image.blend(img, Image.new("RGB", (W, H), (10, 12, 24)), 0.72)
    else:
        img = Image.new("RGB", (W, H), (14, 16, 30))
    draw_lines(img, lines, H // 2)
    img.save(path)


def replay_script(session, transcript, rec):
    """The session's commands, with the recorded Tryll answers in place of live asks."""
    script = []
    if transcript is not None and any(l.startswith("animal\t") for l in open(transcript, encoding="utf-8")):
        script.append(f"animal-replay {transcript}")
    script.append(f"record {rec}")
    mochi = [l.rstrip("\n") for l in open(transcript, encoding="utf-8")
             if l.startswith("mochi\t")] if transcript is not None else []
    k = 0
    for line in open(session, encoding="utf-8"):
        line = line.rstrip("\r\n")
        if line.startswith("await-mochi") or line.startswith("#") or not line.strip():
            continue
        if line.startswith("whisper "):   # (Mochi's old whispers, if a session still has some)
            if k < len(mochi):
                script.append(mochi[k]); k += 1
            continue
        script.append(line)
    script += ["wait 1.5", "record off"]
    return script


def main():
    args = sys.argv[1:]
    offline = "--offline" in args
    args = [a for a in args if a != "--offline"]
    if not args and not offline:
        sys.exit(__doc__)
    src = None if offline else Path(args.pop(0)).resolve()
    out = Path(args[0] if args else ROOT / "build/jam/zodiac.mp4").resolve()
    out.parent.mkdir(parents=True, exist_ok=True)
    transcript = None
    if src is not None:
        transcript = src / "mochi_transcript.txt" if src.is_dir() else src
        if not transcript.exists():
            sys.exit(f"no transcript at {transcript}")
    work = Path(os.environ.get("CV_FILM_WORK") or Path(os.environ.get("TMPDIR", "/tmp")) / "cv_film")
    shutil.rmtree(work, ignore_errors=True)
    (work / "rec").mkdir(parents=True)

    session = Path(os.environ.get("CV_SESSION", ROOT / "scripts/zodiac_session.txt"))
    script = replay_script(session, transcript, work / "rec")
    (work / "cmds.txt").write_text("\n".join(script) + "\n")
    if transcript is not None:
        moves = [l.split("\t") for l in open(transcript, encoding="utf-8") if l.startswith("animal\t")]
        orders = [m for m in moves if len(m) > 2 and m[2] == "order"]
        says = [m for m in moves if len(m) > 2 and m[2] == "say"]
        print(f"replaying {len(orders)} Tryll moves and {len(says)} taunts")
        if not moves:
            print("WARNING: no `animal` lines in the transcript: the animals will follow their scripted patterns")

    binary = Path(os.environ.get("CV_BIN", ROOT / "build/clarevoyance")).resolve()
    env = dict(os.environ, CV_SCENE="src/levels/game.json", CV_PLAYTEST=str(work / "cmds.txt"),
               CV_PLAYTEST_OUT=str(work), CV_MUTE="1")
    env.pop("CV_HEADLESS", None)
    subprocess.run([str(binary)], cwd=ROOT, env=env, check=True, stdout=open(work / "report.txt", "w"))
    frames = sorted((work / "rec").glob("f*.png"))
    print(f"{len(frames)} frames ({len(frames) / FPS:.1f} s of game)")
    bg = frames[len(frames) // 3] if frames else None

    card(work / "title.png", [("ZODIAC", 96, WHITE), ("Twelve doors, twelve beasts", 40, GOLD), ("", 6, GREY),
                              ("Clare sees a moment into the future:", 28, GREY),
                              ("pale ghosts show where each attack will land.", 28, GREY)], bg)
    card(work / "how.png", [("Every animal in this video is piloted live", 34, WHITE),
                            ("by a Tryll Engine agent, on-device:", 34, WHITE), ("", 6, GREY),
                            ("a ToolCall node picks its next move:", 27, GREY),
                            ("attack, power, close in, keep away or feint;", 27, GREY),
                            ("the game carries it out, then a Generate node", 27, GREY),
                            ("voices its taunt in the bubble.", 27, GREY), ("", 6, GREY),
                            ("In the game nothing pauses: they fight and talk at once.", 29, GOLD),
                            ("(Filmed from a CI run on a CPU, where time stood still while the", 21, GREY),
                            ("model thought; its real choices are replayed here at their tick.)", 21, GREY)], bg)
    card(work / "end.png", [("Made with Tryll Engine", 60, GOLD), ("", 10, GREY),
                            ("ZODIAC  -  Tryll AI Companion Jam 2026", 32, WHITE),
                            ("Windows: Play Zodiac.exe  -  browser: clare.dobuki.net", 26, GREY)], bg)

    def still(name, seconds):
        clip = work / f"{name}.mp4"
        subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-loop", "1", "-i", str(work / f"{name}.png"),
                        "-f", "lavfi", "-i", "anullsrc=r=44100:cl=stereo", "-t", str(seconds),
                        "-vf", f"fps={FPS},format=yuv420p,fade=in:0:12,fade=out:{int(seconds * FPS) - 12}:12",
                        "-c:v", "libx264", "-c:a", "aac", "-ar", "44100", "-ac", "2", "-shortest", str(clip)],
                       check=True)
        return clip

    game = work / "game.mp4"
    sound = work / "sound.wav"
    audio_in = ["-i", str(sound)] if sound.exists() else ["-f", "lavfi", "-i", "anullsrc=r=44100:cl=stereo"]
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-framerate", str(FPS), "-i", str(work / "rec/f%05d.png"),
                    *audio_in, "-vf", "format=yuv420p", "-c:v", "libx264", "-crf", "18",
                    "-c:a", "aac", "-ar", "44100", "-ac", "2", "-shortest", str(game)], check=True)
    parts = [still("title", 4), still("how", 6), game, still("end", 4)]
    (work / "list.txt").write_text("".join(f"file '{p}'\n" for p in parts))
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "concat", "-safe", "0", "-i", str(work / "list.txt"),
                    "-c:v", "libx264", "-crf", "20", "-c:a", "aac", str(out)], check=True)
    print("video:", out)
    print("frames:", work / "rec")


def cover(frame, out):
    """The itch.io cover (630x500) from a gameplay frame, with the title."""
    img = Image.open(frame).convert("RGB")
    top = int(os.environ.get("CV_COVER_TOP", "130"))   # below the HUD and the bubble
    cw = int((img.height - top) * 630 / 500)
    x0 = int(os.environ.get("CV_COVER_X", (img.width - cw) // 2))
    img = img.crop((x0, top, x0 + cw, img.height)).resize((630, 500), Image.LANCZOS)
    shade = Image.new("RGB", img.size, (8, 10, 22))
    mask = Image.linear_gradient("L").resize(img.size).point(lambda v: int(max(0, 200 - v * 1.4)))
    img = Image.composite(shade, img, mask)
    d = ImageDraw.Draw(img)
    for text, size, y, col in (("ZODIAC", 78, 22, WHITE), ("Twelve doors, twelve beasts", 28, 112, GOLD)):
        f = font(size, bold=size > 50)
        w = d.textlength(text, font=f)
        d.text(((630 - w) / 2, y), text, font=f, fill=col, stroke_width=3 if size > 50 else 2, stroke_fill=(10, 10, 20))
    f = font(20)
    t = "Made with Tryll Engine"
    d.text((630 - d.textlength(t, font=f) - 14, 466), t, font=f, fill=GOLD, stroke_width=2, stroke_fill=(10, 10, 20))
    img.save(out)


if __name__ == "__main__":
    if len(sys.argv) == 4 and sys.argv[1] == "--cover":
        cover(sys.argv[2], sys.argv[3])
    else:
        main()
