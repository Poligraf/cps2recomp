# Battle Circuit: progress

## How it is made (2026-12-21)

- **The ROM set** `batcir` (Europe 970319, with `batcir.key`): seven program ROMs (3.5 MB of 68000 code and data), four
  graphics ROMs, two sound program ROMs and two sample ROMs, as MAME's current sets have them.
- **Other regions**: not added yet (the other sets of that date have program ROMs of their own; which differ only in
  words read as data is not looked at yet).
- **Translated code**: the toolkit as for any CPS-2 game; `make explore` found the code by made-up play (8,220
  entries), and check-blocks one more (087388). The sound program, Capcom's QSound driver, is translated too.
- **Four players, two buttons each** (Attack, Jump), on the board's usual lines.
- **Checked**: the translated code against the interpreter over 40,000 frames of `movies/ladder.txt` (one player, a
  coin, made-up play through the first stages, the shop and a continue) and two runs alike (`tools/check.sh`); every
  translated block beside the interpreter over 12,000 frames of it (`make check-blocks`); online play's frames run again
  (`make check-rollback`) and two machines over a bad connection (`make check-online`), with every feature on.

## What is known of the game (batcir.h has the names)

- A5 is FF8000.
- **The show**: a task of its own (021804), its part the word A5-27E0 (a step of four, the table at 021850), the part's
  own step A5-27DE; each part ends by stepping the part and clearing its step. Parts: 4 the ranking, 8 Capcom's notice,
  0C QSound's, 10 and 14 nothing on this set (they run only for A5-273C = 1, the region), 18 the story (the stolen disk
  and the bounty hunters), which ends on the title (0CEEB8 draws it, the logo by the region at 003DC4, held 210 frames);
  then demonstrations and the heroes' files: 1C, 24, 2C, 34, 3C, 44, 48 and 50 demonstrations, 20, 28, 38, 40 and 4C
  files, 30 the ranking again; after 54 the part is 0 for a frame and the show begins again at 4. Found with --trace over
  two loops, pictures of the parts, and the music each asks for (34 and 48 ask for 1C's, 1B).
- **Coins**: four chutes, a record of 0x10 bytes each from A5-2828 (+3 the coins counted towards a credit, +6 the coins a
  credit takes, +7 the credits they give); the credits are words of their own from A5-279E (one a chute, at most 9:
  00D9A4).
- **Settings**: the settings memory's record (A5-7F8C, FF0074; kept twice, at bytes 00 and 30 of the settings memory) is
  checked and copied by 013990 at the board's start, the copy ending at 013B7C (rts). Each variable was found by stepping
  its option in the test menu and comparing memory, and the values' names read from the test menu: record +1F the coin
  mode, doubled, to A5-2749 (00-10 one coin for one to nine credits, 12-20 two to nine coins a credit, 22 two to start
  and one to continue, 24 free play: it sets A5-275E, and the four chutes' coin words, A5-2822, -2812, -2802, -27F2,
  come from the table at 013D86, 0101 for free play); +26 the chute type to A5-273A (0 two players one chute, 1 two two
  single, 2 two two multi, 3 four one, 4 four two single, 5 four two multi, 6 four four single, 7 four four multi); +23
  continue to A5-2754; +21 the monitor to A5-2759; +22 demo sound to A5-2755; +24 the sound (1 stereo) to A5-2743; +25
  the language to A5-273B; +20 the difficulty to A5-2745 (0-7); +1C extra lives to A5-2747 (7 none); +1A the lives at the
  start and after a continue (the test menu's Number of players) to A5-2746. +1B, +1D and +1E go to A5-2739, -2738 and
  -2737, which the test menu does not show.
- **A game**: A5-26C7 the part it is in (0 none, the show's demonstrations too; 4 and 8 the choice of heroes, 0C playing);
  A5-275D the players in, a bit each.
- **The stage's LIMIT TIME**: minutes, BCD seconds and frames at A5-22AA, -22A9 and -22A8, counted down by 0035B8 each
  frame of play (found as the byte that went down a BCD step a second while a stage was played). Infinite time skips
  that routine.
- **Players**: four records of 0x140 from FF8268: +4E full health (0x48, 0x60 or 0x78, set by 00D41C), +82 health (a
  hit takes 0x0C off: 0049D0), +84 the bar shown, +C2 the score (BCD long, found by its value on the screen).
- **Sound**: the sound program's table of songs is at 9006 after a word of their number (0x59A). music.cpp names the
  fourteen heard so far, by where they were heard.

## Not done yet

- **Start at stage**, the **stage viewer** and the **model viewer**: the stages, the camera and the heroes' animations
  are not found yet.
- **The heroes** by number in a player's record; the shop: what it is paid with and what its upgrades change (an
  infinite money cheat waits for it).
- **The ranking** kept in the saves folder (game.cfg's score_table): its records are not found yet.
- **Other regions'** sets (USA, Japan, Asia) as other_set lines.
- Music not heard yet (most stages, the bosses, the ending) is not listed; the ending is not reached.
