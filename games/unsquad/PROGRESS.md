# U.N. Squadron: progress

## How it is made

- **The ROM set**: `unsquad` (CPS-1, USA). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( unsquad )`), and so are the board's
  facts: its 68000 at 10 MHz, a CPS-B-11, the graphics PAL's ranges (AR24B), the DIP switches. A horizontal picture, Capcom's sound
  driver (translated, not rewritten).
- **Other sets**: `area88` (Japan) differs from this one in 444 of the program's words, and could be another of this port's sets;
  `area88r` is another program. Neither is taken.
- **In the toolkit**: the shooters' model viewer (`shmup/model.cpp`) and a player with a vitality in place of ships, as Forgotten Worlds
  has them.

## What is known of the game (src/unsquad.h has the names)

`A5 = FF8000`, and most of what the game keeps is below it. Its parts are 16 tasks (records of `10` bytes from FF8000), begun by 00077E
and ended by 0007DC.

- **The show** (task 40, 001352 on): the title, the pilots, the title again and a demonstration (01C4B8, four of them in turn) or the
  story, with nobody's game on (`FF10D4` 0).
- **Credits**: the byte at `FF0FFE`, 9 at the most (001A68). The board's free play takes a Start with none (0017D8).
- **A game** (task 0, 001CB0): its step is the byte at `FF10CC` (001CDA's table): 0 and 4 it is set up, 8 the choice of pilot, C the orders,
  10 the shop, 14 the mission, 18 its end, 1C the game's end, 20 the ending. `FF10D5` is who plays (bits).
- **The missions** are 0 to 9 at `FF10D8`, and 10 is the special one: 004DD6 brings it in once, after the third, fourth or fifth, when the
  word at `FF14B4` is 0. This set puts 1 there at its start (001306), so it has that mission, its orders and its song, and never plays
  it. A mission's end looks up the next in 004E4E's table, which has none for it: the port's start there goes on to the fourth.
- **The players** are at `FF15A0` and `FF1620`, `80` bytes each: `+03` the pilot, `+04` what he does, `+08`/`+0C` place (up is more), `+18` the
  frame shown, `+21` box, `+23` frames out of harm, `+2C` vitality (word, `40`: full), `+33` the gun's level (0 to 6), `+36` belly tanks,
  `+41`/`+42` the special weapon and how many are left, `+68` money and `+70` score (a byte a digit).
- **Everything else** is in lists of `60`-byte objects from `FF1720`, each kind with a routine (`+02`). What comes when is each mission's
  list (006C58's table), fourteen bytes each, by how far the mission has gone.
- **The hit tests** (006CA6): each thing against the players' shots and the players, as its byte `+23` says; boxes, of four words, at
  0112D6. A shot and what it hits take their strength from each other (006DB6's four ways). A hit takes vitality by what hit and the
  board's Damage switch (006F4E).
- **Drawing** (00641E, 00664C): the lists in a fixed order, each object from its frame alone: how it is laid out, tiles, attributes.
- **Animations** (007B1A, 007B42): steps of eight bytes: a frame, how long, and what comes after.
- **Sound**: requests go through 000A5E and 04E2B0. Two tables, at 0E57 and 8000 of the sound ROM; the music is the numbers below 20.

## What the port adds

Straight to the title, start at a mission, the cheats, the Board page, the music's names, the ranking kept, and the toolkit's `shmup/`:
training mode, score attack, caravan, boss rush, attract mode, the stage viewer, the model viewer, the hit boxes.

A mode gets into a game as a player does, with the shop's clock run down at once. A boss is being fought while its song plays (0E to 12);
the last mission and the special one are a boss's from their start.

## Checks

On Windows, with `movies/ladder.txt` (one player through all ten missions to the ending, the staff and the title again: 82,000
frames, with the cheats) and `movies/versus.txt` (two players, 12,000 frames):

- `make check` (its script) with both movies: the translated code does what the interpreter does, frame by frame, and two runs are alike.
- `make check-blocks` over the ladder: 335 million blocks of the 68000's code and 213 million of the Z80's, each beside the interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over both movies: every line of the native picture is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- Every mission's start, every mission in the stage viewer and every model in the model viewer looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.

## Next

- *Area 88*, as another of this port's sets.
