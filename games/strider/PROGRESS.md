# Strider: progress

## How it is made

- **The ROM set**: `strider` (CPS-1, USA, B-Board 89624B-2). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( strider )`), and so are
  the board's facts: its 68000 at 10 MHz, a CPS-B-01, the graphics PAL's ranges (ST24M1), the DIP switches, and where the stars are in
  the graphics. A horizontal picture (`ROT0`), Capcom's sound driver (translated, not rewritten).
- **Other sets**: `striderua` and `strideruc` (USA) and `striderj` and `striderjr` (Japan) are other builds, their code moved (nearly
  a quarter of a million words differ from this set's): not taken.
- **The toolkit** has what the board needs since Forgotten Worlds: the two fields of stars (`stars=`).

## What is known of the game (src/strider.h has the names)

`A5 = FF8000`. The game runs its parts as tasks (16 records of `10` bytes from FF0000), as Forgotten Worlds does: the show and the title
with a credit in 004E0E, who starts 00CBFA, a stage of a game 0024B4, what comes after a life or a stage 002E1C.

- **The show**: three parts, a routine each, in turn (004E28): the opening 004F3E, a demonstration 00501C, the ranking 0053D2. The
  game keeps the inputs of the best play of each stage since power on and shows those ("NOBODY EVER HAS CLEARED THIS STAGE" until
  there is one). They are in the video memory, and forgotten at power off.
- **Two players** take turns, a life each. The cabinet's switch (A's last two bits, `FF0C83`) says whether the second's turn is played with
  his own controls (000F42): on a new board with the first's, so the port's board is set as an upright with controls for both.
- **Credits**: the word at `FF0C56`, 9 at the most. The switches are read in every blank (0009CC).
- **A game**: the byte at `FF0C84` is set as Start is taken and 0 again at the end; `FF0C82` is whose turn it is. `FF0C12` is the step of
  a stage: 0 and 2 it is set up, 4 it is played, 6 its end.
- **The stages** are 0 to 4 at `FF0CB2`, played in the order 0, 1, 3, 2, 4: St. Petersburg, the Siberian Wilderness, the Aerial Battleship,
  Adventure in Amazon, the last stage. The byte at `FF0CCE` is the place in it a lost life goes on from: 0 the start with its scene, 1
  the start, up to A. The board's own test can begin anywhere, by the switches (002540): that is where the port puts a start.
- **A player's record** is `100` bytes at `FF0CA8` (the other's, whose turn it is not, `100` further on): lives, the health he can have at the
  most (`FF0CCF`, 3 to 5) and has lost (`FF0CF6`), the same as shown (`FF0CE6`, a byte each), the score. The time is the word at `FF0F6A`,
  in seconds, with its frames at `FF0CC9`.
- **Objects**: one shape for all, `50` or `60` bytes: `+00` there, `+01` drawn, `+02` state, `+07` which box it has (bit 7: it cannot be hit
  now), `+08`/`+0C` place (up is more), `+12` the frame shown, `+17` kind, `+1A` the base its frames and boxes are places from, `+1E` hits
  taken, `+28` its boxes. Strider is at `FF10CA`, the camera at `FF0FF4` and `FF0FF8`.
- **The hit tests**: bodies 00822E, the sword and what helps him 008174; a box is four signed bytes, its middle from the object's place, half
  its width and half its height. What a hit does to each kind is in tables (008C64, 008CD8, 008EA2, 008F9E). Most enemies count their
  own hits: the four of Storobay's are one a time, and only the head of the Amazon's mechanical beast counts.
- **Drawing** (06F3F0): a list for each sort of object. A frame is one block of tiles, or many each with its own place (06F800, eleven
  forms), or two parts, the legs and the body (06FDE8 for Strider, 06FBF0 for the soldiers and the Amazons).
- **Animations** in two forms: a table of steps of four bytes (001576), or the frames themselves one after another, each with its time
  (000B96).
- **Sound**: one table of songs (0DD0), the music the numbers below `24`, with names in the sound test (07291C). Its "3ST" and "4ST"
  go by the stages' numbers: the third and the fourth stage are the other way round in the order played, and in the port's names.

## What the port adds

Free play (the board's switch), straight to the title, start at a stage or a place in it, the cheats, the Board page, the music's names,
the ranking kept, and the toolkit's `beat/`: score attack, attract mode by its parts, the stage viewer, the model viewer, the hit boxes.

In the **stage viewer** Strider is taken along a way through the place, unseen, and the game's own camera follows him. The ways
(`src/stageroutes.cpp`) are those of the play recorded in `movies/ladder.txt`, with its falls and its going back left out.

In the **model viewer** whoever is chosen is drawn in Strider's place: his record has the frame while it is drawn, and has its own back
just after. The bosses made of many objects (Ouroboros, the gorilla, the pirate) are not there.

**A sharper sword**: what is hit cannot be hit again for a while; with it, it can in the next frame. The game's own counts are left alone.

## Checks

Made on Windows (2026-12-23), with the ladder movie's features `free_play,infinite_health,infinite_lives,infinite_time,sharp_sword`, and
`board_cabinet=1` (it was made with the cabinet's switch as on a new board; set otherwise, the timing is another and the play goes astray):

- `check.sh` over `movies/ladder.txt` (106,500 frames: the five stages on one credit, the Grandmaster, the ending, the staff, the name and
  the ranking) and over `movies/versus.txt` (12,000 frames, two players in turns, no cheats): the translated code does what the
  interpreter does, and two runs are alike.
- `check-blocks` over the whole of the ladder: 331 million of the 68000's blocks and 298 million of the Z80's.
- `check-release` over 50,000 frames of the ladder: all three of its comparisons pass.
- `check-rollback` (6,000 frames: as set, with every feature that changes play, and not drawn), `check-rewind` and
  `check-run-ahead` (6,000 frames), and `check-online` (two machines, 3,000 frames, and the match replayed): the same.
- `--video check` over the whole of the ladder, 8,000 of the show and 6,000 from each of four late places: every line of the
  native picture, stars and all, is the board's.
- Features off as a build with no sources: byte-identical hash logs over 9,000 frames of the two-player movie and 9,000 of the show, on
  the interpreter. A save state loaded in a program started afresh, and the title skipped or not: the same frames.
- No 68000 instruction left to the interpreter over both movies and 14,000 frames at random from each of the 35 places, twice.
- Every Board choice read back from its switch, and both players' starts at a stage chosen.
- Each song seen to play where its name says (all but Continue and one of the fourth stage's).
- Looked at: the start at each place, each place in the stage viewer, every model in the viewer with its animations, attract mode by each
  of its parts, a score attack's start.

`movies/ladder.txt` was found by made-up play: hands at random from saved states, going on from whatever reached a new part of a
stage, or landed another blow on what bars the way.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.

## Next

- The other USA sets and the Japanese ones, as ports of their own.
- The bosses made of many objects in the model viewer.
