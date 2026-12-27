# Mighty! Pang: progress

## How it is made

- **The ROM set**: `mpang` (CPS-2, Europe 001010). Every file's CRC32 is MAME's. A horizontal picture, Capcom's QSound driver (version
  1.80; translated, not rewritten).
- **Other sets**: `mpangr1` (Europe, earlier files), `mpangu` (USA 001010), `mpanga` (Asia 001010) and `mpangj` (Japan 001011) have keys of
  their own, which were not at hand: their programs were not compared with this one's, and they are not taken.
- In the toolkit, `beat/` lets a game say how far above its feet the model viewer's larger sizes centre a character (`largeLift`): these
  are small. Every other game keeps what it had.

## What is known of the game (src/mpang.h has the names)

`A5 = FF8000`, and one loop: each part draws, then waits for the next frame (000F44).

- **The show** (027342): the maker's name, the title, a demonstration (one of eight, the word at `FF319A`), how to play every other time,
  and the ranking of one of the three modes.
- **Credits**: decimal, at `FF808A` and `FF8092`. **The settings** are copied from the settings memory into variables (002AC8): the coin mode
  `FF80A4` (12: free play, with the flag `FF80A8`), continue `FF80A6`, demo sound `FF80AA`, lives `FF80AC`, difficulty `FF8134`.
- **A game** begins at 02D8C6 with the choice of a mode (`FF80DD`: 1 Tour, 2 Panic, 3 Expert); the Tour then has its map (02659A), which gives
  the stage's number in the tour (`FF811F`) and how many come before it (`FF8120`, which sets how hard it is).
- **The Tour's order** is a table at 031708: 66 stages, and a bonus stage (a number of 6B or more) after each place or two. After stage 15 the
  way is one of two, by the place chosen, as long as each other; they meet at stage 25.
- **A stage** goes by the word at `FF8000`: 4 set up, 8 played, C beaten. Its time is at `FF8108`, with the second's frames after it.
- **The players** are at `FFA4BC` and `FFA57C`, `C0` bytes each: `+00`/`+04` place (up is more), `+20` state (4 plays, 8 dies), `+47` the shield, `+50`
  the weapon (4 the harpoon, 0 the double one, 1 the power wire, 2 the vulcan missile, which has a time at `+54`). Their lives left are
  at `FF8126`.
- **The balls** are 64 records of `50` bytes from `FFADBC`, their size at `+0B`; the shots 20 of `60` from `FFA63C`; the animals 8 of `50` from
  `FFCBBC`, their kind at `+0A`; what falls from the balls, and the rest, in lists of their own, each thing with its routine at `+18`.
- **The hit tests** (01AA80): a box is its middle, from the thing's place, and half its size (01BC8A). A rope is as long as it has got, and
  five to each side.
- **Drawing** (0023CC): a list for each kind, each thing by one of a few routines like 0027A0.
- **Animations** are all kept one way: a table of words to where each begins, and steps of eight bytes (00121C begins one, 0011F2 goes on).
- **Sound**: a table of songs and effects at 9002 of the sound ROM; each place's song is in the table at 03134A.
- **The rankings**: three of twenty, eight bytes each (the score, three letters, the stage), from `FF817C`.

## What the port adds

Free play (the board's own coin mode), straight to the title, start at a stage of the Tour, the cheats, the Board page, the music's
names, the rankings kept, and the toolkit's `beat/`: score attack (the Tour, from its first stage), attract mode by its parts, the stage
viewer, the model viewer, the hit boxes.

In the **viewers** the choice of a mode and the map are passed, and nothing comes into the stage: no balls, no animals, no clock. The panel,
on the first scroll screen with the stage's own walls and ladders, is taken out of its tiles.

In the **model viewer** whoever is chosen is drawn by the game's own routine from a ball's record (there are none), an animal with its own
colours, which only some of the stages load.

The board's settings chosen in the menu go into the variables before each frame, and the board's own go back as the test menu opens.

## Checks

On Windows, with `movies/ladder.txt` (one player through the end of the Tour, all of Panic to its ending, all ten stages of Expert
and the Tour again: 174,000 frames, with free play, invincibility and infinite lives, from the Tour's stage 55) and `movies/versus.txt`
(two players, no cheats):

- `make check` (its script) over the whole ladder and 12,000 frames of versus: the translated code does what the interpreter does, frame
  by frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 443 million blocks of the 68000's code and 207 million of the Z80's, each beside
  the interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over 60,000 frames of the ladder and all of versus: every line of the native picture that is compared is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- Every stage of the Tour played by made-up play, and looked at in the stage viewer; every animation of the model viewer's five looked at.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.

## Next

- The other sets.
- The balls in the model viewer.
