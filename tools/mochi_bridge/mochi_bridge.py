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

The Twelve Trials: each arena animal has its own agent (same pattern, made on first use):
  game -> bridge   @mochi {"type":"animal","id":N,"animal":"rat".."pig"|"cat","situation":..}
  bridge -> game   {"type":"tool","id":N,"call":C,"name":"attack"|"power"|"close_in"|"keep_away"|"feint",
                    "args":"{json}"}     (attack: {"style": short name}; the others: {})
  game -> bridge   @mochi {"type":"result","call":C,"text":"ok: .."|"failed: .."}   (routed by call id)
  bridge -> game   {"type":"text","id":N,"text":..,"delta":true} ... then {"type":"done","id":N}
A new "animal" request cancels the one still running (its id gets nothing more); "cancel" cancels all.
On any model error the bridge still sends {"type":"done","id":N}.
"""
from __future__ import annotations

import argparse
import json
import os
import queue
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


# --- The Twelve Trials: the zodiac animals' minds ----------------------------------------
#
# Each arena animal is piloted by its own Tryll agent (made the first time the game asks
# for that animal): a ToolCall node that must pick one move (the game carries it out and
# says what happened), then a Generate node that speaks one short taunt in character.

ANIMALS = ("rat", "ox", "tiger", "rabbit", "dragon", "snake",
           "horse", "goat", "monkey", "rooster", "dog", "pig", "cat")

PERSONAS = {
    "rat": "You are the Rat, winner of the Great Race: you rode on the Ox's back and leapt ahead at the line, "
           "and you tricked the Cat out of the race. Smug, quick, squeaky, endlessly pleased with your own cleverness.",
    "ox": "You are the Ox: honest, patient, slow-spoken and kind, a little hurt that the Rat rode your back and "
          "beat you; second place and too polite to complain much.",
    "tiger": "You are the Tiger: vain and regal, proud of your stripes, still boasting that you swam the great "
             "river against the current and came third.",
    "rabbit": "You are the Rabbit: twitchy, giggly and vain about your luck; you hopped across stones and logs "
              "and came fourth without getting wet (the Dragon blew you a log, which you rarely admit).",
    "dragon": "You are the Dragon: ancient, grandiose and secretly kind; you came fifth because you stopped to make "
              "rain for thirsty villages and to blow the Rabbit a log. You speak in centuries.",
    "snake": "You are the Snake: sly, hissing and patient; you hid coiled in the Horse's hoof and startled it "
             "to steal sixth place, and you still enjoy teasing the Horse about it.",
    "horse": "You are the Horse: theatrical, vain about your mane, still outraged that the Snake hid in your hoof "
             "and stole your place. Everything is a tragedy or a triumph.",
    "goat": "You are the Goat: gentle, dreamy and artistic, fond of weaving and painting; you built a raft with "
            "the Monkey and the Rooster and came eighth.",
    "monkey": "You are the Monkey: a cheeky prankster who copies everyone; you shared a raft with the Goat and the "
              "Rooster, steered it badly, and pranked the Rooster all the way.",
    "rooster": "You are the Rooster: vain and loud, certain the sun rises because you crow; you shared a raft with "
               "the Goat and the Monkey and fuss endlessly over your comb and feathers.",
    "dog": "You are the Dog: loyal, warm, overexcited and easily distracted; you came eleventh because you stopped "
           "to bathe in the river, and you want everyone, even Clare, to be your friend.",
    "pig": "You are the Pig: a cheerful glutton who came last because you stopped to eat and nap, and are proud "
           "of it; you think about snacks, naps and dumplings.",
    "cat": "You are Mochi, the Cat: a small smoke-grey cat and a very old wizard, the forgotten thirteenth animal. "
           "The Rat, once your friend, promised to wake you for the Great Race and didn't, so the calendar forgot "
           "you. You are dry, ironic, nostalgic and secretly lonely; your pride is wounded but you are not evil. "
           "You copied the twelve animals' powers; your 'feint' shows Clare a false foresight ghost.",
}

ARENA = (" You fight Clare, a young woman who sees moments into the future, in the arena of the Twelve Trials. "
         "Each trial is one of the zodiac animals; this one is yours.")

ANIMAL_DECIDE = """
Each message describes the fight right now: both fighters' health, the distance between you, your
cooldowns, and what just happened. Choose your next move by calling exactly ONE tool:
- power: your signature power move. Use it whenever it is READY (not on cooldown) and you are not about to fall.
- attack: an ordinary strike. Use it when Clare is close (in reach) and your power is not ready.
- close_in: rush toward Clare. Use it when she is far away and you are healthy.
- keep_away: back off and keep your distance. Use it when your health is low, or right after she hit you hard.
- feint: fake an attack to bait her dodge. Use it when she keeps dodging you or when everything else is cooling down.
Always call a tool. Never answer in words."""

ANIMAL_SPEAK = """
You have just made a move against Clare. Now say ONE short line to Clare (at most 15 words), in character,
in the first person. NEVER describe the fight, the move, the hit or its result: no combat commentary.
Instead either mock Clare playfully, or talk about yourself: your vanity, your grudges, your habits,
your memories of the Great Race, your opinion of the other animals. Be witty and family-friendly.
No stage directions, no quotes, no lists. Never mention tools, functions or results."""


def animal_tool_defs():
    from tryll_client.graph import ToolDefinition, ToolParamDefinition
    return [
        ToolDefinition(name="attack", description="Strike Clare with an ordinary attack. Best when she is close "
                       "(in reach) and your power move is not ready.",
                       parameters=[ToolParamDefinition(name="style", type="string",
                                                       description="a short name for the attack, two or three "
                                                                   "words in your style (e.g. 'tail whip')")]),
        ToolDefinition(name="power", description="Unleash your signature power move. Strongest choice whenever "
                       "the situation says it is READY; it fails while on cooldown.", parameters=[]),
        ToolDefinition(name="close_in", description="Rush toward Clare to get in reach. Use when she is far away "
                       "and you are healthy.", parameters=[]),
        ToolDefinition(name="keep_away", description="Back off and keep your distance to recover. Use when your "
                       "health is low or she just hit you hard.", parameters=[]),
        ToolDefinition(name="feint", description="Fake an attack to bait her into dodging the wrong way. Use when "
                       "she keeps dodging, or when your other moves are cooling down.", parameters=[]),
    ]


def build_animal_graph(model: str, animal: str):
    from tryll_client.graph import (GenerateParams, GraphDescription, SamplingOverrides, SendAnswer,
                                    ToolCallDisposition, ToolCallMode, ToolCallParams)
    persona = PERSONAS.get(animal, f"You are the {animal.capitalize()}.") + ARENA
    return (
        GraphDescription()
        .add_node("decide", ToolCallParams(
            tools=animal_tool_defs(),
            mode=ToolCallMode.RequireCall,
            disposition=ToolCallDisposition.AwaitResult,
            system_prompt=persona + ANIMAL_DECIDE,
            sampling=SamplingOverrides(temperature=0.1, max_tokens=48),
            tool_called_exit="speak",
            no_tool_called_exit="",
            pause_timeout_ms=15000,
        ))
        .add_node("speak", GenerateParams(
            system_prompt=persona + ANIMAL_SPEAK,
            send=SendAnswer.Streamed,
            sampling=SamplingOverrides(temperature=0.8, max_tokens=36),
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

    def animal_agent(self, animal: str):
        """A fresh agent for one zodiac animal (stateless: each turn stands alone)."""
        return self.client.create_agent(build_animal_graph(self.model, animal), maintain_dialogue_history=False,
                                        timeout=600.0)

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


# --- The arena animals ------------------------------------------------------------------

class AnimalTurn:
    def __init__(self, turn_id: int, animal: str, situation: str):
        self.id = turn_id
        self.animal = animal
        self.started = time.time()
        self.record: dict = {"animal": animal, "id": turn_id, "situation": situation}
        self.cancelled = False   # we cancelled it (newer request or the game's cancel): say nothing more
        self.done_sent = False


class Arena:
    """The zodiac animals' agents. All blocking Tryll calls (creating an agent, cancelling a turn)
    run on one worker thread, so the game's stdout is always read without delay."""

    def __init__(self, bridge: "Bridge"):
        self.bridge = bridge
        self.agents: dict = {}      # animal -> agent proxy (made lazily)
        self.active: dict = {}      # animal -> the AnimalTurn running on that agent
        self.calls: dict = {}       # tool call id -> (agent, AnimalTurn)
        self.pending_cancels: dict = {}  # animal -> TurnCompletes still due for turns we cancelled
        self.lock = threading.Lock()
        self.queue: queue.Queue = queue.Queue()
        self.worker = None

    # -- from the game (pump thread) --
    def submit(self, kind: str, msg: dict) -> None:
        if self.worker is None:
            self.worker = threading.Thread(target=self._work, daemon=True)
            self.worker.start()
        self.queue.put((kind, msg))

    def result(self, call: str, text: str) -> bool:
        """Route a tool result to the animal that made the call; False if it is not an animal's call."""
        from tryll_client.agent import ToolResult
        with self.lock:
            entry = self.calls.pop(call, None)
        if entry is None:
            return False
        agent, turn = entry
        turn.record["result"] = text
        if not turn.cancelled:
            try:
                agent.resume_nowait(tool_results=[ToolResult(call, text)])
            except Exception as e:  # noqa: BLE001
                log(f"{turn.animal}: resume failed ({e})")
                self._finish(turn, "resume failed")
        return True

    # -- the worker --
    def _work(self) -> None:
        while True:
            batch = [self.queue.get()]
            while True:
                try:
                    batch.append(self.queue.get_nowait())
                except queue.Empty:
                    break
            for i, (kind, msg) in enumerate(batch):
                try:
                    if kind == "ask":
                        if i + 1 < len(batch):   # a newer request (or a cancel) already waits: drop this one
                            continue
                        self._ask(msg)
                    elif kind == "cancel":
                        self._cancel_all()
                except Exception as e:  # noqa: BLE001
                    log(f"arena: {kind} failed ({e})")
                    if kind == "ask":
                        self.bridge.send({"type": "done", "id": int(msg.get("id", 0))})

    def _cancel_all(self) -> None:
        with self.lock:
            running = [(a, t) for a, t in self.active.items() if t is not None]
            for a, t in running:
                if not t.done_sent:
                    # its TurnComplete (Cancelled, or Success if it just ended) is still to come: skip it
                    self.pending_cancels[a] = self.pending_cancels.get(a, 0) + 1
                t.cancelled = True
                self.active[a] = None
        for animal, turn in running:
            agent = self.agents.get(animal)
            if agent is None:
                continue
            log(f"{animal}: cancelling turn {turn.id}")
            try:
                agent.cancel()
            except Exception as e:  # noqa: BLE001
                log(f"{animal}: cancel failed ({e})")

    def _ask(self, msg: dict) -> None:
        turn_id = int(msg.get("id", 0))
        animal = str(msg.get("animal", "")).strip().lower()
        situation = str(msg.get("situation", ""))
        if animal not in ANIMALS:
            log(f"arena: unknown animal {animal!r}")
            self.bridge.send({"type": "done", "id": turn_id})
            return
        self._cancel_all()   # latency over completeness: the old turn is no longer wanted
        mind = self.bridge.mind
        self.bridge.woken.wait(timeout=600.0)
        if not mind or not mind.agent:
            self.bridge.send({"type": "done", "id": turn_id})
            return
        agent = self.agents.get(animal)
        if agent is None:
            t0 = time.time()
            agent = mind.animal_agent(animal)
            self._hook(animal, agent)
            self.agents[animal] = agent
            log(f"{animal}: agent ready in {time.time() - t0:.1f} s")
        turn = AnimalTurn(turn_id, animal, situation)
        with self.lock:
            self.active[animal] = turn
        prompt = f"The fight right now: {situation}\nYour move?"
        fut = agent.send_message_nowait(prompt)

        def sent(f):
            try:
                err = f.exception()
            except Exception as e:  # noqa: BLE001  (cancelled future)
                err = e
            if err is not None:
                log(f"{animal}: turn {turn_id} failed ({err})")
                self._finish(turn, "error", clear=True)
        fut.add_done_callback(sent)

    def _finish(self, turn: AnimalTurn, status: str, clear: bool = False) -> None:
        with self.lock:
            if clear and self.active.get(turn.animal) is turn:
                self.active[turn.animal] = None
            if turn.done_sent or turn.cancelled:
                return
            turn.done_sent = True
        turn.record["seconds"] = round(time.time() - turn.started, 2)
        turn.record["status"] = status
        log(f"{turn.animal} turn done in {turn.record['seconds']} s: {json.dumps(turn.record)}")
        try:
            with open(self.bridge.transcript, "a", encoding="utf-8") as f:
                f.write(json.dumps(turn.record) + "\n")
        except OSError:
            pass
        self.bridge.send({"type": "done", "id": turn.id})

    def _hook(self, animal: str, agent) -> None:
        def current():
            with self.lock:
                t = self.active.get(animal)
            return t if t is not None and not t.cancelled and not t.done_sent else None

        def on_tool(call_id, name, args):
            turn = current()
            if turn is None:
                return
            turn.record.update(tool=name, args=args, tool_at=round(time.time() - turn.started, 2))
            with self.lock:
                self.calls[call_id] = (agent, turn)
            log(f"{animal}: {name} {args} (call {call_id})")
            self.bridge.send({"type": "tool", "id": turn.id, "call": call_id, "name": name, "args": args or "{}"})

        def on_text(node, text, is_delta, is_final):
            turn = current()
            if turn is None:
                return
            t = clean(text)
            if is_delta:
                turn.record["line"] = turn.record.get("line", "") + t
            elif t:
                turn.record["line"] = t
            if t:
                self.bridge.send({"type": "text", "id": turn.id, "text": t, "delta": bool(is_delta)})

        def on_done(status, debug, tokens):
            with self.lock:
                if self.pending_cancels.get(animal, 0) > 0:
                    self.pending_cancels[animal] -= 1
                    return   # the end of a turn we cancelled, arriving late: not the current one's
                turn = self.active.get(animal)
            if turn is not None:
                self._finish(turn, str(status), clear=True)

        def on_error(err):
            log(f"{animal}: agent error: {err}")
            turn = current()
            if turn is not None:
                self._finish(turn, f"error: {err}")

        agent.set_on_tool_call_with_id(on_tool)
        agent.set_on_answer_text(on_text)
        agent.set_on_turn_complete(on_done)
        agent.set_on_error(on_error)

    def close(self) -> None:
        for agent in self.agents.values():
            try:
                agent.destroy()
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
        self.woken = threading.Event()   # set once Mochi's agent woke (or could not)
        self.arena = Arena(self)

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
        if kind == "animal":
            if self.mind:
                self.arena.submit("ask", msg)
            else:
                self.send({"type": "done", "id": int(msg.get("id", 0))})
        elif kind == "ask" and self.mind and self.mind.agent:
            self.ask_id = int(msg.get("id", 0))
            self.ask_started = time.time()
            words, seen = msg.get("text", ""), msg.get("situation", "")
            self.turn = {"words": words, "situation": seen}
            prompt = f"What Mochi sees: {seen}\nClare whispers: \"{words}\""
            self.mind.agent.send_message_nowait(prompt)
        elif kind == "result" and self.mind and self.arena.result(str(msg.get("call", "")), msg.get("text", "")):
            pass   # an arena animal's call
        elif kind == "result" and self.mind and self.mind.agent:
            from tryll_client.agent import ToolResult
            self.turn["result"] = msg.get("text", "")
            self.mind.agent.resume_nowait(tool_results=[ToolResult(msg.get("call", ""), msg.get("text", ""))])
        elif kind == "cancel" and self.mind and self.mind.agent:
            self.arena.submit("cancel", msg)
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
            finally:
                bridge.woken.set()
        threading.Thread(target=wake, daemon=True).start()
    try:
        rc = bridge.pump()
    finally:
        if mind:
            bridge.arena.close()
            mind.close()
    return rc


if __name__ == "__main__":
    sys.exit(main())
