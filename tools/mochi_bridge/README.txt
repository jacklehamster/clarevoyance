ZODIAC  -  twelve trials, twelve beasts (made with Tryll Engine)
=================================================================

Start:  double-click  "Play Zodiac.exe"

The first time, a console window asks two questions:
  1. Install the Tryll Engine server (~30 MB) and accept its licence?
     (the Tryll licence includes telemetry; the console shows where to read it)
  2. Download the animals' small language model (~2 GB, once)?
Then the game opens. The animals wake up while you play (loading the model
takes a little while; until then they follow scripted patterns).

Everything runs on your computer. No account, no cloud, no API key.
Say no to either question (or start clarevoyance-game.exe directly) and the
game still plays: the animals then use scripted patterns and lines.

HOW TO PLAY
  W A S D / arrows   move            Q / E   turn the camera 90 degrees
  J / K              attack: melee up close, fireball from afar (10x weaker)
  Space / Enter      interact        V       top-down <-> behind-the-shoulder
  M                  mute            Esc     quit

Clare enters a hall of twelve doors. Behind each waits one of the twelve
zodiac animals: Rat, Ox, Tiger, Rabbit, Dragon, Snake, Horse, Goat, Monkey,
Rooster, Dog, Pig. Every room is open: choose your order, clear all twelve.
Each animal has its own attacks and a signature power - beat it and the power
is yours. Then a thirteenth door opens, on the one the zodiac forgot... and
some of its foresight ghosts lie.

Clare sees a moment into the future: the pale ghosts ("shims") show where each
attack WILL land. Step out of its path, then strike back. If you fall, only
the current room restarts.

THE ANIMALS
Each animal's mind is a Tryll Engine agent: a ToolCall node picks its next
move (attack, power, close_in, keep_away, feint), the game carries it out at
once, and a Generate node voices a short taunt. Nothing pauses: they fight
and talk at the same time.

Made with Tryll Engine  -  https://tryllengine.com
Game: code, art (generated), sound (synthesised) by the Clarevoyance project.
