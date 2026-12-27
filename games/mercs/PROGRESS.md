# Mercs: progress

## How it is made (2026-12-20)

- **The ROM set** `mercs` (World 900302, the parent set): four program ROMs in two pairs and a 512 KB word-wide one
  (1 MB of 68000 code and data), twelve graphics ROMs (four of 512 KB side by side, then eight of 128 KB joined a byte
  each), the sound program and two sample ROMs, as MAME's current sets have them. Nothing is enciphered.
- **The board**: a classic CPS-1 (no QSound), its 68000 at 10 MHz; its CPS-B-12 (layer control 2C, priority masks 2A 28
  26 24, palette control 22, its ID 0402 at 20, which the program checks as it starts and stops at if wrong: 0006F2);
  its graphics mapper the PAL O224B (two banks, 0x8000 and 0x4000 tiles); player 3 at 800176 (CPS-B 36, as MAME has it).
  The monitor stands on end (MAME's ROT270): `game.vertical`.
- **Other regions**: `mercsur1` (USA 900302) and `mercsj` (Japan 900302, *Senjou no Ookami II*, in eight byte-wide
  chips) are this program but for one word, the region (the `move.b #region,-0x7188(a5)` at 0010B2: 0x45 World, 0x41
  USA, 0x4A Japan): `other_set`, `region_at` and `online_words`. `mercsu` (USA 900608) is another program (234,471
  words differ).
- **Translated code**: the toolkit as for any classic CPS-1 game. `make explore` found the code, and the ladder movie and
  a run of three players with the same script (`make record`) added what made-up play does not reach, as it seldom goes
  up a stage (34,511 instructions; 11 left to the interpreter, 8 of them data a guess took for code); the sound program,
  Capcom's CPS-1 sound driver (YM2151 and OKI MSM6295), is translated too (1,599 instructions).
- **The video**: Capcom's video library, native in the toolkit, needs `video_writes`: every `move` to a CPS-A register
  or to CPS-B's layer control, priority masks or palette control (not the C-board's coin lockout at 800174). Without it
  the native picture stays black while the board's own (`--video board`) shows the game.
- **Checked**: the translated code against the interpreter over 40,000 frames of `movies/ladder.txt` (one player in free
  play with infinite health and time, a seeded script's input up through the first missions) and two runs alike
  (`tools/check.sh`); online play's frames run again (`make check-rollback`, also with four players:
  `FEATURES=board_player_mode=5`) and two machines over a bad connection (`make check-online`), with every feature on;
  a match of four at four machines (`HOST_FEATURES=board_player_mode=5,online_match_players=2 MACHINES=4`).

## What is known of the game (mercs.h has the names)

- A5 is FF8000; the variables are below it, at FF0xxx (`-0x7xxx(a5)`).
- **The board's start**: the program clears work RAM, checks the CPS-B's ID, reads bank A (coins: 000746; with "2
  coins to start" all slots are 1 coin 1 credit and A5-7187 is 0x88), bank B (difficulty to A5-7182 from the table at
  00FEAA; one slot, A5-710A 0x88; two players, A5-7109 0x88: three slots in the two players' mode stops at an error,
  001114) and bank C as it goes (the demo sound at 000A62 for every sound asked for with no game on; the flip at
  000520). It shows the warning a letter at a time.
- **Tasks**: the program runs a few tasks of its own: `trap #2` (00061E) waits d0 frames; `trap #1` (000606) starts one.
- **The show**: a plain loop of calls at 0013CA: the region's notice (the USA set's, 0013F4), the story and the three
  Mercs (00CA9E), the title (001454), a demonstration (00173A: two, mission 1's and mission 2's, in turn),
  the title, the ranking (001690), a demonstration, the title, the ranking, and round again (0013F0). Attract mode
  passes the calls of the parts not wanted.
- **Coins and credits**: the frame's interrupt (000408) counts each slot's coins (000668, records of 8 bytes from
  A5-71A0); each player's credits are a byte at FF0F5F, FF0F67 and FF0F6F (all player 1's with one slot). A5-7186
  is 0x80 from the first credit to the game over, and the interrupt reads the players' controls only then (0004B6).
- **Free play**: the board has none (nothing reads bank C's first three switches): a Start pressed with no credit is
  given one, and the game takes it as a coin's.
- **A game**: each player's state, A5-7185, -7184, -7183: 0 out, 0x40 being brought in (the helicopter), 0x80
  playing, 0x20 at the continue's countdown. A new game's set-up clears them and the stage (0020A4-0020B0).
- **The stage**: A5-7175, the seven missions 0-6, moved on at 008A92; the demonstrations put theirs in at 0017B4.
  "Start at mission" puts the one chosen in after the set-up has cleared it (0020E4).
- **The clock**: three digits at A5-7135 to -7133, set at a mission's start from the table at 008DCE by the mission
  (200, 200, 300, 200, 200, 300, 200 seconds) and counted down at 003A48 while the long at A5-7136 is not 0. At 0 the
  players' game ends. Infinite time passes the count (003A40 to 003A68).
- **Players**: records of 0xB0 bytes from FF1150 (FF1150, FF1200, FF12B0): +25 health (0x20 a new player's; 0059DC
  takes a hit off, from +58 while riding), +2C Mega Crashes (BCD, up to 99: 005E22 adds an item's), +31 the most health.
- **Scores**: eight digits, a byte each, the first the highest: FF0F78, FF0F80, FF0F88 (0029C4 adds the points from
  the table at 00FEDA); the best at FF0F70.
- **The ranking**: ten records of 16 bytes from FF0FD0 (the score's eight digits, the name in eight letters), with the
  best score: kept in the saves folder (game.cfg's score_table).
- **Sound**: the sound program's table of songs is at 1002 after a byte of their number (0x5A); its music is songs
  00-12, the sound effects from 22. The show's demonstrations play 02 and 03.

- **The camera**: the second scroll screen's record at A5-6F30 (FF10D0): its place across (up the upright picture) and
  up and down (across it) as 16.16 longs, and its speeds (+10, +12: 0x100 a pixel a frame). Its routine (023EF2, every
  frame from 004438) works the speeds out from the players, at most 3 pixels a frame and only the ways the stage allows
  (A5-6F18), then from 024186 adds them, runs the stage's own scrolling (by A5-7117: the third screen's, which in
  mission 1's canyon runs 0x180 ahead and moves half as much across) and keeps the place within the stage. 004E50 draws
  a row of the second screen as the camera crosses 16 pixels (the row behind when it goes back, unless A5-70FD); 004ED8
  the third's.
- **The stage viewer**: a game begun unseen at the mission (the stage put in at 0020E4), then the camera's speeds the
  viewer's at 023EF2. The game only ever scrolls on, and its stages' own scrolling is not undone going back (mission 1's
  third screen stays ahead): the viewer goes one way (beat.h's `oneWay`) and begins the mission again at its boss. Up
  and down move it too (a vertical game's way goes up its picture). The ways are the camera's places playing each
  mission to its boss; mission 7, the airfield, keeps the game's camera.
- **The Mercs' animations**: a player's +74 is the address of three tables (each player's own, the same pictures in his
  colours 0, 1, 2): walking (rows of eight frames, a direction each, a row a step, FFFF after), aiming (sixteen frames)
  and two more animations (FFFF after each). A frame is three words: its time (low byte), the picture (+0C, from tile
  2600) and the attributes (+0A: the block and colours). 0243D2 steps them (+22 the direction, +2A the step, +23 the
  time left); 005BD4 draws each object as one block from +2, +6 less half its size, and 02461A lists it unless +40's bit
  0 (a flicker); +27 draws it in colours 1F (a flash). Player 1 is Joseph Gibson (the headset on the panel), player 2
  Thomas Clarke, player 3 Howard Powell (the sunglasses).
- **The model viewer**: the Merc chosen's tables in player 1's record, his frames held by passing 0243D2, no flash or
  flicker; his object told by a frame's picture and block in his colours. The board's picture lies on its side, so the
  larger sizes centre him on his middle (beat.h's `largeLift` 0), not above his feet.

## The fourth player (src/four*.cpp)

The game is made for three: three records from FF1150, three states, three panels, and almost everything it does for
each written out three times by name. The fourth is the port's own, in RAM the game never writes (FF571E-FFE001: its
record at FFD000, its shots, its gun, its state and the rest from there, four.h), and nothing of it runs with three.

- **Its controls** at 800179 (game.cfg's `in34=36,38`, as Captain Commando's C-board has player 4), read where the
  third's are (0004C4-000518); its coin latched there and counted with the third slot's settings (002B44: none with one
  slot, as the board reads only the first's). **Joining**: on the screen before a game (0021B4: state 40, brought in
  once the mission's opening is over, A5-7181) or in a mission (002E20's steps for the third: its record from player 1's
  template with +4D 3, beside a player in play), and it can start a game alone (0022F2); two credits with "2 coins to
  start", as the others (002F42), and one to continue (0039F0); not once the last mission's boss is beaten (002EE4). A
  continue during a mission's opening or the scene between brings it in after them, as the three's wait (002F50). Its
  +4D 3: where the game takes a player's own by +4D (0 the first's, 1 the second's, else the third's), the fourth's are
  its own (four_own.cpp).
- **In play**: moved, animated and drawn after the third (004218, 0042E4, 02435C), its shots moved and checked against
  each enemy (004C64, 00549E: the shooter's bits C0), its points to its own score (0029C4), touched by enemies (005792,
  once past the game's own gates for a touch: 005534), followed by the camera (023F02), gone for by the enemies' every
  way of choosing (four_targets.cpp). The players keep each other from overlapping (006754, 0068AE: a fourth "other"),
  and every place that asks whether anyone is in play has the fourth's state or record ORed in (four_world.cpp,
  four_over.cpp): the continues, the clock, the enemies' shots, the time running out, the vehicles' "all aboard", the
  game over's wait.
- **The first mission's opening**: the helicopter (02BB3E) drops a figure for each player waiting (02BB7E, 02BBDA,
  02BC36: frames from 02CA82's lists by who waits), each landing and walking its own way to where the player is then put
  (007744's places, 0076DE). The fourth's: a figure of its own after the third's (02BC86: player 1's frames in its
  colours, one way further), and the fourth brought in where it stopped, with the three (0076DE, +66 0x88 as theirs).
- **Its continue and game over** (four_over.cpp): counted here (the three's are their tasks', 0038F0), from the
  interrupt while no one is in play (the play loop stands still then). Last out, the next of the three's tasks to wait
  (002EE4) or end (003568) runs its own game over (003486) as if it had been last. Its best score is kept at each
  continue; its name for the ranking (four_rank.cpp) is the game's entry's steps (007898) in its panel, put in by the
  game's own (007A9C, the third's name's place lent; 007D8E skips its two seconds' wait).
- **The panels** (four_panels.cpp): the text map copied each frame to 928000 with the panels' lines made four of 7 rows
  (the upright picture is 28), and the board given the copy (800102). The score on line 55 over the portrait (moved a
  line, so the port's tiles: a text tile's half is drawn by its line); the Mega Crash sign by its kind (+5A) and the
  bar's 6 rows made 5; the words (the game's 8-row pictures) a word a line, re-set from their letters as the graphics
  are read (a third graphics bank, `gfx_map`'s 800: text tiles F000-F3FF). The fourth's portrait is player 1's turned,
  its colours text palette 1F (its blues an army green); its tally points 1E. The screen before a game: four CREDIT
  lines and "1P,2P,3P OR 4P PUSH START" (its 4 the count's digit).
- **Its colours**: objects' palette 16, player 1's with his own blues made green each frame (not those the second's
  colours have too, as the rifle's) (a census of every mission's objects, 36,000 frames each from its start: 11, 15 and
  16 are never used; the bosses' are 1C-1E). The picture after the boss (the Merc with the most health, 008812: the
  fourth's when it has the most) is player 1's turned, its parts in 16 and 1C (the rifle's colours, 1 in the scene, kept
  and put back). The big pictures (this one and the story's card) have the green a little faded (FadedGreen).
- **From mission to mission** (four_mission.cpp): the tally's time bonus, Mega Crash bonus and vitality, the Mega
  Crashes made 3; hidden through the scene (008784) and placed beside the last of the three (008A9E), its gun hidden and
  back as theirs (0087AE, 008980). **The ending** (00E074): hidden as the three are, a fourth Merc walking to the plane
  (player 1's walk from the third's start, turned), or the one leading to the door when it has the most health (player
  1's, in green), and a countdown after.
- **The story's fourth card** (four_intro.cpp): the story (00CA9E) scrolls one way, run by two lists keyed on its place:
  the cards' (A5-7122, from 01FD8E: the scrolling stopped at 0x180, 0x300 and 0x480 for 00CECC, the card's number at
  A5+603A, its name objects' frames from 00D5CA, its words from 00D7FE) and the portraits' parts' (A5-7172, pages of
  0x100 from 01FB1A: Joseph Gibson's six at 0x218-0x2D0, 00D204 on). With four play both are copied to RAM with a card
  at 0x600 and the rest 0x180 later, Joseph Gibson's parts brought in again 0x480 on (their places through the picture's
  middle, 0x100 less, their blocks flipped, in 16 and 1C), and the background's rows past 0x600 those 0x180 before
  (00DF94, 00DFFC: the camouflage repeats every card), the fourth card's own turned too (each row of tiles the other
  way, each flipped: 00DFCC, 00E024; the picture shows the board's lines 16-239, so its middle is line 128). The name,
  CHARLIE over NASH, is made of the other names' letters as the graphics are read: object tiles 7A00 and 7B00 in the
  port's bank (`gfx_map`'s third: objects F400-F7FF).
- **Items**: its touch carries 4 in D7 (the three's 1-3, 0056EE), so an item's points and its Mega Crash's sign are its
  own (005D3E, 005E14, 005E84).
- **The count of those who joined** (A5-7176: one more at each join, 00312A, one fewer as one goes to its continue,
  00341A) indexes tables of four: the harm a hit does (005A5E), the enemies' strength and number (005262, 043C20,
  049E60, 04C038, 04C070). With four in it would be 4, past them (into code: a hit took 0x41 more, any hit killed, and
  enemies read pointers past their tables, some never ending and the game slowed): it stays at most 3, a join past it
  kept aside (four.cpp, 003118) and taken back first when one leaves.
- **Its place when it joins** (four.cpp, PlaceBeside): 003138's four corners round a player in play (ground to walk, no
  one there, in the picture), written out: with none free the game's goes back 4 bytes past its caller's place, which a
  call from C++ cannot follow. The next player is tried then, and all again the next frame (002FF8).
- **A boss's bar** (four_panels.cpp): the game draws it on the text lines 52-51 under the portraits, where the four's
  portraits now reach: with four panels it is drawn two lines lower (a tile moved one line shows its other half) and 6
  rows to the left, beside the mission's clock.
- **The vehicles** (four_seat.cpp, four_world.cpp): the jeep (kind 0E: its driving frames are its own, 024F82) and the
  tank (kind 0F: it does not turn, its turret does) seat by count in a record of three riders (+68-+70) and three ENTER
  marks (+74-+7C), each mark gone as its seat is taken. The jeep keeps its three seats: with three in, the fourth walks
  (the jeep does not wait for it). The tank has a fourth seat, between its two riders standing at the back (02739C,
  0273E8: 0x18 back, 0x1A to each side), seated as its first side rider (+52 1) and put there each frame, before its
  shots are made (020312). The tank is boarded by touching it; its ENTER marks (+74-+7C) only show its seats: the
  fourth's is a copy of the first, midway between the sides' (+78, +7C) and 16 lower, made as the tank comes and shown
  with its own till its seat is taken. The vehicle's body counts as a mark (its +2C): touching a full one would hold a
  player still to be seated (005F00) and, as it could not be, for good (the jeep's driver could even drive onto it): a
  full tank with its fourth seat free seats it there, any other full vehicle is let alone (005EF4, 006006). Thrown out
  with the others when the tank is wrecked (02750E).

## Not done yet

- **The model viewer's other animations**: the vehicles' (+78) and the falls' (+7C) tables are not listed yet.
- **The music's names**: only the songs heard in the first missions are named; the others are named by number.
- **mercsu** (USA 900608): another program; a port of its own, or its differences, are still to be made.
