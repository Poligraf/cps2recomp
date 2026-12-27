# Dungeons & Dragons: Shadow over Mystara: progress

## How it is made (2026-12-19)

- **The ROM set** `ddsomu` (USA 960619, the last revision, with `ddsomu.key`): eight program ROMs (4 MB of 68000 code
  and data), eight graphics ROMs, two sound program ROMs and two sample ROMs, as MAME's current sets have them.
- **Other regions**: `ddsomj` (Japan 960619) and `ddsoma` (Asia 960619) share this set's program ROMs but the first
  two; their deciphered programs differ from this set's in five words only, all read as data: the region (0000C2), the
  header's checksum (0000CA, 0000CC), a byte of a table read by the region (077B22, in the table at 077B1A) and a word
  no code reaches (04EE14). Those are game.cfg's online_words. The Europe set of that date, `ddsom`, has program ROMs
  05-10 of its own and is not one of them.
- **Translated code**: the toolkit as for any CPS-2 game. Little of the code is found by reading the program alone
  (11,852 instructions); `make explore` found the rest (163,733 instructions; 68 left to the interpreter, 63 of them data
  a guess took for code). The sound program, Capcom's QSound driver, is translated too (4,489 instructions).
- **Four players, four buttons each**: as Tower of Doom's (`board = cps2 four_buttons`: each player's fourth button
  on the top line of its byte, players 1 and 2 at 804000, players 3 and 4 at 804010).
- **Checked**: the translated code against the interpreter over 40,000 frames of `movies/ladder.txt` (one player,
  coins, made-up play through the first stages) and two runs alike (`tools/check.sh`); online play's frames run again
  (`make check-rollback`) and two machines over a bad connection (`make check-online`), with every feature on.

## What is known of the game (ddsom.h has the names)

- A5 is FF8000.
- **The show**: the first task the board starts (011B16) runs it from its loop at 0133FE, with a record at A5-7190
  (FF0E70): +0 2 once the board's start is over, +1 the part (a step of two, the table at 01345C), +2 the part's own
  step. Parts: 2 the story (the dragon's hoard, ending on the title), 4 and E the title then demonstrations and the
  characters' files, 6 the ranking, 8 QSound's notice, A demonstrations and files without the title, C the title over
  the moon, 10 the FBI's notice, 12 the parental advisory; then 2 again. The demonstrations begun straight from the
  board's start, without the story, show garbage for twenty seconds (the story sets the screen up): attract mode runs
  the story unseen when it is not wanted.
- **Coins**: four chutes, a record of 0x10 bytes each from A5+44E, the credits at +2 (at most 9).
- **Settings**: the settings memory's record (FF1D8E; kept twice, at bytes 00 and 30 of the settings memory) is copied
  by 02D164 (its rts 02D2D4: the board's start, and the first task's 011B4C and 011C88) to A5+1C coin mode (00-08 one
  coin for one to nine credits, 09-10 two to nine coins, 11 two to start one to continue, 12 free play), 1D the chute
  type (0-11: two players one chute, two two single, two two multi, three one, three two, three three single, three three
  multi, four one, four two single, four two multi, four four single, four four multi), 23 continue, 26 monitor (00090A),
  27 demo sound, 28 sound mode (00068E), 29, 73, 84, 85, 2A difficulty (0-7; 01F2C0) and 2B. From the coin mode it
  works out A5+1E (coins and credits, the table at 02D1E6) and A5+25 (free play), and the continue for 11; from the
  chute type A5+20 (players less two), 21 (the chutes) and 22 (multi), from the tables at 02D280 and 02D268. The Board
  page's choices go in at 02D2D4, with what is worked out from them.
- **A game**: A5+2C the part it is in (0 none, 4 the choice of characters, 8 a stage's start, 0C playing, 10 a boss
  beaten, 18 the words after a stage), the same for the show's demonstrations; A5+30 1 from a player's Start to the
  game over (the one byte 0 all through the show and set all through a game).
- **The stage's clock**: A5+54 (word, frames), counted up at 01C6AA each frame of play; HURRY UP and how long is left
  are worked out from it (found as the word that went up 500 while the countdown went from 00:45 to 00:37). Infinite
  time skips its count.
- **Players**: four records of 0x200 from A5+5DE: +00 0 out, 1 in the game, 2 while knocked about; +60 the most hit
  points, +62 hit points (word; +64 follows it slowly, the red of the bar); +110 experience (BCD long), +114 silver (BCD
  long).
- **The ranking**: ten records of 14 bytes from FF0FD0 (the level, the class, the name in six letters, the experience
  in BCD, the place), kept in the saves folder (game.cfg's score_table).
- **Sound**: the sound program's table of songs is at 9006 after a word of their number (0x490); its music is 53 of
  songs 01-3A. music.cpp names the thirteen heard so far, by where they were heard.

## Not done yet

- **Start at stage**, the **stage viewer** and the **model viewer**: the stages, the camera and the characters'
  animations are not found yet.
- **The characters** by number (a player's record), and the items and spells carried (an infinite items cheat).
- Music not heard yet (most stages, the bosses, the endings) is listed by number; the endings are not reached.
