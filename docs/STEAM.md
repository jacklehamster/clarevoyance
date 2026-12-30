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

Steam Cloud (Auto-Cloud, no code): the files `chapter resume edition memory mark photo keys layout french` of that folder.
Never `journal` (it stays on the player's machine) nor `screen` (each screen has its own).

## What nobody may read on the page

The modern world is a surprise: no text speaks of it; two or three pictures of it, ambiguous, at most. Nor who the killer of
the dream is, nor what the King did.

## Short description

EN: She sees one second ahead. So does the King. An action adventure in an embroidered world, sewn stitch by stitch: read the ghosts of blows to come, leap, strike, and cross a kingdom where nothing happens as foreseen.

FR : Elle voit une seconde en avance. Le Roi aussi. Un jeu d'action et d'aventure dans un monde brodé, cousu point par point : lis le fantôme des coups à venir, bondis, frappe, et traverse un royaume où rien ne se passe comme prévu.

