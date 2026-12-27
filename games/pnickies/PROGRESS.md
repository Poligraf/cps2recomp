# Pnickies: progress

## How it is made

- **The ROM set**: `pnickj` (CPS-1, Japan 940608). Every file's CRC32 is MAME's. A horizontal picture, a 68000 at 12 MHz, a CPS-B-21, DIP
  switches, and Capcom's sound driver of the classic board (version 4.25; translated, not rewritten). No other set of it is known.
- **The graphics' PAL** (PKB10B) has no dump: the ranges in `game.cfg` are the ones the program uses. Pictures over 10,000 frames of two
  players' play were the same with them as with no ranges at all.
- **A new board's switches**: normal difficulty, one game to decide versus, the demo sound on.

## What is known of the game (src/pnickies.h has the names)

`A5 = FF8000`, and a small system of sixteen tasks (records of 16 bytes from `FF8056`): 000A5C begins one (D0 its place, A0 its code), 000AB0 waits
D0 frames, 000A90 ends one, 000A82 its own. The task at 10 is the coins', 20 the show, 30 a game, 40 its two players' parts, 50 the
opening of a game, 60 the levels.

- **The region** is a number in the program itself (003F68): 0 Japan, 2 the USA, 4 any other. The words of all three are there, drawn by it: with
  2, the show, the choice of a mode, the results and the ranks are in English. For 4 the test menu also
  shows a choice of language, which nothing else reads. Free play is a switch (C:3) read for the USA alone, into `FF80B1`.
- **The show** (0051A6, its parts at 005260): the title, how to play, what the mode is about, a demonstration, a ranking, the maker's name; one time
  round for one player, the next for two (`FF8145`).
- **A game** (006928, by its step `FF80F4`): 0 the choice of a mode (0066EE: alone, against each other, side by side), 4 set up, 8 played, C over.
- **The players** are at `FF8764` and `FF8804`, `A0` bytes each: `+04` to `+07` where their turn is, `+30` to `+36` the two halves' places in the bottle, `+38` and
  `+39` what they are (bits 0-2 the colour, bit 3 a star), `+3C` the bottle, `+40` the controls, `+52` the score, `+68` the level the speeds are of, `+71` the
  frames to the next half a cell. A record each of what they are doing is at `FF88A4` and `FF88B4` (`+08`: 14 plays).
- **The bottle** is eight cells across (two of them walls) by fourteen: a word of joins (bits 0-7 the eight sides, 8 to burst, 14 there), and one of what it
  is (bits 0-2 the colour, 3 a star, 4-7 the stars of its lump, 15 the black jelly). What has come down goes through sixteen steps (00804E): joined, the
  lumps with two stars counted, burst, let fall, and again.
- **A game ends** when the third cell of the second row is taken as a piece is to come (008F2C).
- **The levels**: one more every ten cells burst (`FF8644`, `FF8664`), to 99, and past it alone the game is won. Eight tables of a hundred records of eight bytes
  (01C400), one for each difficulty, have the speeds, the colours and the stars; four more are versus's, by how many games it is. At levels
  10, 30 and 50 the pictures behind the players change (007878).
- **What each next piece is** (003BF0): two places in a list of 64 colours, by the level (003C6C).
- **Objects**: a picture is a count, attributes (or one for each tile), where the places are, and the tiles; the list of all 297 is at 019C20. An animation is
  steps of sixteen bytes (0019FE begins one, 001A08 goes on).
- **Sound**: the table of songs is at 1106 of the sound ROM. The game plays seven of its 44 songs; 32 whole ones are only in the test menu.

## What the port adds

Free play, straight to the title, the words in English, a start at any level, the music of a game, the cheats, the Board page (the switches, followed at
once), the music's names, the rankings kept, and the toolkit's `beat/`: score attack, attract mode by its parts, the stage viewer (the pictures), the
model viewer.

A game begun between two of the levels where the pictures change has the last of them's, which the board would not do (it looks for those levels alone).

In the **viewers** the mode is chosen for the player (side by side, or against each other for its own pictures) and nobody has a turn. In the **model
viewer** the list of objects has the one shown and nothing else.

There are no hit boxes: nothing in the game is hit. There is no computer player to play against: the board has none.

## Checks

On Windows, with two movies: `movies/ladder.txt` (one player with free play, no game over, stars in every piece and three colours, from level
1 to the all clear past level 99, the results, a name for the ranking, and into the next game: 69,000 frames), and `movies/versus.txt` (two
players against each other, without the cheats: 16,000 frames):

- `make check` (its script) over the whole of both: the translated code does what the interpreter does, frame by frame, and two runs are alike.
- `make check-blocks` over the whole ladder: 364 million blocks of the 68000's code and 74 million of the Z80's, each beside the interpreter.
- `make check-release` over 50,000 frames.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over both movies, whole, and 20,000 frames of the show: every line of the native picture that is compared is the board's.
- `tools/check_model_viewer.sh` with `LEAST=1` (the angel, the devil and the little angel have one pose each): four of four.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was; the rankings are kept from one session to
  the next.
- Every feature, the pictures, every part of the show by itself and the words in English looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
