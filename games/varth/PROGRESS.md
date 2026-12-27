# Varth: progress

## How it is made

- **The ROM set**: `varth` (CPS-1, World 920714). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( varth )`), and so are the board's
  facts: its 68000 at 12 MHz, a CPS-B-04, the graphics PAL's ranges, the DIP switches. A vertical picture, Capcom's sound driver
  (translated, not rewritten).
- **Other sets**: the USA's and the earlier World one differ from this one in some 108,000 of the program's words, the Japanese ones in
  251,000. None is taken.
- **In the toolkit**: the shooters' model viewer (`shmup/model.cpp`), as U.N. Squadron's branch has it.

## What is known of the game (src/varth.h has the names)

`A5 = FF8000`, and what the game keeps is mostly above it. Its parts are 16 tasks (records of `20` bytes from FF0052), begun by 0009EC and
ended by 000A68 and 000ACA.

- **The show** (task 20, 008FA4 on): the title, the choice of pods, a demonstration, the planes' data, the ranking, with nobody's game
  on (`FF82A6` 1).
- **Credits**: the byte at `FF82AB`, BCD. The board's free play is `FF82AD`.
- **A game** (task 80, 00C346): its step is the word at `FF8000`, its part the one at `FF8004` (00C480's table): 0 the choice of pods, 2 the
  areas, 4 and 6 the end. An area's step is at `FF8008`: 0 it is set up, 2 it is played, 4 it is over, 6 everybody is down.
  `FF82AE` is who plays (bits).
- **The areas** are 0 to 29 at `FF8500`; 30 is the last battle, which only the thirtieth leads to (its song is read past the table's end if it
  is begun alone). 00C6F4 counts the next one.
- **The planes** are at `FF8300` and `FF8400`, objects like the rest: `+00` there (`FF` falling), `+02` its kind, `+04` what it does, `+08`/`+0C`
  place (across, and up), `+14` the frame shown, `+1E` colours of its own, `+23` frames out of harm. From `+80`, what is the player's own:
  `+90` score (BCD), `+98` pods (0 smart, 1 fixed), `+A4` planes (BCD, with the one that flies), `+B0` the gun's level (0 to 7), `+B3` bombs.
- **The rank** (`FF8502`, 0 to 15) goes up with the time and with what is picked up, and down with a plane lost.
- **Everything else** is in lists of `40`, `50` or `80` bytes an object, each kind with a routine (`+02`). The bosses have a list of their own,
  four from `FFDC8E` (0164F4), which also holds a part of one (kind 8) and what ends an area (kind C). Areas 1, 4, 7, 11, 15, 19, 21 to 25, 29
  and 30 have a boss; the game names them as they fall (059DFA): Spider, Satellite, Dragon Fly, Crober Four, Steel Golem, Bloody Hawk and,
  at the end, DUO.
- **The hit tests** (081876): each list against the planes or their shots, by a table of bytes for each kind (`FF` never). Boxes are four
  words, by the byte 5 of the frame shown: 08F246, the planes' own at 0826D6, and pairs at 08F6E6. 0828A2 is a plane hit.
- **Drawing** (089868, 089BF6): the lists in a fixed order, each object from its frame alone, and a frame is a step of its animation too:
  how it is laid out, how long it is shown and what comes after it, box, attributes, tiles (src/model.cpp has the layouts).
- **Colours**: each area's sixteen palettes for the objects are at 0E8600, `200` bytes an area, and sixteen are every area's (0E8400).
- **Sound**: requests go through 0064EC. The table is at 1106 of the sound ROM; the music is the numbers below 20.
- With invincibility, a plane that stays still at one side during the last battle can leave the boss drifting to the other, off the
  picture and back: the arcade game's own doing (it follows the plane).

## What the port adds

Straight to the title, start at an area, the cheats, the Board page, the music's names, the ranking kept, and the toolkit's `shmup/`:
training mode, score attack, caravan, boss rush, attract mode, the stage viewer, the model viewer, the hit boxes.

A mode gets into a game as a player does, the pods chosen for them. Boss rush leaves out the areas that have no boss.

## Checks

On Windows, with `movies/ladder.txt` (one player through all thirty areas to the ending and the title again: 174,000 frames, with the
cheats) and `movies/versus.txt` (two players, 12,000 frames):

- `make check` (its script) with both movies: the translated code does what the interpreter does, frame by frame, and two runs are alike.
- `make check-blocks` over 80,000 frames of the ladder: 329 million blocks of the 68000's code and 86 million of the Z80's, each beside
  the interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over both movies: every line of the native picture is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- Every area's start, every area in the stage viewer and every model in the model viewer looked at in pictures, and a boss rush through
  the thirteen bosses.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
