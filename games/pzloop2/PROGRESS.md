# Puzz Loop 2: progress

## How it is made

- **The ROM set**: `pzloop2` (CPS-2, Europe 010302). Every file's CRC32 is MAME's. A horizontal picture, Capcom's QSound driver
  (translated, not rewritten).
- **Other sets**: `pzloop2j` and the others of Japan have keys of their own, which were not at hand: their programs were not compared with this
  one's, and they are not taken.
- **The paddle**: the board takes one in place of a stick (its Operation setting). The port has none, and leaves the setting's two ways of
  playing with a stick.
- In the toolkit, `beat/` lets a game say how far above its feet the model viewer's larger sizes centre a character (`largeLift`): these are
  drawn by their middle. Every other game keeps what it had.

## What is known of the game (src/pzloop2.h has the names)

`A5 = FF8000`, and tasks that wait for a number of frames (000BB2), eight of them at most, from `FF8046`.

- **The parts**: the word at `FF80FE`: 2 the show, 4 the choice of a mode, 6 a game, 8 the ending.
- **The show** (14CCC8): a step at `FF817D`: the maker's name, the opening, the title, how to play, a demonstration, a ranking.
- **Credits**: decimal, at `FF80B0` and `FF80B8`. **The settings** are copied from the settings memory into variables (00984C) from `FF802A`: the
  coin mode (12: free play, with the flag `FF8038`), continue `2E`, demo sound `30`, operation `32`, difficulty `33`, Versus' wins `34` and
  balls `35`.
- **A game** (00A892) has its mode at `FF816E` (0 Stage, 2 Panic, 4 Versus, 6 Power), its outer step at `FF810E` and the step of a stage at
  `FF810F` (A: played).
- **Stage's map**: nine courses of five stages, A to I, in five rows: A leads to B or C, B to D or E, C to E or F, D to G, E to G or H, F to H,
  G and H to I, the last. The course is at `FF816F`, twice its number; the stages gone through at `FF816D`; each course's five
  rails in the lists at E44EE, and a routine for each of the 48 rails in the table at E4D6A. What the map shows is at `FF8204` and after.
- **The players** are at `FF9648` and `FF9768`, `120` bytes each: `+03` step (8 in play, C won, E out), `+0E`/`+12` place, `+2A` which way the gun is
  turned, `+3C` the same in degrees, `+4C` the ball in the gun, `+8C` a grace in which the balls cannot put them out, `+104` score, `+108` balls gone,
  `+11A` whether they are out, and from `+AA` up to four chains of balls.
- **A chain** is a ring of things, `50` bytes each, from its end by `+44`: the first is the nearest the middle, and pushes or pulls the others along
  (0117D2, 011840). A ball's place is a pointer into its rail, eight bytes a dot, which say how far is left; what it is, at `+04`, is a colour (0 to 7),
  a power ball's (10 to 17) or an item. There are 256 things for everything on the screen, from `FF9888`.
- **Out**: the first ball reaches the end of the rail (011920), or stays too long in the middle (00F88E).
- **Drawing** (0016D6): one list, kept in order of what is in front, each thing by the routine 0017A2.
- **Animations** are all kept one way: steps of twelve bytes (a byte of the thing's own, a time, how the frame is given, the frame, the next
  step). 002F34 begins one, 002EC4 goes on.
- **Sound**: a table of songs and effects at 9002 of the sound ROM. A stage has one of two tunes, drawn by the clock (00AF86).
- **The rankings**: three of ten lines of 32 letters, from `FF2CAA`. The game makes them the first time one is wanted, not at the start.

## What the port adds

Free play (the board's own coin mode), straight to the title, start at a stage of the map, the cheats, the Board page, the music's names,
the rankings kept, and the toolkit's `beat/`: score attack (Stage, from its first), attract mode by its parts, the stage viewer, the
model viewer.

**The rankings** are made by the game the first time one is wanted, which after a first game of Stage is the frame the new score is given its
place in. The kept ones are put in there and then: `runtime/score_table.h` has `MadeNow()` for a game's sources to say so. Every other
game's are put back as they were, at a frame's start.

**No game over** uses what the game has: a chain can go backwards, and the grace after a shot goes in among the balls keeps the first on
its rail. A chain stops where the game begins to warn, and goes back when it is pushed nearer. As a game without end could use all of the 256
things, the balls nearest the middle burst when few are left.

In the **viewers** the choice of a mode is made and how to play passed, and nothing has its turn but the stage. In the **model viewer** whoever
is chosen is put in the list of what is drawn as the game's own routine would, with the colours of the screen it is from.

## Checks

On Windows, with `movies/ladder.txt` (one player through all 25 stages of Stage by five of its courses, its ending, and the beginning of Power:
174,000 frames, with free play, no game over, balls at half speed and three colours), `movies/panic.txt` (Panic to level 99 and its
ending, 46,000 frames, the balls at 3/4) and `movies/versus.txt` (two players, no cheats, 40,000 frames):

- `make check` (its script) over the whole ladder and 12,000 frames of versus: the translated code does what the interpreter does, frame
  by frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 493 million blocks of the 68000's code and 212 million of the Z80's, each beside
  the interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over 60,000 frames of the ladder, all of panic and all of versus: every line of the native picture that is compared is the
  board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- The rankings kept: two sessions one after the other, each a first game of Stage: the second has the scores of both.
- The stage viewer looked at in a few of its stages, and every animation of the model viewer's three.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.

## Next

- The other sets, and the paddle.
- Hit boxes are not shown: the balls touch by their place on the rail, not by boxes.
