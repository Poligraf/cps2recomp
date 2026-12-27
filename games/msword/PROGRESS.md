# Magic Sword: progress

## How it is made

- **The ROM set**: `msword` (CPS-1, World 900725). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( msword )`), and so are the
  board's facts: its 68000 at 10 MHz, a CPS-B-13, the graphics PAL's ranges (MS24B), the DIP switches. A horizontal picture
  (`ROT0`), Capcom's sound driver (version 3.50; translated, not rewritten).
- **Other sets**: `mswordu` (USA 900725), `mswordj` (Japan 900623) and `mswordr1` (World 900623) are other builds, their code
  moved (from 8,000 to 220,000 words differ from this set's): not taken.
- Nothing in the toolkit was changed for it.

## What is known of the game (src/msword.h has the names)

`A5 = FF8000`. The game runs its parts as tasks (16 records of `10` bytes from FF8000), begun by 000B92 and ended by 000BCC: the show
0011EA, who starts 000E8E, a game or a demonstration 001E4E, who joins and the panel's words 005E66, the fades 007C68.

- **The show**: a step at `FFA806` (001214's table): 2 the title and the opening, 4 the wizard's words, 6 a demonstration, 8 two
  companions, 10 and 12 the magic items, 12 and 14 the ranking. `FF8E72` is which of the four demonstrations is next; the odd ones have
  the wizard's words before them and the items after, the even ones the ranking.
- **Credits**: the word at `FFA850`, 9 at the most. The switches are read in every blank (001A5E on).
- **A game**: the byte at `FFA86A` is set as Start is taken and 0 again after the game over; `FFA867` is who plays (bits). `FFA800` is its
  step (001E9C's table): 4 the choice of a floor, 6 a floor is set up, 8 it is played, 10 the way up, 12 and 14 the game's end.
- **The floors** are 0 to 60 at `FFA8A6`, and the number shown is at `FFFF25` (0601F0's table). What comes after each is 0601B0's: from
  floor 28 and from floor 40 one of two ways, by `FFFF27`, which meet again at floors 33 and 47. The board's choice of a floor
  (01752C) has eight, and 01766E gives each player a companion and his level by the floor (058F4E's table), for every floor
  there is: that is where the port puts a start.
- **A floor's time** is the BCD word at `FFFF4A`, a step down each six frames (`FFFF4E`); under 200 it is shown, and at 0 vitality is lost
  fast. How strong enemies are and how fast vitality goes also rise with time (`FFA896`, `FFA898`).
- **The players** are at `FFA968` and `FFAA28`, `C0` bytes each: `+00` there, `+02` step, `+06`/`+0A` place (up is more), `+10` the frame
  shown, `+24` vitality (`FFFF`: beaten), `+46` box, `+62` the gauge (60: full), `+81` three kinds of keys. Their companions are at
  `FFB768` and `FFB868`; the enemies, what they throw and what lies about are in lists of `80` and `60` bytes from `FFC7E8`, `FFD6E8` and
  `FFE228`, each kind with a routine.
- **The hit tests** (0027BE): the players and their companions in one frame, what they strike with in the next. All go through 002B44:
  each thing's box is in a list at 05EBA0, eight bytes for each way it can face.
- **The camera** goes across only: its place is the word at `FFBFAE`, the least and the most it goes to are each floor's (05921A). Eight
  floors go round.
- **Drawing** (003A06): lists of things in a fixed order, each by 003DC8: how many tiles, where they go (072000), attributes, tiles.
- **Animations** are all kept one way: a table of words to where each begins, and frames one after another (004CC0).
- **Sound**: one table of 57 songs and effects at 1004 of the sound ROM.

## What the port adds

Free play (the board's switch), straight to the title, start at a floor, the cheats, the Board page, the music's names, the ranking
kept, and the toolkit's `beat/`: score attack, attract mode by its parts, the stage viewer, the model viewer, the hit boxes.

In the **stage viewer** only the camera has its turn, and goes where the viewer has it, between the floor's own two ends.

In the **model viewer** whoever is chosen is drawn by the game's own routine from a record nobody has, with the colours of one of
the floors it is met on. What is drawn of more than one thing (the dragon of floor 17, the worm of floor 24, Drokmar) is not there, and
an animation of the hero's or a companion's shows without the sword, shield or staff, which are things of their own.

The first scroll screen is cleared in both, and the panel's part of it made black: the floors' own tiles go on under it.

## Checks

On Windows, with `movies/ladder.txt` (one player from the village up all fifty floors to the good ending, the staff and the ranking:
129,500 frames, with the cheats) and `movies/versus.txt` (two players, 12,000 frames):

- `make check` (its script) with both movies: the translated code does what the interpreter does, frame by frame, and two runs are alike.
- `make check-blocks` over the ladder: 422 million blocks of the 68000's code and 168 million of the Z80's, each beside the interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check`: every line of the native picture is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- Every floor's start, every floor in the stage viewer and every model in the model viewer looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.

## Next

- The other sets, as ports of their own.
- The dragon, the worm and Drokmar in the model viewer.
- Two songs (01 and 15) that nothing was seen to ask for have no name.
