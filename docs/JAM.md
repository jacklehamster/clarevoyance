# Tryll AI Companion Jam — submission notes

Jam: https://itch.io/jam/tryll-engine (deadline 15 Dec 2026, 13:00 UTC).

## Title

**Zodiac**

## Short description (itch.io "short description")

Twelve doors, twelve zodiac beasts that think, taunt and fight live through Tryll Engine. See their attacks before they land.

## Page text

Clare sees a moment into the future: pale ghosts ("shims") show where each attack *will* land.

She steps into a hall of **twelve doors**. Behind each one waits one of the twelve animals of
the Chinese zodiac — **Rat, Ox, Tiger, Rabbit, Dragon, Snake, Horse, Goat, Monkey, Rooster,
Dog, Pig**. Every room is open from the start: choose your order, but you must clear all
twelve. Each animal has its own attacks and a signature power; beat it and that power is yours.
Then the last door opens on **King Dev** — a human with no magic at all, who fakes attacks.
Some of his ghosts lie.

- One attack key: up close Clare kicks and slashes; from afar she throws a fireball (ten times
  weaker — safe, but slow).
- Read the shims, step out of the attack, strike back.
- Fall, and only the current room restarts.

**The animals think while they fight (Tryll Engine).** Nothing ever pauses: the animals move,
attack and talk at the same time as you play. Each animal's mind is a Tryll Engine graph,
running on your machine (no cloud, no key):

1. a **ToolCall** node reads the fight (Clare's health and distance, the animal's own health,
   the powers Clare has already won) and picks the animal's next move as a tool call —
   `attack`, `power`, `close_in`, `keep_away` or `feint`;
2. the **game** carries the move out inside its deterministic simulation and returns the result;
3. a **Generate** node voices a short taunt in the animal's character, shown in its bubble.

The game is C++/OpenGL; the bridge is a small Python program using Tryll's official client
(`tryll_client`), started by `Play Zodiac.exe`. On first start it asks you before installing
the Tryll server (and accepting its licence) and before downloading the model. Say no and the
game still runs — the animals then follow scripted patterns and grammar-generated lines (that's
also what the browser version at https://clare.dobuki.net does).

**Transparency.** The engine, the world, the generated art, sound and music, and the foresight
combat existed before the jam (from the Clarevoyance project). **The Zodiac game — the hub,
the twelve animals, their attacks and powers, King Dev's fight — and the Tryll integration
were made during the jam.**

Made with Tryll Engine.

## Controls

WASD/arrows move · Q/E turn the camera · J (or K) attack — melee up close, fireball from afar ·
Space/Enter interact · V change view · M mute · Esc quit.

## Requirements

Windows 10/11 x64. The animals' model: ~2–3 GB download once; runs on CPU (Vulkan GPU if
present). Without it (or in the browser) the animals use scripted patterns.

## The three questions

**What does your companion / do your characters do?**
The twelve zodiac animals are AI-driven opponents. During the fight, a Tryll Engine agent
looks at the situation and chooses each animal's next move — attack, use its signature power,
close in, keep away, or feint — and the game executes it at once; then the agent voices a
short taunt in character. The animals act and speak simultaneously, so the fight never stops
for the AI. Each animal behaves differently because its agent has its own personality and
move set, and beating it hands its power to Clare.

**Which Tryll Engine features did you use?**
Tryll Client Dev mode via the Python client (`run_and_connect`, managed server install with
licence consent, model catalog + download); a graph with a **ToolCall** node
(`CallOrAnswer`, `AwaitResult`, the five moves as tools) whose result is produced by the game
and fed back with `resume` (`ToolResult`), followed by a **Generate** node with streamed
answer text; per-turn situation in the user message with a stateless agent for prefix caching.

**Was this your first time using Tryll Engine?**
Yes.
