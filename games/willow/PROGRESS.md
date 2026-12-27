# Willow: progress

## How it is made

- **The ROM set**: `willow` (CPS-1, World). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( willow )`), and so are the board's facts: its
  68000 at 10 MHz, a CPS-B-03, the graphics PAL's ranges, the DIP switches. The second scroll screen's tiles are in eight byte-wide chips
  of their own. Capcom's sound driver is translated, not rewritten.
- **The other sets**: `willowu` and `willowuo` (USA) and `willowj` (Japan) are other programs. They are not taken.
- **In the toolkit**: nothing was changed for it.

## What is known of the game (src/willow.h has the names)

`A5 = FF8000`. Its tasks are 16 records of 32 bytes from `FF0000`: 0080D0 the show, 0090E8 who starts, 0092D2 a game, 0078F0 the words said,
045A8C the test menu.

- **The show** (008110) is a list of steps with fades between them: a round of five parts (008266: the story, the two heroes, the title, a
  demonstration, the dragon) and the ranking. The demonstrations are of stages 1 and 2, turn about. Attract mode passes what is not wanted.
- **A game** goes by the words at `FF8000`, `8004` and `8008` (0093C0 and the tables after it): the map and the stage's name, the stage played,
  won, a life lost. The stage is at `FF8344`, and the last one's room at `FF8374`: 02D8AA has where each of its doors leads.
- **The hero** is at `FF9846`: `+02`/`+03` what he does, `+06`/`+0A` place (up is more), `+14` the frame shown, `+20` who he is (0 Willow, 8
  Madmartigan: the stage says, and in stage 5 the player), `+31` how long the button has been held. What he has is from `FF8342`: lives,
  score (`834A`), vitality (`8362`, the most `8363`), the sword's and the magic's strength (`8366`, `8367`), gold (`8368`). The second
  player's is kept beside it (`82C2`) and changes places with it as the turn does (009714).
- **Everything else** is in lists of records, one for each kind; each turn puts what is seen in a list for the hit tests and the drawing, which
  empties them (03B5C6). `+20`/`+21` say what a thing is.
- **The camera** (042602, and 042F48 for what is far) goes where the hero does, between limits the stage has (`838C` to `8392`). In stage 2 the
  wagon's ride has it go by itself: its place is then in `8398`. In the viewers only what comes into the picture is drawn, with the camera
  where the viewer has it. The stage viewer's ways through the stages are where the camera went in the ladder movie.
- **The hit tests** (039A52): two boxes, each a reach and a size, by a number in the frame shown: 03B1C2 the hero's, 03AE62 where an enemy can
  be hit, 03AC4A what harms, 03B07A the large ones' (both), 03B0D2 the shots'. A blow has its own in its record.
- **Animations** (001F4C): steps one after another: how many tiles, the look, the layout (03B9B2), a box number, the time, the tiles.
- **Colours**: the objects' first 16 sets are always 0E5080's; the other 16 are each stage's, from 0E5480.
- **Sound**: requests go through 007818 into a ring at `FF8172`. The table is at 0E70 of the sound ROM, low byte first; all of it is music.

## What the port adds

Straight to the title, start at a stage, the cheats, the Board page, the music's names, the ranking kept, and the toolkit's `beat/`: score
attack, attract mode, the stage viewer (with the last castle's rooms), the model viewer, the hit boxes.

The game names few of those the heroes meet: most of the model viewer's names are descriptions.

## Checks

On Windows, with `movies/ladder.txt` (one player through all six stages to the ending, the name and on into the show: 84,200 frames, with
the cheats) and `movies/versus.txt` (two players in turn without them: 12,500 frames):

- `make check` (its script) over the ladder and 12,000 frames of the other: the translated code does what the interpreter does, frame by
  frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 226 million blocks of the 68000's code and 156 million of the Z80's, each beside the
  interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over the whole of both movies: every line of the native picture that is compared is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- The ranking kept: a second session shows the first one's score, in its place.
- Every stage in the stage viewer and started at, every part of the show by itself, and every model looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
