# Carrier Air Wing: progress

## How it is made

- **The ROM set**: `cawing` (CPS-1, World 901012). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( cawing )`), and so are the board's
  facts: its 68000 at 10 MHz, a CPS-B-16, the graphics PAL's ranges, the DIP switches. A horizontal picture, Capcom's sound driver
  (translated, not rewritten).
- **Other sets**: the USA one and the Japanese one (*U.S. Navy*) are other programs. Neither is taken.
- **In the toolkit**: the shooters' model viewer (`shmup/model.cpp`) and a player with a vitality in place of ships, as U.N. Squadron
  has them; the time the modes give a way to a boss, as mission 9's is long; and a CPS-B whose identity register is its first word
  (`machine/machine.cpp`): this board's is, and the game stops at "CPS check no good" without it. The checking tool knows that what is
  read there is not what was written (`runtime/recomp.cpp`), as in the Varth branch.

## What is known of the game (src/cawing.h has the names)

`A5 = FF8000`. Its tasks are 16 records of `20` bytes from FF0000.

- **The show**: the word at `FF8000` is its part: 8 the title and what is with it, 12 a demonstration, 14 and 16 the story and the pilots.
- **Credits**: the byte at `FF82AB`; the board's free play, `FF82AD`; who plays, `FF82AE` (bits).
- **A game** (part 2): the phase is the word at `FF8004` (0 the hangar, 2 a mission, 4 a mission completed, with the hangar for the next, 6
  the ending) and the step the one at `FF8008` (in the hangar: 0 the choice of plane, 2 the orders, 4 the weapons, 6 the take-off). It
  begins at 003ACE, with the mission in D0. A player who joins at a later mission is given a gun's level and money by 004176's table: the
  port gives both to one who starts there.
- **The missions** are 0 to 9 at `FF8500`; 00EEE4 looks up the next.
- **The players** are at `FF8300` and `FF8400`: `+06`/`+0A` place (up is more), `+14` the frame shown, `+80`/`+82` whether they fly, `+8A`/`+8C`
  the fuel at the most and now (words), `+99` the plane, `+A8` score and `+B2` money (decimal), `+B0` the gun's level (0 to 5), `+B1` the special
  weapon and `+BA` how many are left, `+C4` a shield, `+C6` the POW taken.
- **Fuel** goes down with time and with every hit. The board's own switch against both (`FF82B3`) is made anew each frame by the
  interrupt, from buttons a cabinet has not: the port's infinite fuel sets it.
- **The hit tests** (04C5EA to 04C68A): each thing against the players' shots and the players, with boxes of four words by a number in its
  frame. A shot takes its strength (`+2A`) from what it hits; some have two parts, and one boss's strength is elsewhere (`FF8528`).
- **Drawing** (064DC0): each object from its frame alone. **Animations** (0027B8, 0027C4): a step is its frame, how it is laid out, its box,
  how long it is shown and its tiles, with the next step after them or the next one's address.
- **Colours**: each mission's 24 sets for its objects are in a row from 07ACFE.
- **Sound**: requests go through 006B0C. The table is at 1106 of the sound ROM; the music is the numbers below 20.

## What the port adds

Straight to the title, start at a mission, the cheats, the Board page, the music's names, the ranking kept, and the toolkit's `shmup/`:
training mode, score attack, caravan, boss rush, attract mode, the stage viewer, the model viewer, the hit boxes.

A mode gets into a game as a player does; in the scored ones the hangar is the player's, in the others it is passed at once. A boss is
being fought while its song plays (11 to 14 and 1E). The model viewer names what the game does not: those names are descriptions.

## Checks

On Windows, with `movies/ladder.txt` (two players through all ten missions to the ending, and on into the next game: 130,000 frames, with the
cheats) and `movies/versus.txt` (two players without them):

- `make check` (its script) over the ladder and 12,000 frames of the other: the translated code does what the interpreter does, frame by
  frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 202 million blocks of the 68000's code and 64 million of the Z80's, each beside the
  interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over 60,000 and 40,000 frames of the two movies: every line of the native picture is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- A boss rush through all ten bosses to the ending, in a test build where the player could not be hurt.
- Every mission in the stage viewer and every model in the model viewer looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
