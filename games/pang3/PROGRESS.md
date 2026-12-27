# Pang! 3: progress

## How it is made

- **The ROM set**: `pang3` (CPS-1, Europe 950601). Every file's CRC32 is MAME's. A horizontal picture, a 68000 at 12 MHz, a CPS-B-21, and
  Capcom's sound driver of the classic board (version 5.00 of December 1994; translated, not rewritten).
- **A B-board of its own**, which the toolkit had not met (`board` in `game.cfg`; [docs/TOOLKIT.md](../../docs/TOOLKIT.md)): no DIP
  switches but a settings memory, by words, at 80017A; a security chip the program's second half is read through, which changes the low
  byte of each word; and its graphics in two chips, each with its second half beside its first.
- **Other sets**: `pang3r1` (Europe 950511) and `pang3j` (Japan 950511) are other programs, and are not taken.
- In the toolkit, `beat/` lets a game say how far above its feet the model viewer's larger sizes centre a character (`largeLift`): these
  are small. Every other game keeps what it had.

## What is known of the game (src/pang3.h has the names)

`A5 = FF8000`, and a small system of sixteen tasks (records of 20 bytes from `FF8000`): 020A00 begins one (D0 its place, A0 its code), 020A42
waits D0 frames, 020A2E ends one, 020A1E its own.

- **The settings** are read from the settings memory and taken apart at 020F2A: byte 11 has how hard (bits 0-2) and the next life's points,
  byte 12 the lives (bits 0-1: 3, 2, 1, 4), free play (bit 2), the demo sound (bit 5) and whether a game can be gone on with (bit 6).
- **The show** (0BD51A): the title, how to play, one of sixteen demonstrations, one of the four hunters, and one of two rankings.
- **Credits**: the word at `FF8B64`. A credit opens the title with Start (09C000), then the choice of a mode (09C3D8) and of the hunters
  (09C45C); the game is a task of its own (09C61A), by its step `FF8AD4`: 4 a stage set up, 8 played, C over.
- **A game**: its mode `FF8B9C` (0 Beginner, 1 Normal, 2 Panic, 3 Expert), the stage `FF8BC6`, how hard it is now `FF8BD1`, its clock `FF8BAE` with the
  second's frames after it, the lives left `FF8BB4`, the scores `FF8BBA`. The ending tells two secrets: Normal
  chosen with both players' Shot held is Expert (ten stages), and with the stick held down (`FF8B9D`) the players choose the next pictures.
- **The players** are at `FFAB78` and `FFAC38`, `C0` bytes each: `+03` who (0 Don Tacos, 1 Captain Hog, 2 Pink Leopard, 3 Shiela The Thief), `+08`
  state (4 plays, 8 has been hit), `+20`/`+24` place (up is more), `+3F` how long nothing touches him, `+50` the weapon (0 and 4 the
  harpoon, 1 the wire that holds on, 2 the vulcan missile, which has a time at `+5A`, 3 the slanting wires), `+7C` the shield. Each
  hunter's speed, animations and weapon are in the table at 0A265C.
- **The rest** is in lists of the same shape: 20 shots from `FFACF8`, 64 balloons from `FFB478` (their size at `+03`), 40 effects, 8 animals from
  `FFD678`, and what falls.
- **The hit tests** (09F0BE) go by lists made as the things take their turns, and emptied as they are drawn; a box is its middle, from the thing's place, and half its size, by a
  number each picture has before it (0A0752 and on).
- **Animations** are all kept one way: a table of words to where each begins, and steps of four bytes (021582 begins one, 02158C goes on).
- **Sound**: the table of songs is at 1C82 of the sound ROM; each stage's song is in the table at 0231F2.
- **What a stage is made of** (the edge, the walls, the ladders) is on the first scroll screen, with the panel.

## What the port adds

Free play (the board's own), straight to the title, start at a stage of the Normal mode, the cheats, the Board page, the music's names, the
rankings kept, and the toolkit's `beat/`: score attack (the Normal mode, from its first stage), attract mode by its parts, the stage
viewer, the model viewer, the hit boxes.

In the **viewers** the choice of a mode is made for the player, what a stage's beginning puts on it is taken away, and nothing comes in: no
balloons, no animals, no clock. The panel's place has the stage's own edge.

In the **model viewer** whoever is chosen is drawn by the game's own routine from a shot's record (there are none).

The board's settings chosen in the menu go into the variables before each frame, and the board's own go back as a choice is given up.

## Checks

On Windows, with `movies/ladder.txt` (one player through all fifty stages of the Normal mode to the ending, the name, the staff and on into
the next game: 93,000 frames, with free play, invincibility, infinite lives and infinite time) and `movies/versus.txt` (two players
together, no cheats, into the twelfth stage: 20,000 frames):

- `make check` (its script) over the whole ladder and 12,000 frames of the other: the translated code does what the interpreter does, frame
  by frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 284 million blocks of the 68000's code and 94 million of the Z80's, each
  beside the interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over both movies, whole: every line of the native picture that is compared is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was; the rankings are kept from one session to
  the next.
- Every stage in the stage viewer, every model, every part of the show by itself, every weapon and the hit boxes looked at in pictures.
- Made-up play in Beginner, Panic (to level 99) and Expert too.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
