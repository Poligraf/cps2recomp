# Mega Twins: progress

## How it is made

- **The ROM set**: `mtwins` (CPS-1, World 900619). Every file's CRC32 is MAME's (`cps1.cpp`, `ROM_START( mtwins )`), and so are the board's
  facts: its 68000 at 10 MHz, a CPS-B-14, the graphics PAL's ranges, the DIP switches. Capcom's sound driver is translated, not rewritten.
- **The other set**: `chikij`, the Japanese one (*Chiki Chiki Boys*), is another program. It is not taken.
- **In the toolkit**: nothing was changed for it.

## What is known of the game (src/mtwins.h has the names)

`A5 = FF8000`. Its tasks are 16 records of 16 bytes from there: 01153A the show, 0015F8 a game, 00181C who starts, 00405A and 004072 the
asking of a player who is not there, 001D60 the waits.

- **The show** (01154A) calls its parts in turn: the title, the old book, the story, the title again, a demonstration, the Dragon Blue
  Eyes, the ranking. Attract mode passes the parts not wanted.
- **A game** (`FF0F65` is set) goes by the step at `FF0F5C`: 8 the names, C the map, 10 a round, 14 a round is over, 18 the game is, 1C and 20
  the ending. The rounds are 1 to 9 at `FF0F64`: the first three in the order the players choose, then the five stages the game calls
  round 4, then round 5. The ones done of the first three are the low bits of `FF0F6E`, and how many the upper half. Rounds 10 to 16 are
  the scenes of the ending.
- The code at 00F826 takes a round from DIP switch A when both players hold the third button at the map, but nothing goes there.
- **The players** are at `FF1478` and `FF1538`: `+02` which, `+03` lives, `+04` state (2 on its feet, 4 hurt), `+08`/`+0C` place (up is more),
  `+18` the frame shown, `+21` its box, `+23` the frames it cannot be hurt for, `+32`/`+56` vitality and the most of it, `+3C`/`+5B` the magic
  and how many are left, `+40` the sword's gauge, `+45` the luck a name brings (0138E6), `+47` how strong the sword is (0 to 7), `+B8` score
  (BCD, in tens), `+BC` name. 006D5C, 006D72 and 006D86 give one who joins the sword, magic and vitality for how far the game is: the port
  gives the same to a game that starts at a later round.
- **Who comes in** (001E28): each round has a list from 001FE2's table, a place in the round and what appears there. Seven lists of records
  of `60` bytes hold everything, by kind.
- **The camera** (00555A) follows the players by a list of places for each round (06EF08), with what happens at each: a wait, a climb
  by itself, an order to the back screen (005864). In the stage viewer the list goes on as the viewer passes, and only the camera's
  own moves are left out.
- **The hit tests** (0021E6): each thing tests itself, every other frame, against what its byte `+23` asks: the magic, the swords, the
  shields, the players. The boxes are at 067318: a middle and half a size, across and up, whichever way the thing faces.
- **Animations** (002006, 002034): steps of 8 bytes: a frame, a word of the game's own, what comes next (0 the step after, FD a routine is
  called, FE the end, anything else: elsewhere, by the address after it) and the time. **A frame**: how its tiles are laid out (002CEA's five
  ways), where they begin (066D18), how many, its box, its attributes, the tiles.
- **Colours**: each round's 32 sets for the objects are where 05AAEE's table says.
- **Sound**: requests go through 000ADC. The table is at 1106 of the sound ROM; the music is the numbers below 20.

## What the port adds

Straight to the title, start at a round, the cheats, the Board page, the music's names, the ranking kept, and the toolkit's `beat/`: score
attack, attract mode, the stage viewer, the model viewer, the hit boxes.

The game names none of those the twins fight: the model viewer's names are descriptions.

## Checks

On Windows, with `movies/ladder.txt` (two players through all the rounds to the ending, and on into the next game: 134,000 frames, with the
cheats) and `movies/versus.txt` (two players without them, as far as the winged turtle: 40,000 frames):

- `make check` (its script) over the ladder and 12,000 frames of the other: the translated code does what the interpreter does, frame by
  frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 189 million blocks of the 68000's code and 64 million of the Z80's, each beside the
  interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over the whole of both movies: every line of the native picture that is compared is the board's.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was.
- The ranking kept: a second session shows the first one's scores.
- Every round in the stage viewer and started at, every part of the show by itself and every model looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
