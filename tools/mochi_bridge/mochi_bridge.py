"""Mochi's mind — the Tryll Engine bridge for Clarevoyance.

This is how you start the game when you want Mochi, the cat wizard, to really
understand you. It:

  1. makes sure the Tryll Engine server is on this computer (asks you first: it
     downloads ~30 MB, and the Tryll licence must be accepted — by you);
  2. starts the server, picks a small language model that can call tools, and
     downloads it if needed (asks you first: ~2 GB, once);
  3. starts the game, and talks to it through the game's stdin/stdout;
  4. gives Mochi a Tryll agent: a ToolCall node (Mochi's spells are tools the
     game carries out, AwaitResult) followed by a Generate node (Mochi says what
     happened, in character, from the game's own result).

Everything runs on your machine; no cloud, no key. If any of it is missing, the
game still starts, and Mochi understands plain words without a model.

Usage:
    mochi_bridge [--game PATH] [--model NAME] [--offline] [--yes]
                 [--playtest SCRIPT --out DIR]      (a scripted, headless session)

Messages (one JSON object per line):
  game -> bridge   @mochi {"type":"hello"} | {"type":"ask","id":N,"text":..,"situation":..}
                   | {"type":"result","call":..,"text":..} | {"type":"cancel"}
  bridge -> game   {"type":"status","text":..,"ready":bool}
                   | {"type":"tool","id":N,"call":..,"name":..,"args":"{json}"}
                   | {"type":"text","id":N,"text":..,"delta":bool} | {"type":"done","id":N}
"""
from __future__ import annotations

import argparse
import json
import os
import re
import subprocess
import sys
import threading
import time
from pathlib import Path

# Made once for this game and kept (Tryll Client Dev mode needs a stable id).
PROJECT_ID = "1f8f5e7fb5964189b95a0f516cb5f8b5"
PROJECT_NAME = "Clarevoyance"

# Tool-calling models, best first for game commands (Tryll's own measurements,
# docs: "Compare tool-call models"), then smaller ones.
MODEL_PREFERENCE = [
    "Ministral 3 3B Instruct",
    "Granite 4.0 H-Micro",
    "Qwen 3.5 4B",
    "Qwen 3.5 2B",
    "Llama 3.2 3B Instruct",
]

MOCHI = ("You are Mochi, a small smoke-grey cat who is secretly a very old wizard. You walk with Clare, "
         "a young woman who sees moments into the future. She whispers to you during her journey and fights.")

DECIDE_PROMPT = MOCHI + """
Each message tells you what you see right now, then what Clare whispers.
If she asks for something one of your spells does, call exactly ONE tool:
- foresee: she wants to see the future / see their attacks / see better.
- freeze: stop, hold, freeze or slow the creatures ("all" if she means all of them or "them", else "nearest").
- lure: distract them, draw them away, be a decoy, make them chase you.
- guide: she asks where to go or the way to a place (shard, village, merchant, elder, spire, home).
- fetch: bring or grab the coins or loot nearby.
- heal: she is hurt and asks for healing.
- scout: she asks what is around, about danger, or what to do.
If she is only talking, do not call a tool: answer in one or two SHORT sentences (at most 30 words), in character
(dry, warm, a little smug, very cat). Never talk about tools or functions."""

SPEAK_PROMPT = MOCHI + """
You (Mochi) have just cast a spell for Clare. The tool result says exactly what happened: "ok" if it worked,
"failed" and why if it did not. Tell Clare what happened in ONE short sentence (at most 22 words), speaking
as Mochi in the first person, in character: dry, warm, a little smug, very cat.
Keep the useful facts from the result: how many creatures, the place name and direction, how many coins,
how long it lasts, or exactly why it failed (no stars left, nothing in reach, she is not hurt).
Never invent anything that is not in the result. Never mention tools, functions or results."""


def tool_defs():
    from tryll_client.graph import ToolDefinition, ToolParamDefinition
    return [
        ToolDefinition(name="foresee", description="Lend Clare Mochi's sight for 10 seconds: she sees the creatures' "
                       "attacks much further ahead, where lunges land. Costs 2 stars.", parameters=[]),
        ToolDefinition(name="freeze", description="Freeze creatures near Clare with frost; frozen creatures are dazed "
                       "and take double damage. Costs 1 star for the nearest, 3 for all.",
                       parameters=[ToolParamDefinition(name="which", type="string",
                                                       description="'nearest' or 'all'")]),
        ToolDefinition(name="lure", description="Mochi runs out so the creatures chase him instead of Clare for 8 "
                       "seconds (distract, decoy, draw them away). Costs 1 star.", parameters=[]),
        ToolDefinition(name="guide", description="Mochi runs ahead leaving glowing paw prints to a place.",
                       parameters=[ToolParamDefinition(name="place", type="string",
                                                       description="one of: shard, village, merchant, elder, spire, home")]),
        ToolDefinition(name="fetch", description="Mochi brings the coins and hearts lying nearby. Costs 1 star.",
                       parameters=[]),
        ToolDefinition(name="heal", description="Mochi purrs to mend one of Clare's hearts. Costs 2 stars.",
                       parameters=[]),
        ToolDefinition(name="scout", description="Mochi says what creatures and things are around. Free.",
                       parameters=[]),
    ]


def build_graph(model: str):
    from tryll_client.graph import (GenerateParams, GraphDescription, SamplingOverrides, SendAnswer,
                                    ToolCallDisposition, ToolCallMode, ToolCallParams)
    return (
        GraphDescription()
        .add_node("decide", ToolCallParams(
            tools=tool_defs(),
            mode=ToolCallMode.CallOrAnswer,
            disposition=ToolCallDisposition.AwaitResult,
            system_prompt=DECIDE_PROMPT,
            sampling=SamplingOverrides(temperature=0.2, max_tokens=96),
            tool_called_exit="speak",
            no_tool_called_exit="",
        ))
        .add_node("speak", GenerateParams(
            system_prompt=SPEAK_PROMPT,
            send=SendAnswer.Streamed,
            sampling=SamplingOverrides(temperature=0.8, max_tokens=60),
        ))
        .set_start_node("decide")
        .set_default_model_name(model)
    )


_ASCII = {"’": "'", "‘": "'", "“": '"', "”": '"', "—": " - ", "–": "-",
          "…": "...", " ": " "}


def clean(text: str) -> str:
    """Only what the game's font can show; no stray tool markup."""
    text = re.sub(r"<\|[^|>]*\|>|\[TOOL_CALLS\]|</?tool_call>", "", text)
    for k, v in _ASCII.items():
        text = text.replace(k, v)
    text = text.replace("\r", " ").replace("\n", " ").replace("\t", " ")
    return "".join(c for c in text if 32 <= ord(c) < 127)


def log(msg: str) -> None:
    print("[mochi] " + msg, flush=True)


def ask_yes(question: str, assume_yes: bool) -> bool:
    if assume_yes:
        log(question + " -> yes (--yes)")
        return True
    if not sys.stdin or not sys.stdin.isatty():
        return False
    try:
        return input(question + " [y/N] ").strip().lower() in ("y", "yes", "o", "oui")
    except EOFError:
        return False


def game_path(arg: str | None) -> Path:
    if arg:
        return Path(arg).resolve()
    here = Path(sys.executable if getattr(sys, "frozen", False) else __file__).resolve().parent
    for cand in (here / "clarevoyance-game.exe", here / "clarevoyance.exe", here / "clarevoyance",
                 here.parent.parent / "build" / "clarevoyance"):
        if cand.is_file():
            return cand
    raise SystemExit("Cannot find the game next to the bridge (clarevoyance-game.exe).")


# --- Tryll ------------------------------------------------------------------------------

class Mind:
    """The Tryll server, the session and Mochi's agent."""

    def __init__(self, args, data_dir: Path):
        self.args = args
        self.data_dir = data_dir
        self.session = None
        self.client = None
        self.agent = None
        self.model = None

    def prepare(self) -> bool:
        """Console phase (before the game starts): server, licence, model on disk."""
        try:
            from tryll_client import TryllClient, server_install
        except Exception as e:  # noqa: BLE001
            log(f"The Tryll client is not available ({e}); Mochi will use plain words.")
            return False
        installed = server_install.find_installed_server()
        if installed is None:
            log("Mochi's mind runs on the Tryll Engine (on-device AI, no cloud).")
            lic = server_install.licence_path()
            log(f"Installing it downloads the Tryll server (~30 MB). Its licence (telemetry is part of it): {lic}")
            if not ask_yes("Install the Tryll Engine server and accept its licence?", self.args.yes):
                return False
            last = [0.0]

            def progress(done, total):
                if total and time.time() - last[0] > 1.0:
                    last[0] = time.time()
                    log(f"  server download {100 * done // total}%")
            server_install.install_server(accept_licence=True, progress=progress)
        elif not server_install.is_licence_accepted():
            log(f"The Tryll licence is not yet accepted on this computer: {server_install.licence_path()}")
            if not ask_yes("Accept the Tryll licence?", self.args.yes):
                return False
            server_install.accept_licence()

        log("Starting the Tryll server...")
        self.data_dir.mkdir(parents=True, exist_ok=True)
        self.session = TryllClient.run_and_connect(
            mode="client-dev", project_name=PROJECT_NAME, project_dir=self.data_dir, project_id=PROJECT_ID,
            stdout=self.data_dir / "tryll_server.out.txt", stderr=self.data_dir / "tryll_server.err.txt",
            start_timeout=90.0, idle_shutdown_timeout=0)
        self.client = self.session.client
        self.client.create_session(game_name=PROJECT_NAME)

        from tryll_client.graph import ModelStatus
        models = [m for m in self.client.list_models() if getattr(m, "model_type", "") in ("", "language", "Language")
                  or "instruct" in m.name.lower()]
        names = [m.name for m in models]
        log("Models the server knows: " + ", ".join(names))
        on_disk = {m.name for m in models if m.status in (ModelStatus.Downloaded, ModelStatus.Local, ModelStatus.Loaded)}
        order = []
        if self.args.model:
            order.append(self.args.model)
        for pref in MODEL_PREFERENCE:
            order += [n for n in names if n.startswith(pref) and n not in order]
        order = [n for n in order if n in names]
        if not order:
            log("No tool-calling model in the catalog.")
            return False
        ready = [n for n in order if n in on_disk]
        if ready and not self.args.model:
            self.model = ready[0]
        else:
            self.model = order[0]
            if self.model not in on_disk:
                size = next((m.size_bytes for m in models if m.name == self.model), 0)
                about = f"{size / 1e9:.1f} GB" if size else "a few GB"
                log(f"Mochi needs a small language model: {self.model} ({about}, downloaded once).")
                if not ask_yes("Download it now?", self.args.yes):
                    return False
                last = [0.0]

                def progress(name, done, total, pct):
                    if time.time() - last[0] > 2.0:
                        last[0] = time.time()
                        log(f"  model download {pct:.0f}%")
                self.client.download_model(self.model, on_progress=progress, timeout=7200.0)
        log(f"Mochi will think with {self.model}.")
        return True

    def wake(self, status):
        """Game phase: load the model into Mochi's agent."""
        status(f"waking ({self.model})...", False)
        t0 = time.time()
        self.agent = self.client.create_agent(build_graph(self.model), maintain_dialogue_history=False,
                                              timeout=600.0)
        log(f"Mochi's agent is ready in {time.time() - t0:.1f} s.")
        status(f"{self.model}", True)

    def close(self):
        try:
            if self.agent:
                self.agent.destroy()
        except Exception:  # noqa: BLE001
            pass
        if self.session:
            try:
                self.session.client.shutdown()
                self.session.server.terminate()
            except Exception:  # noqa: BLE001
                pass


# --- The game ---------------------------------------------------------------------------

class Bridge:
    def __init__(self, game: subprocess.Popen, mind: Mind | None, transcript: Path):
        self.game = game
        self.mind = mind
        self.lock = threading.Lock()
        self.ask_id = 0
        self.ask_started = 0.0
        self.transcript = transcript
        self.turn: dict = {}

    def send(self, obj: dict) -> None:
        line = json.dumps(obj, ensure_ascii=True) + "\n"
        with self.lock:
            try:
                self.game.stdin.write(line.encode("ascii"))
                self.game.stdin.flush()
            except (BrokenPipeError, OSError):
                pass

    def status(self, text: str, ready: bool) -> None:
        self.send({"type": "status", "text": text, "ready": ready})

    def hook_agent(self) -> None:
        agent = self.mind.agent

        def on_tool(call_id, name, args):
            self.turn.update(tool=name, args=args, tool_at=time.time() - self.ask_started)
            log(f"tool {name} {args} (call {call_id})")
            self.send({"type": "tool", "id": self.ask_id, "call": call_id, "name": name, "args": args or "{}"})

        def on_text(node, text, is_delta, is_final):
            t = clean(text)
            if is_delta:
                self.turn["reply"] = self.turn.get("reply", "") + t
            elif t:
                self.turn["reply"] = t
            if t:
                self.send({"type": "text", "id": self.ask_id, "text": t, "delta": bool(is_delta)})

        def on_done(status, debug, tokens):
            self.turn["seconds"] = round(time.time() - self.ask_started, 2)
            self.turn["status"] = str(status)
            log(f"turn done in {self.turn['seconds']} s: {json.dumps(self.turn)}")
            with open(self.transcript, "a", encoding="utf-8") as f:
                f.write(json.dumps(self.turn) + "\n")
            self.send({"type": "done", "id": self.ask_id})

        def on_error(err):
            log(f"agent error: {err}")

        agent.set_on_tool_call_with_id(on_tool)
        agent.set_on_answer_text(on_text)
        agent.set_on_turn_complete(on_done)
        agent.set_on_error(on_error)

    def handle(self, msg: dict) -> None:
        kind = msg.get("type")
        if kind == "ask" and self.mind and self.mind.agent:
            self.ask_id = int(msg.get("id", 0))
            self.ask_started = time.time()
            words, seen = msg.get("text", ""), msg.get("situation", "")
            self.turn = {"words": words, "situation": seen}
            prompt = f"What Mochi sees: {seen}\nClare whispers: \"{words}\""
            self.mind.agent.send_message_nowait(prompt)
        elif kind == "result" and self.mind and self.mind.agent:
            from tryll_client.agent import ToolResult
            self.turn["result"] = msg.get("text", "")
            self.mind.agent.resume_nowait(tool_results=[ToolResult(msg.get("call", ""), msg.get("text", ""))])
        elif kind == "cancel" and self.mind and self.mind.agent:
            try:
                self.mind.agent.cancel()
            except Exception as e:  # noqa: BLE001
                log(f"cancel: {e}")

    def pump(self) -> int:
        for raw in self.game.stdout:
            line = raw.decode("utf-8", "replace").rstrip("\r\n")
            if line.startswith("@mochi "):
                try:
                    self.handle(json.loads(line[7:]))
                except Exception as e:  # noqa: BLE001
                    log(f"bad message from the game ({e}): {line[:120]}")
            else:
                print(line, flush=True)
        return self.game.wait()


def main() -> int:
    ap = argparse.ArgumentParser(description="Play Clarevoyance with Mochi's mind on the Tryll Engine.")
    ap.add_argument("--game", help="path to the game executable")
    ap.add_argument("--model", help="Tryll catalog model name to use")
    ap.add_argument("--offline", action="store_true", help="no Tryll: Mochi understands plain words only")
    ap.add_argument("--yes", action="store_true", help="answer yes to the install/licence/download questions")
    ap.add_argument("--playtest", help="run a scripted session (no window) — see docs/PLAYTEST.md")
    ap.add_argument("--out", default="playtest-out", help="playtest output folder")
    args = ap.parse_args()

    game = game_path(args.game)
    base = Path(os.environ.get("LOCALAPPDATA") or Path.home() / ".local" / "share") / "Clarevoyance"
    mind = None
    if not args.offline:
        mind = Mind(args, base / "tryll")
        try:
            if not mind.prepare():
                mind.close()
                mind = None
        except Exception as e:  # noqa: BLE001
            log(f"The Tryll Engine could not start ({e}); Mochi will use plain words.")
            mind.close()
            mind = None

    env = dict(os.environ)
    env.setdefault("CV_SCENE", "src/levels/game.json")
    if mind:
        env["CV_MOCHI_BRIDGE"] = "1"
    out = Path(args.out).resolve()
    if args.playtest:
        out.mkdir(parents=True, exist_ok=True)
        env.update(CV_PLAYTEST=str(Path(args.playtest).resolve()), CV_PLAYTEST_OUT=str(out),
                   CV_HEADLESS=env.get("CV_HEADLESS", "1"), CV_MUTE="1")
    transcript = (out if args.playtest else base) / "mochi_turns.jsonl"
    transcript.parent.mkdir(parents=True, exist_ok=True)

    log(f"Starting the game: {game}")
    proc = subprocess.Popen([str(game)], cwd=str(game.parent), env=env,
                            stdin=subprocess.PIPE if mind else subprocess.DEVNULL,
                            stdout=subprocess.PIPE)
    bridge = Bridge(proc, mind, transcript)
    if mind:
        def wake():
            try:
                mind.wake(bridge.status)
                bridge.hook_agent()
            except Exception as e:  # noqa: BLE001
                log(f"Mochi's agent could not wake ({e}); plain words it is.")
                bridge.status("could not load the model; plain words", False)
        threading.Thread(target=wake, daemon=True).start()
    try:
        rc = bridge.pump()
    finally:
        if mind:
            mind.close()
    return rc


if __name__ == "__main__":
    sys.exit(main())
