# Clarevoyance: Solstice on Steam

App **6027620**. What the store page says and shows, how the versions one installs are made, and what is left.
Everything the page holds is kept here: `docs/steam/` (pictures), and the texts below. Do not write there what is confidential
in Steamworks.

## The builds

`.github/workflows/solstice-desktop.yml` ("Solstice for Windows and Mac") makes both, starts them and lets the bot play a
chapter. It runs when `packaging/solstice` changes, or by hand:

```bash
gh workflow run solstice-desktop.yml
```

| | Windows | Mac |
|---|---|---|
| file | `Solstice-windows.zip` | `Solstice-mac.zip` |
| what starts | `Solstice.exe` | `Solstice.app` |
| needs | Windows 10 (1903) 64 bits, OpenGL 3.3 | macOS 11, both kinds of Mac |
| saves | `%APPDATA%\Clarevoyance\Solstice` | `~/Library/Application Support/Clarevoyance/Solstice` |

Nothing else has to be installed. The Steam Deck runs the Windows version. The Mac version is not notarised by Apple
(that takes a paid Apple developer account).

Steam Cloud (Auto-Cloud, no code): the files `chapter resume edition memory mark photo french` of that folder.
Never `journal` (it stays on the player's machine), nor `screen`, `keys`, `layout` (each machine has its own screen and keyboard).

On Steam each system has its own depot: the Windows zip goes in the first one, the Mac zip in the second one. A new version is one
build made of the two; nobody gets it before it is set live.

## What nobody may read on the page

The modern world is a surprise: no text speaks of it; two or three pictures of it, ambiguous, at most. Nor who the killer of
the dream is, nor what the King did.

## Short description (300 signs at most)

EN: Clare sees every blow one second before it falls. Cross an embroidered world, sewn stitch by stitch, to save its King: read the ghosts of what is coming, leap, strike, throw your bombs into the future. Until somebody comes whom she had not seen coming.

FR : Clare voit chaque coup une seconde avant qu'il tombe. Traverse un monde brodé, cousu point par point, pour sauver son Roi : lis le fantôme de ce qui vient, bondis, frappe, lance tes bombes dans le futur. Jusqu'au jour où arrive quelqu'un qu'elle n'avait pas vu venir.

## Long description

### EN

**She sees everything coming. Almost.**

Clare was born with one second more than everybody else. She sees the sword before it falls, the arrow before it leaves. Tonight she has dreamed that the King will be killed, and she sets out, alone, to be there first.

**Fight against the future**
- Every blow shows its ghost one second before it lands. Read it, leap over it, answer.
- The sword strikes now. The bomb goes off one second late: throw it where your enemy *will* be.
- Great duels, each with its own rule: a champion nobody has ever touched, a wizard with a red cape and a small cat, two dolls as tall as towers who want to play, a clockwork seamstress who never changes her mind.
- Arrows, WASD or ZQSD, or a gamepad. Three buttons, no more.

**A world sewn stitch by stitch**
- Roads of cloth, a sky in needle painting, snow in running stitch, a sunset in silk. Every place has the stitches of the one who sewed it.
- Hills that open an eye, giants who walk on thimbles, a whale above the clouds, a scarecrow who lifts his sickle.
- Close-ups in silk thread, for every face you will meet.

**A story**
- Fourteen chapters.
- An ice witch who has not left her lake for a very long time, and who is not going to be nice about it.
- Side roads, riddles, small games, and people who open their door. None of it is needed to finish.

Everything can be read in English and in French, and changed at any time.

### FR

**Elle voit tout venir. Presque tout.**

Clare est née avec une seconde de plus que les autres. Elle voit l'épée avant qu'elle tombe, la flèche avant qu'elle parte. Cette nuit elle a rêvé qu'on tuait le Roi, et elle part, seule, pour arriver la première.

**Bats-toi contre le futur**
- Chaque coup montre son fantôme une seconde avant de tomber. Lis-le, bondis par-dessus, réponds.
- L'épée frappe maintenant. La bombe éclate avec une seconde de retard : lance-la là où l'ennemi *sera*.
- De grands duels, chacun avec sa règle : une championne que personne n'a jamais touchée, un sorcier à cape rouge et son petit chat, deux poupées hautes comme des tours qui veulent jouer, une couturière mécanique qui ne change jamais d'avis.
- Flèches, ZQSD ou WASD, ou manette. Trois boutons, pas plus.

**Un monde cousu point par point**
- Des routes d'étoffe, un ciel en peinture à l'aiguille, de la neige au point avant, un coucher de soleil en soie. Chaque lieu a les points de celui qui l'a cousu.
- Des collines qui ouvrent un œil, des géants qui marchent sur des dés à coudre, une baleine au-dessus des nuages, un épouvantail qui lève sa serpe.
- Des portraits en fil de soie pour chaque visage que tu croiseras.

**Une histoire**
- Quatorze chapitres.
- Une sorcière des glaces qui n'a pas quitté son lac depuis très longtemps, et qui ne compte pas être aimable.
- Des chemins de traverse, des énigmes, de petits jeux, et des gens qui ouvrent leur porte. Rien de tout cela n'est nécessaire pour finir.

Tout se lit en français et en anglais, et se change à tout moment.

## Tags

In this order: Exploration, Difficult, Action-Adventure, Female Protagonist, 2.5D, 3D, Third Person, Surreal, Swordplay, Story Rich, Action, Stylized, Dark Fantasy, Fantasy, Magic, Atmospheric, Mystery, Adventure, Singleplayer

## Controllers and accessibility

Told as it is: everything can be done with an Xbox pad (sound and full screen too: title and pause). PlayStation pads are named and should work, but nobody has tried one: tick them once somebody has.
Accessibility: stereo sound, playable with the keyboard only, timed input without quick time events. Nothing else is true yet (no difficulty setting, no separate volumes, no way to stop the shaking of the camera).

## What Steam asks about AI (to be told as it is)

Pre-generated: This game was made with an AI assistant (Claude), under the direction of its author. The assistant wrote the program and, with the author, the texts and their translation. The drawings, the bodies and the stitches are not made by an image generator: they are drawn by programs that the assistant wrote and that the author directed and corrected. The voices of some secondary characters are synthetic (made beforehand with Piper, an open speech program). The music is composed by the author.

Live-generated: none. Nothing is generated while one plays, and the game never goes online.

## Computers

| | Minimum |
|---|---|
| Windows | Windows 10 (1903) 64 bits; 2 cores at 2 GHz; 4 GB of memory; a graphics card with OpenGL 3.3; 200 MB |
| Mac | macOS 11; Intel or Apple silicon; 4 GB of memory; 200 MB |

## The pictures and the trailer

- `docs/steam/*.png`: `tools/steam` (`big.py`, `spell.py`, `logo.py`, `cap.py`). On the cover ONLY, Clare has no braid, Desiris is darker, and her
  spell is a needle of ice with its thread of light (`COVER=1`): with a braid, pale hair and a snowflake, the user found that they looked a little like Frozen.
- `hero_3840x1240.png` (top of the library page) has no words: Steam lays `library_logo_1280.png` over its lower left corner, so nobody stands there (the user: the title covered somebody). In a small window Steam cuts the sides: only the 1720 x 760 pixels in the middle are always seen, so the three faces are in them. Placement tool: bottom left, a bit more than a quarter of the width.
- Steam wants the title on at least a third of each capsule: `logo.py` sews taller letters for the tall pictures (`logo_v`, `logo_l`).
- `docs/steam/screenshots`: English, and `_french`. First the whale, then the ghosts, the scarecrow with his sickle, the twins.
- `trailer_1920x1080.jpg`: the still of the trailers, the middle of `hero_3840x1240.png` (the one Steam picks by itself is dark, with nobody in it).
- the trailer: `tools/steam/trailer.py` (its films are too big for the repository). The music is the game's own, Knights, in bars that do not repeat (136 to 167, then 200 to 207: the user found bars 176 and after repetitive), and it strikes as the sickle falls. Then silence: the man who is "not from here" says his two lines WHOLE, aloud (the user's idea), Clare answers him with a voice that she has IN THE TRAILER ONLY (the user found it odd that he spoke alone; `clare_<language>.mp3`, `tools/voices/clare.py`), and then the title. Never announce "two endings", here nor on the page: it is no strong point, only two ways at the end (the user). The user loves the silence and the end: keep them.
- the thumbnails of the two trailers: `tools/steam/flag.py FOLDER` (the still, and a small sewn flag in the corner that YouTube leaves free: the user could not tell the two languages apart).
- `demo/`: six pictures of the free demo, for the text of its page on itch.io (its theme hides the column of the screenshots). All of them come from chapters 0 to 4.

### The short films

The user asked for several more, "sans gameplay ça va". Three, of about half a minute each, in two languages (`tools/steam/teaser.py second|door|nope en|fr OUT.mp4`); their scenes are story files of their own (`tools/steam/teasers`, `SOL_STORY=`):
- ONE SECOND (`second.txt`): only her face. She feels it, and one second later it happens; the last time we are not told what.
- THE DOOR (`door.txt`): what follows them in chapter 4 has the voice of her father, and hums Knights with its last note too late. Its voice is read, never heard.
- NOT LIKE THAT (`nope1.txt`, `nope2.txt`, `nope3.txt`): she falls, refuses it, and the same second is played again. `SOL_BOT=4 SOL_LEARN=n`: she stands still until that defeat, then fights well. It stops when the dragon breathes in.

Rules: nothing on the modern world, nor who the King or the killer is, nor "two endings"; no platform and no date; few words. The command `close` shows a portrait as large as the picture; `bigsheet.py` (`F=2`) draws the sheet for it.

They are on YouTube, unlisted, and on the page of the demo (itch.io), English / French: One Second `QbQIcy0grtA` / `8yHR-EyPf5w`, The Door `fBa51HwWbXk` / `-3MsNJnc8Yg`, Not Like That `FxjgFVnqddE` / `7TF7jnjfxww`.

## What only the author can do

The place of the logo (placement tool), the price, the date, the agreements, playing five minutes through Steam (and then: does the save follow from one computer to the other? only after that may the page say "Steam Cloud"), "ready for review", the release. The page must have been visible for two weeks before the game comes out.
