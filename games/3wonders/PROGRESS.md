# Three Wonders: progress

## How it is made

- **The ROM set**: `3wonders` (CPS-1, World 910520). Every file's CRC32 is MAME's. A horizontal picture, a 68000 at 10 MHz, a CPS-B-21 with
  settings of its own (its registers' places, its identity and its multiplier, which the program asks for sums now and then), and Capcom's
  sound driver of the classic board (version 4.25; translated, not rewritten).
- **Other sets**: `3wondersr1` (World 910513), `3wondersu` (USA) and the Japanese *Wonder 3* are other programs, and are not taken.
- In the toolkit, `beat/` lets a board of several games keep a best score for each in score attack (`scoreOf`), and a game say how far above
  its feet the model viewer's larger sizes centre a character (`largeLift`): these are small. Every other game keeps what it had.

## What is known of the game (src/wonders.h has the names)

One program holds the three games. `A5 = FF8000`, with variables on both sides of it, and a small system of tasks: 0008A2 begins one (D0 its
place, A0 its code), 0008C0 waits D0 frames, 0008A8 ends one's own, 0008AE another.

- **The switches** are read into variables each frame (006C1A). The board's test mode (C:7, with free play) has the players of all three
  games harmed by nothing, which "Invincibility" is made of.
- **The show** (006D92), over and over: the opening (006DB0: the three games' pictures and the title), a demonstration of one of the games
  with its story (007468), and its ranking (007868).
- **The choice of a game** (004072): the cursor is at `FF0F0D`. The game chosen is `FF0DDE`: 0 Midnight Wanderers, 1 Chariot, 2 Don't Pull;
  each is a task of its own (004F66, 02A6FE, 005342), by its step `FF0D12`: 4 a stage begins, 8 played, C over.
- **A game**: the stage `FF0DC9` (Don't Pull's round: `FF0E54`, 32 of them; `FF0E6C` is 1 from the seventeenth on), the lives left `FF0DE7`,
  the scores `FF0DD2` (decimal digits), the players in `FF0D81`.
- **What is on a stage** is in records of `A0` bytes, of one shape in the three games; the players are at `FF17BA` and `FF185A`: `+00` there
  (81: nothing touches it), `+02` what it is, `+0A` its colours, `+0B` turned round, `+10` state, `+18` the harm it does, `+1A` the harm it
  has taken, `+1E` whether its place is on the stage or in the picture, `+20`/`+24` place (up is more), `+28` its picture. Chariot's players
  have how long the tail is at `+80` and the wings at `+88`.
- **The camera** is at `FF135A` (place at `+20`/`+24`); with `+64` set it goes by itself, at the speed at `+48`/`+4C`.
- **The hit tests**: Midnight Wanderers has two routines for them all, 06D3F4 and 06D422, and tables of boxes by the picture's numbers `+0E`
  and `+0F`: a middle and half a size. Chariot keeps one box in each record at `+34` (a corner and a size), and its largest enemies are a
  shape of 16 by 16 squares. Don't Pull goes by how far apart two things are (07A2F4, 07A8D8).
- **Animations** are all kept one way: a table of words to where each begins, and steps of four bytes (062254 begins one, 06225C goes on).
- **Sound**: the table of songs is at 1106 of the sound ROM.

## What the port adds

Free play (the board's own), straight to the title, a start at any stage of each game, the cheats, the Board page, the music's names, the
three rankings kept, and the toolkit's `beat/`: score attack, attract mode by its parts, the stage viewer, the model viewer, the hit boxes.

In the **viewers** the game is chosen for the player and its stage put in as the game is set up. Nothing but the scenery has its turn (in
the model viewer, and the player). Midnight Wanderers' camera is sent along the stage at its own speed, which has the scenery coming in
drawn; it goes along the stage's beginning, not through the places further on that the game goes to by a door or a ride. Chariot's goes by
itself, as in the game.

In the **model viewer** an animation is shown on the record of player 2, who is not in, by each game's own drawing.

## Checks

On Windows, with four movies: `movies/ladder.txt` (Chariot, one player through its seven stages to the ending and on into the show: 97,000
frames), `movies/wanderers.txt` (Midnight Wanderers, the five stages to the ending: 302,000 frames), `movies/dont_pull.txt` (Don't Pull, the
thirty-two rounds to the ending: 285,000 frames), all three with free play, invincibility, infinite lives and full power, and
`movies/versus.txt` (Midnight Wanderers, two players together without the cheats: 20,000 frames):

- `make check` (its script) over the whole ladder, 60,000 frames of each of the other two games' movies and 12,000 of the two players': the
  translated code does what the interpreter does, frame by frame, and two runs are alike.
- `make check-blocks` over 60,000 frames of the ladder: 214 million blocks of the 68000's code and 64 million of the Z80's, each beside
  the interpreter.
- `make check-release` over 50,000 frames of the ladder.
- `make check-rollback`, `check-rewind` and `check-run-ahead` over 6,000 frames, and `check-online` over 3,000 (two copies on one machine).
- `--video check` over the ladder, whole, 60,000 frames of the other two games' and the two players' movie: every line of the native picture
  that is compared is the board's.
- `tools/check_model_viewer.sh`: the six heroes go through all their animations.
- With every feature off, the same as a build without these sources (9,000 frames of the show, and of the two players' movie).
- Straight to the title gives the same game as the whole start; a saved state goes on as it was; the rankings are kept from one session to
  the next.
- Every stage in the stage viewer, every part of the show by itself, a start in each game and the hit boxes looked at in pictures.

## Not checked by a person

- A play from start to end by hand, the sound by ear, the launcher's pages.
- macOS and Linux.
