# Dungeons & Dragons: Tower of Doom: progress

## How it is made (2026-12-19)

- **The ROM set** `ddtod` (Europe 940412, the parent set, with `ddtod.key`): five program ROMs (2.5 MB of 68000
  code and data), eight graphics ROMs, the sound program and two sample ROMs, as MAME's current sets have them.
- **Translated code**: the toolkit as for any CPS-2 game. `make explore` found the code (114,607 instructions; 64 left
  to the interpreter, 56 of them data a guess took for code); the sound program, Capcom's QSound driver, is translated
  too (2,208 instructions).
- **Four players, four buttons each**: Capcom's four-player cabinet (MAME's `cps2_4p4b`) has each player's fourth
  button on the top line of its byte: players 1 and 2 at 804000, players 3 and 4 at 804010. The toolkit's CPS-2 machine
  read players 3 and 4 there with three buttons, and nobody's fourth; `board = cps2 four_buttons` (machine/romset.h,
  Board::fourButtons) reads all four. The test menu's input test shows every line.
- **Checked**: the translated code against the interpreter over 40,000 frames of `movies/ladder.txt` (one player, a
  coin, made-up play through the first stages, the shop and the town) and two runs alike (`tools/check.sh`); online
  play's frames run again (`make check-rollback`) and two machines over a bad connection (`make check-online`), with
  every feature on.

## What is known of the game (ddtod.h has the names)

- A5 is FF8000.
- **The show**: the first task the board starts (02F554) runs it from its loop at 02F954, with a record at A5-707C
  (FF0F84): +0 2 once the board's start is over, +1 the part (a step of two, the table at 02F9E4), +2 the part's own
  step (0 while it sets itself up). Parts: 0 the warning and QSound's notice, 2 the EPA's, 4 E 12 16 22 the title, 6 10
  18 1E a demonstration, 8 1A 20 the ranking, A C 1C the map and the story, 14 the four characters' files; 24 begins it
  again (from 0, with its own step 2). The record stands still while a game is played.
- **Coins**: four chutes, a record of 0x10 bytes each from A5+588, made by 002936 from the settings when the show
  starts: +2 the credits (at most 9), +4/+5 the coins a credit and the credits they give (the table at 002A44), +8 free
  play, +9 4 for the coin setting 8, +C/+D the start mode's (the table at 002A3A), +F continue.
- **Settings**: the settings memory's record (FF0E6A, kept twice) is copied by 001274 to A5+3A coin (0-8), 3B
  continue, 3C free play (1 for the coin setting 9, which the test menu does not offer and 00137C puts back to 0), 3D
  monitor flip (000D58), 3E demo sound (1235DA drops the sounds asked for with no game on), 3F sound (000B66), 40 start
  mode (0 four players a chute each, 1 four one chute, 2 three a chute each, 3 three one chute, 4 two one chute), 41
  difficulty (0-7; also A5+7732) and the word A5+7A, the language (0404 English, 0505 Spanish, 0606 French, 0707
  German, 0808 Italian). Its rts, 0012B4, runs at the board's start and when the test menu is left (0012BC saves the
  menu's choices and copies them again): the Board page's choices go in there. The test menu works on a copy at FF1F2E.
- **Free play**: each chute's +8 set while the menu's Free play is on: the title says FREE PLAY, Start needs no
  credit, and the show goes on as with credits it would not.
- **A game**: A5+42 the part it is in (0 none, 4 the choice of characters, 8 the names and the night at the inn, 0C a
  stage's start, 10 playing, 14 the shop, 18 the game over, 24 a stage's results), the same for the show's
  demonstrations; A5+4B 1 from a player's Start to the game over, 0 in the demonstrations (A5+5F is 1 while any stage
  is played, a demonstration's too). A5+56 the stage's scene (set by each scene's code as it goes on).
- **The stage's clock**: A5+68 (word, frames), which the panel does not show: 047030 counts it down while a stage is
  played, and TIME OVER ends the players' game at 0 (found when made-up play with infinite health still lost its
  life). A5-6BCE is what it was set to at the stage's start (the tables at 038440 and 041800). Infinite time keeps it
  there.
- **Players**: four records of 0x100 from A5+6C8: +00 0 out, 1 in the game, 2 while knocked about; +03 the character
  (0 Fighter, 1 Cleric, 2 Elf, 3 Dwarf); +08 the place across, +10 up and down; +50 hit points (word), +52 the most;
  +80 experience (BCD long: 0C3790 adds an enemy's), +84 silver (BCD long), +88 the name, +90 the level.
- **The ranking**: thirty records of 16 bytes from FF1050 (the level, the class, the name in eight letters, the
  experience in BCD), kept in the saves folder (game.cfg's score_table).
- **Sound**: the sound program's table of songs is at 9006 after a word of their number (0x24E); its music is songs
  00-25. music.cpp names the twenty heard so far, by where they were heard.

## Not done yet

- **Start at stage**: the map branches (the players choose their way), and A5+56 is a scene rather than a stage:
  where a game is given its first scene, and which scenes begin the stages, are still to be found.
- **Stage viewer and model viewer**: the camera and the characters' animations are not found yet.
- **Other regions**: `ddtodj`, `ddtoda` and `ddtodh` are the same date as this set and likely the same code with
  another region; none has been checked, so none is listed. The USA's (`ddtodu`, 940125) is an earlier revision.
- Music not heard yet (most of the later stages, the ending) is listed by number; the endings are not reached.
- Items: the counts of what each player carries are not found yet (an infinite items cheat).
