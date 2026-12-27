# Gulun.Pa!: progress

## How it is made

- **The ROM set**: `gulunpa` (CPS-1, Japan 931220 L, a prototype). Every file's CRC32 is MAME's. A horizontal picture, a 68000 at 10 MHz, a CPS-B-21,
  DIP switches, and Capcom's sound driver of the classic board (version 4.25; translated, not rewritten). No other set of it is known.
- **The graphics' file 4 is a bad dump** by MAME's own word: MAME patches a byte of the first letter tile's top line. Here it is
  left as the file has it.
- **The graphics' PAL** is unknown: `game.cfg` gives each kind of picture the whole of the ROM, so nothing is hidden that the program asks for.
- **A new board's switches**: difficulty 4 of 8, the demo sound on.

## What is known of the game (src/gulunpa.h has the names)

`A5 = FF8000`, and a small system of sixteen tasks (records of 16 bytes from `FF8052`): 000586 begins one (D0 its place, A0 its code), 000612 waits D0
frames, 0005E6 ends one, 0005C8 its own. The first is 001360, which puts the rankings in and begins the show and the coins' tasks.

- **The show** (011906, its parts at 011946, by fours in `FF84BC`): a blank, the title, how to play, how to play against each other, the title, a ranking, a
  demonstration, the title, how to play twice, the title, the demonstration, the other ranking.
- **The choice of a mode** (00B1AC): `FF84FA` 0 alone, 1 against each other, 2 side by side; with one credit, only the first two.
- **The players** are at `FFC432` and `FFC6B2`, `280` bytes each: `+00` plays, `+11` the level (from 0), `+40` the frames to the next row and `+F0` how many that is, `+4E`
  1 or 2, `+62` a row on its way, `+A0` the controls and `+A1` the ones before, `+B4` the score, `+184` the rows pushed up by the other, `+19B` how many times the space
  was tidied up.
- **A space** is rows of twelve bytes, a critter each (its low four bits the colour, from 1 to 7; 10 and over the ones that clear all of theirs), six across, from
  `FF899A` and `FF8C9A`.
- **The rows**: one comes up each time `+40` runs out, by the level (0064E8; against each other 0065B8) and the difficulty (0064B8), never under 20 frames.
- **A game ends** when two rows at the top (the third and fourth of the space) are full from side to side (006FA6).
- **The levels** go from 1 to 99 and stop there; the game goes on. At every tenth the space is tidied up, with a bonus (009D26). The picture and the music change at
  20, 40, 60 and 80 (006D14, 002140).
- **Colours** come from a list of 256 (008612) by a made-up number (00963A, 009662).
- **Free play**: `FF846B` lets Start work without a coin and shows the words, but nothing in the program sets it, and a game still takes a credit.
- **A word for other countries** (`FF8032`: USA, Asia, any other, where the game is *Piyo Piyo*) is only read by the warning.
- **Sound**: the table of songs is at 1106 of the sound ROM. The game plays twelve of its 34; the others are only in the test menu.

## What the port adds

Free play (no credit is taken, none is written, and the side nobody plays asks for Start), straight to the title, a start at any level, the music of a game, the cheats,
the Board page (the switches, followed at once), the music's names, the rankings kept, and the toolkit's `beat/`: score attack, attract mode by its parts, the
stage viewer (the pictures).

A game begun past a level that tidies the space up does not get the bonuses of the ones it passed.

In the **stage viewer** the mode is chosen for the player (side by side) and nobody has a turn; the picture behind each player is drawn by the game's own routine.

There is no **model viewer**: the critters are of 8 x 8 tiles on the first scroll screen, and only the ring, the numbers and the marks are objects. There are no hit
boxes: nothing in the game is hit. There is no computer player to play against: the board has none.

## Checks

On Windows, with two movies: `movies/ladder.txt` (one player with free play, no game over and three colours, from level 1 to the 99th, the last,
and on: 45,000 frames), and `movies/versus.txt` (two players against each other, without the cheats: 16,000 frames):

- `make check` (its script) over the whole of both: the translated code does what the interpreter does, frame by frame, and two runs are alike.
- `make check-blocks` over the whole ladder: 188 million blocks of the 68000's code and 48 million of the Z80's, each beside the interpreter.
- `make check-release` over 50,000 frames.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over both movies, whole, and 20,000 frames of the show: every line of the native picture that is compared is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was; the rankings are kept from one session to
  the next.
- Every feature, the pictures and every part of the show by itself looked at in pictures, but for the music, which was not listened to.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
