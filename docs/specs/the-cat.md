# The secret of the cat (asked for on 31 December 2026)

A secret, part of the free demo too, and a first look at Clarevoyance 2.

## The user's words
> I want one more secret, but one that is part of the demo. [...] is it possible to have a version of Clare that fights all by herself, without ghosts, and we control a cat at her side who helps her? Also, from time to time the enemy realises that the cat is casting spells and attacks it, but if one stays discreet and really gives the impression that Clare is defending herself, one avoids that. In this mode we have 9 lives, that is all. We never win any back; if we lose we have our own special game over. If we win, we have a special ending. And as the cat, we skip White City entirely, and we have the way out as if they had taken the green thread. But the cat does not know at all what happened in there. If you like, the cat has to solve a puzzle to free them.
>
> This mode is only unlocked if, in the fight with Darius, one never attacks the cat. And in that case, I don't know, another way through is needed. I have an idea, a bit vicious. After a while, the cat's attacks no longer aim at us. We are hurt only if we move, but we do not move. The attacks of Darius miss us. The rains of fire do not touch us any more. We stay still. Then Darius stops, exhausted. The cat comes to talk to us.
>
> He follows us for the REST OF THE GAME in full mode. If one finishes with him, be it in the demo or in the full game, one can start again playing the cat from the beginning.

> Note: to unlock it, the player really has to stay still, without moving, while the attacks go on raging around without touching her. If the player moves at that moment, it resets the timer, and the attacks begin to reach her again. If the cat is wounded at any moment, even by a bomb, all of it is cancelled.

> One of the attacks is the red line. It starts, does 170 degrees (it is a diagonal), and stops just before it touches her.

> And in the story, Clare has understood that the cat is the sorcerer, but did not have the heart to hurt him.

> We add no UI to choose the cat. There is just a new way out during the tutorial, one sees the cat there, and there is a way of choosing that he comes with us (perhaps one goes through a door, or takes an object, something like that).

> When she is about to attack Darius, she is pushed back and falls, always in the direction opposite to the cat. It is also a hint that the cat has this power. When we control the cat, it is our "bomb" power.

> When we control him, the cat can leap like Clare, and the basic attack is fire, but it does not come out of the cat. It comes out of the sky.

## Two parts
**A. The peace (chapter 3).** Never a cut on the cat; after a while everything misses whoever stands still, and hurts whoever moves; Darius ends out of breath; Mochi comes and talks. Nothing on the screen may tell it (no hint, no text): it is a secret. The usual way through the fight stays exactly as it is. From then on Mochi walks beside Clare for the rest of the game (`beside`), and finishing (demo: end of chapter 4; full: credits) unlocks B.
**B. The game of the cat.** Clare is played by the robot of the tests (it reads, and it finishes the game): no ghosts on the screen. The player is Mochi: he walks, and the three keys are three small spells that must look like Clare's own doing. The enemy grows suspicious when a spell has no excuse (Clare too far, or not fighting), and then strikes at the cat. Nine lives for the whole game, never one back. A game over of his own, an ending of his own. No White City: a puzzle, and they come out of the machine; he does not know what happened in there.

## Constraints
No new key. Mochi never raises his paws; he sits upright and his eyes twinkle when he casts. He only speaks to people who matter. Deterministic. The demo has chapters 0 to 4 only (`scripts/make_demo.py`).

## What exists (31 December 2026)
Part A, whole. Part B, chapters 0 to 4. See the two paragraphs of CLAUDE.md, `catpeace.cpp`, `cat.cpp`, `catspell.cpp`, `catgame.cpp`; `make test-cat-solstice`.
Decided on the way: a life goes when somebody strikes the cat AND when Clare falls (or one could let her die for nothing); Clare alone sees 30 % of the blows that she could leap over, so that she needs him; she waits for him when he is far behind, for eight seconds.

## The later chapters, as the cat (a plan, nothing is built)
Until then his game ends at the nest. To go on, `catend` becomes a scene in the middle: he stays, she calls, he goes with her; `catends` moves to the last chapter.
- **5, Hiri.** He SEES the two servants: they are drawn for him alone, all through the duel. Clare strikes at the air; he throws down the one who is about to hit her. It is the chapter where being the cat changes everything.
- **6, the garden, the bear.** The flowers turn their heads to him too. The bear is not fought: he sits on the paw of the head that is awake and purrs (the push, softly, in time with the breath), until both sleep. The tombs: he walks through the small holes and lights the doors from inside.
- **7, the lake.** Desiris looks at HIM from the first moment. She is the only one who knows what he is, and she says nothing. Her flakes freeze Clare: his fire melts them.
- **8, no White City.** Dr. Mad takes both of them; the cat stays alone in front of a machine that hums. The puzzle: two glass beds, and the green thread that goes from one to the other through the machine, broken in four places. He walks inside (low camera, between the wheels). Each piece is put back by one of his three spells: a wheel to push, a lamp to light with the fire, a gap to leap over while it turns. After each one, a sound comes out of the glass, and he does not know what it is: a street, a piano, the sea, two people laughing. At the fourth the lid opens, and they come out holding hands. They look at each other. He never learns what happened in there, and he does not ask. Then the fight with the machine on six legs, as it is.
- **9, the bridge.** The giants do not see something so small. He walks in front, and Clare moves when they look at him.
- **10, Amblico.** The false ones have no shadow and no smell: the cat only sees one of him. He must show Clare which, without anybody noticing (the fire falls on the true one).
- **11, the Seamstress.** She counts everything, him too: she is the only one who is never deceived. His spells never have an excuse there, so he is hunted all along: a duel of leaps.
- **12, the King.** He understands how Clare thinks, and he has never thought of the cat. The last blow falls because of a small push at the right moment; the King sees him, just then, and laughs.
- **13, north or home.** On the path to her door, the present of her father: this time he is the one who lights it. His own last picture: Clare asleep, he sits at the window, and his eyes twinkle.

## He looks on, and he can be talked to (2027-01-01)

`src/solstice/catsees.cpp`. For whoever has him at her side (`catgoes`):

- In a duel he sits near the edge, never between the viewer and the fight, and moves only if somebody comes too near. Nobody can touch him.
- He says what he has NOTICED, never what to do: after a defeat (one in two; the usual advice comes the other times), or once in a fight when nobody has touched the great one for 17 seconds and nothing is about to fall. The world waits meanwhile. The words are in `story.txt`, `catsees TEXT`, just after `boss`.
- Against Hiri he does not look at her: his eyes follow her two servants.
- He is in the scenes too, except in the modern world, in the lab, when Clare is nine, and at the Haberdasher's.
- On the road, stop in front of him and press {strike}: `catchat TEXT`, a word about the place, each said once; then he only purrs (`SFX_PURR`). In chapter 4 everybody can, since everybody brings him home.
- `make test-beside-solstice`
