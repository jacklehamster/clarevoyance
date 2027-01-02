# The voices of Solstice

Two kinds, all in `art/solstice/vo_<language>_<hash of the whole line>.mp3` (`clip()` in `lines.py`, `Director::voice` in `voice.cpp`: change both together).

- **Everybody in the White City, and the one who plays on the television**: the first words of a line; the whole line for those who hold a real conversation (`TALKS` in `lines.py`) and for everybody in `life.txt`; made on this computer by Piper: `make voices` (`make_voices.py`).
- **Clarisse, Deborah and the kind man**: their lines WHOLE, recorded on vidIQ with the account of the author (1 January 2027), in French and in English.
  Clarisse and Deborah have files of their own (`_c`, `_d`), since they sometimes say the same words. `make voices` never touches these.

The author chose each of them by ear:

| | French | English |
|---|---|---|
| Clarisse | Victoria | Lily |
| Deborah | Sarah ("un peu moins enfantine" than Adina) | Alice |
| the kind man | Guillaume | Daniel |

How they are directed: `DIRECTING.md`. What was asked for, line after line: `script.txt`.

**A line that is changed is silent** until it is recorded again (the tests print `MUTE who words`). Recording costs credits: ask the author first. Then, in the dialogue
mode, send a few lines at once (at most 100), write a `TAKE.json` with the starts that come back, and `python3 tools/voices/recorded.py TAKE.json TAKE.mp3`.
