# Tryll AI Companion Jam — submission notes

Jam: https://itch.io/jam/tryll-engine (deadline 15 Dec 2026, 13:00 UTC).

## Title

**Clarevoyance — with Mochi, the cat wizard**

## Short description (itch.io "short description")

Whisper to a cat wizard in your own words. His spells are the game's tools; a Tryll Engine agent decides which one to cast and tells you what happened.

## Page text

Clare sees a moment into the future: pale ghosts ("shims") show where each creature *will*
be. Mochi — a small smoke-grey cat who is secretly a very old wizard — walks at her heel.

Press **T** and whisper to him, in your own words. Time stands still while you type.

- "Freeze them all!" — frost dazes every creature around; your strikes do double damage.
- "Distract them" — Mochi runs out and the creatures chase *him* (and reel after lunging at him).
- "Let me see their attacks" — he lends you his sight: your foresight jumps to its highest tier for 10 s.
- "Where's the nearest shard?" — he runs ahead, leaving glowing paw prints.
- "Grab the coins", "I'm hurt", "What's around us?" — fetch, heal, scout.

His magic is three stars (one comes back every 7 seconds), so *when* you ask matters.
Ask for what he can't do and he tells you why, in character.

**How Mochi works (Tryll Engine).** Mochi's mind is a Tryll Engine graph, running on your
machine (no cloud, no key):

1. a **ToolCall** node (`CallOrAnswer`, `AwaitResult`) reads what Mochi sees (Clare's hearts,
   the creatures around with distance and state, his stars, the place) and what you whispered,
   and calls one of seven tools — `foresee`, `freeze(which)`, `lure`, `guide(place)`, `fetch`,
   `heal`, `scout` — or simply answers if you're only talking;
2. the **game** carries the spell out inside its deterministic simulation and returns the
   result ("ok: froze 3 creatures…", "failed: not enough magic…");
3. a **Generate** node turns that result into Mochi's one-line reply, streamed into his bubble.

The game is C++/OpenGL; Mochi's bridge is a small Python program using Tryll's official
client (`tryll_client`), started by `Play Clarevoyance.exe`. On first start it asks you before
installing the Tryll server (and accepting its licence) and before downloading the model.
Say no and the game still runs — Mochi then understands simple keywords only (that's also
what the browser version at https://clare.dobuki.net does).

**Transparency.** Clarevoyance (the world, the generated art, sound and music, the
foresight combat) existed before the jam. **Mochi — the companion, his spells, his sprite and
the Tryll integration — was made during the jam.**

Made with Tryll Engine.

## Controls

WASD/arrows walk · Q/E turn the camera · Space/Enter talk · J strike · V change view ·
**T whisper to Mochi** · M mute · Esc quit.

## Requirements

Windows 10/11 x64. Mochi's model: ~2–3 GB download once; runs on CPU (Vulkan GPU if present).

## The three questions

**What does your companion do?**
Mochi is a cat wizard who follows Clare and casts spells when she whispers to him in plain
words: he freezes creatures, lures them away, lends her his foresight, guides her with glowing
paw prints, fetches loot, heals and scouts. He decides *which* spell fits what you said and
what he sees, spends his limited magic, and tells you in character what happened — or why
he can't. In a fight, he changes how you play: you stop button-mashing and start asking for
the right help at the right moment.

**Which Tryll Engine features did you use?**
Tryll Client Dev mode via the Python client (`run_and_connect`, managed server install with
licence consent, model catalog + download); a graph with a **ToolCall** node
(`CallOrAnswer`, `AwaitResult`, seven tools with parameters) whose result is produced by the
game and fed back with `resume` (`ToolResult`), followed by a **Generate** node with streamed
answer text; per-turn situation in the user message with a stateless agent for prefix caching.

**Was this your first time using Tryll Engine?**
Yes.
