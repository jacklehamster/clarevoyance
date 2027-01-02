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

EN: Clare sees every blow one second before it falls. Cross an embroidered world, sewn stitch by stitch, to save its King: read the ghosts of what is coming, leap, strike, throw your bombs into the future. Until an ice witch stands in her way, and somebody whom she had not seen coming.

FR : Clare voit chaque coup une seconde avant qu'il tombe. Traverse un monde brodé, cousu point par point, pour sauver son Roi : lis le fantôme de ce qui vient, bondis, frappe, lance tes bombes dans le futur. Jusqu'à la sorcière des glaces, et à quelqu'un qu'elle n'avait pas vu venir.

## Long description

### EN

**She sees everything coming. Almost.**

Clare is clairvoyant: she was born with one second more than everybody else. She sees the sword before it falls, the arrow before it leaves. Tonight she has dreamed that the King will be killed, and she sets out, alone, to be there first.

**Fight against the future**
- Every blow shows its ghost one second before it lands. Read it, leap over it, answer.
- The sword strikes now. The bomb goes off one second late: throw it where your enemy *will* be.
- Great duels, each with its own rule: a champion nobody has ever touched, a wizard with a red cape and a small cat, two dolls as tall as towers who want to play, a clockwork seamstress who never changes her mind.
- Arrows, WASD or ZQSD, or a gamepad. Three buttons, no more.

**An ice witch**
- Desiris Winter has not left her frozen lake for a very long time, and she is not going to be nice about it.
- She opens her hand, a snowflake turns above it, and everything in sight freezes: you too.
- The hardest duel of the game is hers, and it is only the beginning of the two of you.

**A world sewn stitch by stitch**
- Roads of cloth, a sky in needle painting, snow in running stitch, a sunset in silk. Every place has the stitches of the one who sewed it.
- Hills that open an eye, giants who walk on thimbles, a whale above the clouds, a scarecrow who lifts his sickle.
- Close-ups in silk thread, for every face you will meet.

**A story**
- Fourteen chapters.
- Side roads, riddles, small games, and people who open their door. None of it is needed to finish.

Everything can be read in English and in French, and changed at any time.

### FR

**Elle voit tout venir. Presque tout.**

Clare est clairvoyante : elle est née avec une seconde de plus que les autres. Elle voit l'épée avant qu'elle tombe, la flèche avant qu'elle parte. Cette nuit elle a rêvé qu'on tuait le Roi, et elle part, seule, pour arriver la première.

**Bats-toi contre le futur**
- Chaque coup montre son fantôme une seconde avant de tomber. Lis-le, bondis par-dessus, réponds.
- L'épée frappe maintenant. La bombe éclate avec une seconde de retard : lance-la là où l'ennemi *sera*.
- De grands duels, chacun avec sa règle : une championne que personne n'a jamais touchée, un sorcier à cape rouge et son petit chat, deux poupées hautes comme des tours qui veulent jouer, une couturière mécanique qui ne change jamais d'avis.
- Flèches, ZQSD ou WASD, ou manette. Trois boutons, pas plus.

**Une sorcière des glaces**
- Desiris Winter n'a pas quitté son lac gelé depuis très longtemps, et elle ne compte pas être aimable.
- Elle ouvre la main, un flocon tourne au-dessus, et tout ce qu'elle voit gèle : toi aussi.
- Le duel le plus dur du jeu est le sien, et ce n'est que le début de votre histoire à toutes les deux.

**Un monde cousu point par point**
- Des routes d'étoffe, un ciel en peinture à l'aiguille, de la neige au point avant, un coucher de soleil en soie. Chaque lieu a les points de celui qui l'a cousu.
- Des collines qui ouvrent un œil, des géants qui marchent sur des dés à coudre, une baleine au-dessus des nuages, un épouvantail qui lève sa serpe.
- Des portraits en fil de soie pour chaque visage que tu croiseras.

**Une histoire**
- Quatorze chapitres.
- Des chemins de traverse, des énigmes, de petits jeux, et des gens qui ouvrent leur porte. Rien de tout cela n'est nécessaire pour finir.

Tout se lit en français et en anglais, et se change à tout moment.

## Tags

In this order: Exploration, Difficult, Action-Adventure, Female Protagonist, 2.5D, 3D, Third Person, Surreal, Swordplay, Story Rich, Action, Stylized, Dark Fantasy, Fantasy, Magic, Atmospheric, Mystery, Adventure, Singleplayer

## Controllers and accessibility

Told as it is: everything can be done with an Xbox pad (sound and full screen too: title and pause). PlayStation pads are named and should work, but nobody has tried one: tick them once somebody has.
Accessibility: stereo sound, playable with the keyboard only, timed input without quick time events. Nothing else is true yet (no difficulty setting, no separate volumes, no way to stop the shaking of the camera).

## What Steam asks about AI (to be told as it is)

Pre-generated: This game was made with an AI assistant (Claude), under the direction of its author. The assistant wrote the program and, with the author, the texts and their translation. The drawings, the bodies and the stitches are not made by an image generator: they are drawn by programs that the assistant wrote and that the author directed and corrected. The voices are synthetic and were made beforehand: three characters with vidIQ, the secondary ones with Piper, an open speech program. The music is composed by the author.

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
- the trailer: `tools/steam/trailer.py` (its films are too big for the repository). The music is the game's own, Knights, in bars that do not repeat (136 to 167, then 200 to 207: the user found bars 176 and after repetitive), and it strikes as the sickle falls. Then silence: the man who is "not from here" says his two lines WHOLE, aloud (the user's idea), Clare answers him with a voice that she has IN THE TRAILER ONLY (the user found it odd that he spoke alone; `clare_<language>.mp3`, `tools/voices/clare.py`), and then the title. Never announce "two endings", here nor on the page: it is no strong point, only two ways at the end (the user). The user loves the silence and the end: keep them. Among the landscapes, just before the whale, one shot of a second and a half shows the square of the white city, from far (`teasers/sq_wide.txt`; the user's idea): never longer, never twice, nobody of the story in it, and no word about it.
- the thumbnails of the two trailers: `tools/steam/flag.py FOLDER` (the still, and a small sewn flag in the corner that YouTube leaves free: the user could not tell the two languages apart).
- `demo/`: six pictures of the free demo, for the text of its page on itch.io (its theme hides the column of the screenshots). All of them come from chapters 0 to 4.

### The short films

The user asked for several more, "sans gameplay ça va". The first two (ONE SECOND, her face only; THE DOOR, the voice in chapter 4) told a story with WORDS, and the user did not understand them: "montrer de l'histoire avec des actions c'est mieux... si c'est mystérieux et je comprends rien, ça va, du moment que ça montre quelque chose de beau. Si c'est mystérieux et c'est du texte à lire, c'est meh". They are withdrawn from the page (`second.txt`, `door.txt`, `teaser.py second|door`: kept, not used). So: NOTHING TO READ but the title. One file for both languages.
- THE WAY (`teaser.py way`; its scenes are cut out of `story.txt` by `walk.py`): she runs north, always at the same place in the picture, seen by the same camera, and every two bars of Knights the whole world is another one: seventeen places. Bars 100 to 143, which no trailer uses.
- THE DOLLS (`teaser.py dolls`, `silent.py dolls`): the bridge, their hands, their giggles, the doll of Clare and its needle; then the lamps go out, and one only hears them. It does not show that they are small.
- THE WHALE (`teaser.py whale`, `silent.py whale`): the bench, the cat that is stroked, and the whale. She comes sooner than in the game.
- THE RHYMES (`teaser.py rhymes`, its shots: `rhymes.py`; the user asked for it: "un teaser séparé, avec la musique de Deborah. On prend plein de shots du jeu, mais le plus possible de white city, sans révélation"): a picture of the embroidered world, then the same idea in the town (the whale and her skeleton, the wheel of fire and the big wheel, the linen, the birds, the Tall Ones and the dinosaurs, the two cats, the fair and the market, the bridge and the pier), then the town alone. No television with the game, no crack at the end of the road, no name and no word. THE TWO OF THEM ARE SEEN AT THE END, and only there (the user: "j'aurais aimé voir Desiris dedans, vers la fin", then "on peut montrer both Desiris et Deborah. Tu peux créer des nouvelles images pas dans le jeu"): Desiris alone under the aurora, from behind as Clare is in the first picture; (with PLAYS=1, and only once the game is out: Deborah at her piano, in her chair; the user found that it told too much); the flake bursts where the piano begins again after a silence; her face, eyes shut, melts into the other one, at the same place to the line, who opens hers in front of the sea (`daylight.py`, a picture made for this film, from her portrait drawn large by `big.py`); then only the sea is left. Her piano, and the town's own noises very far under it. The cuts are where she really plays (`BARS`): her piano is not regular. The camera slides by the command `glide`, which only the films use. It is the ONE film where the white city may be long.
- THIS WINTER (`teaser.py winter en`, its shots: `winter.py`, her face: `nightface.py`; the line is the user's: "This Winter is one you may not survive"): "This Winter" alone over the still wood (birds and a stag held as they were, an empty bench, and somebody standing far away on the ice), so that everybody reads the season. Black, a heart; her portrait of the dialogues, drawn large, opens its eyes, and the music breaks out. The duel is filmed from near the ground (`SOL_LOW=1`), one cut for each bar; the flake, its light; then everything is silent: Clare is held, she WALKS up to her, and the slap. Then the whole line, and Winter has the colour of ice: it is her NAME. English only, for in French the season is not a name. The user wanted more snow, her later, and another tune: Clare now walks through the wood for 26 seconds, and it is "Drama Queen", a music box over the snow, which breaks out when she opens her eyes (`TUNE=drama`; they preferred it to "Sewer Garden", `TUNE=castle`). `build/steam/winter_en.mp4`, 58 seconds. PUBLIC since 2027-01-02, at the user's request: https://youtu.be/8EFZtp2iUwo Record the sound of the shots with `music none`, or the tune of the game goes on under the silence.
- NOT LIKE THAT (`teaser.py nope en|fr`, `teasers/nope1.txt` to `nope3.txt`): she falls, refuses it, and the same second is played again. In two languages, because of her one sentence. It stops when the dragon breathes in.

WHOEVER PLAYS IN A FILM MUST PLAY WELL (the user, who saw at once that Clare stood still so as to lose: "faut donner l'impression que tu joues au jeu, assez bien, et reproduire le scénario voulu... t'es un directeur, t'as tes robots acteurs"). So robots are CAST: `cast.py` makes many of them play the same scene as well as they can, each with other luck and one life only (`SOL_LIVES=1`), and the best defeats are kept; after it the same robot plays perfectly (`SOL_LEARN=1`). On the lava (`Director::rash`) the mistake is a player's: she leaps well, but on a stone that is going down. `SOL_CLEAN=1` hides hearts, keys and arches.

Rules: nothing on the modern world, nor who the King or the killer is, nor "two endings"; no platform and no date.

They are on YouTube and on the page of the demo (itch.io): Not Like That https://youtu.be/n0VF-uJ6lMY (French: https://youtu.be/1vrXfr3UR3E), The Dolls https://youtu.be/ritLvJUt-JQ, The Way https://youtu.be/NVHZSdaWAxo, The Whale https://youtu.be/_Xkh1BNFIn4. The first ones (One Second, The Door, the older Not Like That) are no longer on the page; they are still on YouTube, unlisted. THE RHYMES is public, at the word of the user: https://youtu.be/YekLmelwyfk (the first version, without Desiris, 6oLJzIw4GJM, is private; the one with the piano, PLAYS=1, waits for the release; not on the page of the demo).

## Achievements

25, in `docs/steam/feats` (made by `make feats`), entered on Steamworks and PUBLISHED on 31 December 2026 (Steam, asked through the library, gives back the same 25 names as `feats.h`) (Achievements, Bulk Import/Export: the two .csv, then the `_ACHIEVED.png`; Steam makes the grey ones). Wait for "Changes were saved" before leaving the page. In each new build:
1. The library of Valve (Steamworks SDK 1.65, `redistributable_bin`): `steam_api64.dll` beside `Solstice.exe`, `libsteam_api.dylib` in `Solstice.app/Contents/Frameworks` (make that folder first: the zip does not have it), then `codesign --force --deep --sign -` again. Never in this repository, which is public. The zips that the workflow makes do NOT have it: add it each time, before the upload.
2. Still to do: one achievement earned for real through Steam (EVE comes at the end of chapter 0), and only then the box "Steam Achievements" of the store page, once its review is over. After any change of the list: "Publish" of the application settings, or the build cannot be sent to review.
3. Play through Steam: the first one comes at the end of chapter 0.

## What only the author can do

The place of the logo (placement tool), the price, the date, the agreements, playing five minutes through Steam (and then: does the save follow from one computer to the other? only after that may the page say "Steam Cloud"), "ready for review", the release. The page must have been visible for two weeks before the game comes out.

## The calendar (the user said yes to 9 February 2027; it is entered on Steam)

State on 1 January 2027: the store page is in the queue of the review since 31 December (3 to 5 business days); build 27846452 (commit 02c2c68, with the achievements and the television of the hifi shop; Windows and Mac) is the one of the default branch since that day; the request for its review is filled in, not sent: two declarations are for the author (the name is final; the game was tried through Steam on another PC). The price is set (6.99).
The review of the build takes up to 14 business days; a newer build may be uploaded meanwhile, and afterwards.

1. Now: the place of the logo, the planned date, then the store page goes to review. "Coming soon" for about four weeks: that is when people put it on their wishlist.
2. Meanwhile: five minutes played through Steam, the price, then the build goes to review (the slowest step: start it early).
3. Release on Tuesday, February 9, 2027, with a small discount. Not after February 16: a game must be 30 days old for the Spring Sale (March 18 to 25).
4. Witch Fest, April 22 to 26, 2027: games that are already out are welcome. The page must make it plain that there is a witch in it: hence Desiris in both descriptions. Clarevoyance 2 can be there beside it.
5. A demo on Steam is an app of its own (free): it can be added to the same page.
