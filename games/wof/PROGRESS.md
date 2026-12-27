# Warriors of Fate: progress

## How it is made (2026-12-11)

- **The ROM set** `wof` (World 921031, revision C, the parent set). No key file; the PAL dumps in the set are not read.
  A merged set (MAME's, with `wofr1`, `wofu`, `wofj`, `wofa` and the bootlegs in folders of their own) is read too: the
  World release's files are at its top.
- **The board**: a CPS-1 with QSound (`board = cps1`), as Cadillacs and Dinosaurs'. Its CPS-B-21 is set up as MAME's
  table of the chips has it for this game (QS1): layer control at 22, priority masks 24 26 28 2A, palette control 2C,
  layer enable bits 10 08 04, no ID register. Its graphics PAL (TK263B) is Cadillacs and Dinosaurs' CD63B: two banks
  of 0x8000 tiles, every kind of tile in each, so no `gfx_map`. The program is two ROMs of words (`tk2e_23c.8f`,
  `tk2e_22c.7f`), the graphics two rows of four.
- **The sound program** (`tk2_qa.5k`): its first 32 KB are enciphered (Kabuki); `machine/kabuki.cpp` works the key
  out from the program's first instructions, as for Cadillacs and Dinosaurs. It is Capcom's QSound driver, the same
  layout as Cadillacs and Dinosaurs': its table of songs at 0x8006, 0x15A of them.
- **The video library** (docs/NATIVE_VIDEO.md): `video_writes` is every `move` or `clr` to a CPS-A register, or to the
  CPS-B's layer control, priority masks or palette control, in the listing (36 instructions). A census of 12,000 frames
  of made-up play (`CPS2RECOMP_VIDEO_CENSUS`) saw those and one more, 0075E2's write to 800140 at the start, which is
  no video register. Without the list the picture drawn from the game's side is black. `--video check` over 4,000
  frames: every palette upload, object list, line and picture the same from both sides.
- **Translated code**: `make explore` with no cheats found 56,014 instructions; again with the cheats, 2 entries more:
  round 1 is long, and made-up play is still in it after 40,000 frames. Made-up play from each of the 14 parts (Start
  at stage, four seeds each, 40,000 frames) found 1,068 entries more: 61,054 instructions (33 left to the interpreter,
  26 of them data a guess took for code). The sound program is all translated (2,204 instructions). The video_writes
  were looked for again in the larger listing: the same 36.

## What is known of the game (wof.h has the names)

A5 is FF8000.

- **Coins**: three chute records of 0x10 bytes at A5-1D12 (FF62EE; 006C62 walks them), credits at +9.
- **Settings**: the settings memory is 0x80 bytes, read a byte at a time (0108E8) into A5-7F24 (FF00DC). Its first
  eight bytes are a signature (0106E8 checks them against 010B02, and writes 010B02's defaults when they differ); the
  rest of the 0x80 is filler from that table. 01070C copies bytes 8-10 into the variables the game plays by, and the
  coin set-up (010756-0107D8) works the rest out from them. The test menu's System Configuration page (05E336) shows
  them; its words are in tables of text from 05E6B6, and the page was seen with a new board's values:
  - +08 coin mode (0 1 coin 1 credit ... 8 "2 coins start, 1 coin continue", 9 FREE PLAY; A5-1C4F)
  - +09 continue (on; A5-1C4C), +0A demo sound (off; A5-1C4D), +0B monitor flip (off; A5-1C55), +0C sound (QSound)
  - +0D play mode (0 three players with three chutes, 1 three with one, 2 two with one; A5-1C4E): the coin set-up
    sets A5-1C46 (three players) and A5-1C44 (a chute each) from 0107EE's table
  - +0E difficulty (0-7, 3 normal; A5-1C50), +0F number of players, lives on Start and on a continue (0-7, 1 "start 2
    continue 2"; A5-1C48: 010804's table), +10 extend (0 none, 1 100,000, 2 300,000, 3 four scores; A5-1C57)
  - Coin mode 9 has the coin set-up set the game's own free play (A5-1C5A, `st`) and clear a chute each.
- **The game's step**, A5-1CDE (word; jump table at 00AD8E): 0 a game begins (00ADB6), 4 a stage's start (00AE90), 8
  it is played (00AEC6), 0C a stage's end, 10 the ending, 14 a stage's scene (set by the stage objects' own scripts, 19
  places from 00FA80 on: the stage under its round's banner among them), 1C the clock run out.
- **The stage**, A5-78 (byte, 0-0D): 00AE3A-00AE48 set it as a game begins (from a byte of the board's that is 0, and
  the game takes it as it is when it is); 00B01C steps it on; past 0D, the ending. Started at each (`start_stage`) and
  looked at: 0 round 1, 1 round 2, 2 the feast and the eating contest, 3 round 3, 4 its second half (the hall, the
  assassins), 5 the scene after it and round 4, 6 round 5, 7 its second half (the villagers), 8 round 6, 9 the training
  dummies, 0A round 7, 0B the Red Cliffs' fire and round 8, 0C round 9, 0D the last fight with Akkila-Orkhan. No byte
  of memory that follows the round's number was found across the 14 starts: the banner seems to take it from the stage.
- **The clock**: A5+1B2 seconds (byte, binary) and A5+1B3 a fraction below them, 4 taken from the word every frame
  (011EF6) while the step is 8; A5+1B4 minutes. Shown when a player comes in. Infinite time keeps the fraction at FC.
- **Players**: three records of 0xE0 from A5+3E1C (FFBE1C, FFBEFC, FFBFDC: 002112 starts them). +00 in play (1),
  +20 the character, +22 the player's number, +82 health (word, 0x68 full: 05ACC4 as a life begins; below 0 as it is
  lost). Lives are a byte each from A5-65 (FF7F9B; 003038 shows them less one by the name: 2 a new game's), scores BCD
  longs from A5-74 (002FDA).
- **The ranking** (the score ranking shown after a game over, from 00CA90): ten entries of eight bytes at A5-800
  (FF7800: the score, a BCD long, then the name's letters and the character), a pointer to each place's entry before
  them at A5-828 (ten longs), and the high score shown in play at A5-1C2C (raised at 000DF0 as a score passes it).
  006BF4 makes them from 006C12 as the board starts: 100,000 down to 10,000. `score_table` keeps the three (CRC
  78f21ce3, the same through 20,000 frames of attract mode). The attract show's "Character ranking" is not drawn from
  it.
- **The board's start** (006AA2): the version's screen and a wait of 0x78 frames (006B78), the warning (006B98) and a
  wait of 0xB4 (006B9E), then the attract show's task (006BC6). Straight to the title leaves out the two waits.

## What the sources add (src/)

- **Free play**: the game's own (A5-1C5A set, a chute each cleared) every frame; off, the game's own put back from the
  coin mode. `board_free_play` (game.cfg) makes the menu's Free play the settings memory's coin mode 9, so the test menu
  shows it and the two stay one.
- **Straight to the title**: the board's start runs unseen (`SetFastForward`) from its first frame to the attract
  show's start (a hook at 006BC6), as online play expects: `Port::OnlineSkipIntro` steps the board while it is on,
  and the match begins at the title. Hooks on the two waits (006B78, 006B9E) go on past them, so the title fades in at
  frame 120 where it was at 500. (Skipping the waits alone, the match began at frame 1, and its replay without the
  network came apart from it at frame 89.)
- **Start at stage**: a hook at 00AE50, as the stage has been set, puts the choice in.
- **Cheats**: health back to 0x68, lives to 2 and the clock's fraction held, every frame while the step is 8.
- **The Board page**: the choices are put in the variables before the coin set-up (a hook at 010756) and every frame
  but while the test switch is held; a game's start (00ADB6) runs the coin set-up again when any is chosen, as The
  Punisher's do.
- **Music**: the pieces heard in attract mode with its sound and from the start of each part of the game.
- **The menu's modes** (beat/beat.h; modes.cpp, viewer.cpp). While one is on, free play, the cheats, Start at stage and
  straight to the title are left out (ChoicesLeftOut), and the Board page puts the demo sound on in attract mode and
  continue off in score attack.
  - *Attract mode*: the show is a task (009E6C) going round a loop (009EC8): a frame's wait, the story (00A1AA), then
    three times the title (009F1A), a demonstration (00A058: the game's own task, 00AD64, with no credit; A5-1C5E counts
    them and picks the round), the score ranking (00A13A), the character ranking (00A5B4) and the profiles (00A60C).
    A part not wanted returns as it is called; the loop's wait keeps the show from going round with no frame passing.
  - *Score attack*: a credit in player 1's chute (FF62F7); a game is on while A5-1C56 is set (006ECE as a credit's game
    starts, cleared at its game over, 00B9F0: the demonstrations never set it); the score is player 1's BCD long.
  - *Stage viewer*: a game begun unseen at the part (the stage byte, as Start at stage puts it), the camera the viewer's
    once it is played. Each scroll screen has a record of 0x200 bytes from A5-578 (the near screen's, then the far
    screen's at A5-478): +04 across, +08 up and down, +70 and +72 where it was, +9A and +9C the most and least across.
    Every frame 0186AC keeps where it was, moves it after the players three pixels at most (01882C across, 018728 up
    and down), and draws what it crossed: a column at 01890E (right) or 018974 (left), a row at 0189D2 (down) or 018A30
    (up). While viewing, a hook there gives the near screen the viewer's place instead, a step a frame, and goes on to
    the drawing; the far screen is moved by each part's script after it, at its own rate. (Putting the camera's place in
    from outside, the routine pulled it back to the players each frame and drew half the columns.) Each part's way is
    where the camera went in made-up play from its start (30,000 frames, the cheats on; 80,000 for rounds 7 to 9),
    looked at along its length.
  - *Other places*: round 7 goes on to a second and a third ship (the same layout further across, another set of
    tiles), the hold (by the block's set, +6C, the far screen another layout) and up out of it; round 8 from its bridge
    (y 528) to the ground (y 0, 0-848) and on (1280-1485); round 9 from its first place (y 512) to the forest (y 208,
    other blocks and tiles, to 3968, the camera up and down along it). The game jumps the camera there with another
    set of tiles (+84, +A4, +6C; the far screen's +80, +84), layer control and priority masks (A5-1C68 to A5-1C62) and
    the scroll screens' palettes (A5-57, from the tables at AAD5A and AFD92). Each is a stage of the viewer's own: the
    part begun as for its first place, then those set as the game had them on arriving (from the made-up play), the
    far screen's +9E and +A0 (it follows the near one by how far it went since, 018F96: else the jump pulled it off),
    the near screen drawn whole by 018BD2 (as a part starts), the far one by 01937E on the next frame, and the palettes
    by 0078B8 on the next (at full brightness). Without the layers the near screen was left out; without the
    palettes it was the first place's colours.
  - *The bonus rounds* are one screen each, at step 18 (the eating contest) and 20 (the training; 24 in a game of one,
    the viewer's), each with its own clock (the eating contest's in its record, 05B240: +2A seconds in BCD, +2B frames).
    While one is viewed the game's tasks are held: each that wakes from its wait (0866: registers kept, trap 3 asleep
    for d0's frames) goes back to sleep for a frame (00086C sent to 00086A), so nothing goes on and nothing ends, and the
    interrupts draw the screen and play the music. (The step's own routine waits in its own loop, so holding the step's
    dispatch, 00AD84, did nothing.) A one-place way gives the viewer's place as -1, so "arrived" is the viewer's own
    count of frames at the part.
  - *The last fight* is played at step 8, with its own clock at A5+1DE (seconds, binary), held at 60.
  - *Model viewer* (viewer.cpp): the five by their numbers (a player's +20: Portor, Kassar, Subutai, Kadan, Abaka, as
    the panel names them), in colours 1 to 5 (the number and one: from the object list of two games of three). The
    viewer's game is begun as the stage viewer's, with its character put at the select's cursor (+20, which 017E04
    sets up) until Attack takes it. A frame (00247C): a long, its picture (the six bytes before it to +6C); a long for
    +30, the move's (what it does on the frame; its top bit has 0024BE call the move's +64); a word, its time, whose top
    bit says a long follows, the next frame. Time 7FFF holds the frame for good; a +30 whose top bit is set ends the
    animation for the viewer; a picture starts with its kind, 4 to 24, and a time is under 0x100, which tells the
    end of an animation from what follows it. The animations: list A, the character's table (0025C8: the longs at
    0025DC by number, 17 of them, ten before where it points); list B, the rest: those made-up play started (every
    part, 20,000 frames, three seeds; a hook at 00247C on the players), and those the program points at from outside
    the animations (a long anywhere that is a frame nearest the character's known ones, not partway through one), 32
    to 41 each. Left out, those from 07F000 on: their pictures carry colours of their own (a move's effect played on
    the player's record), and the character was not drawn. A frame is put in as 00247C would, its time 7FFF and
    +30 left 0 (the move's data made the players' code go wrong), and the player kept standing on the ground (+28
    02000000, +0C 0): a jump's frames had the player's routine take it up, land, and a frame put on the landing's state
    crashed the game.
- **Widescreen** (widescreen.cpp, `widescreen`): 64 columns more on each side while a round is shown: played (step
  8), in a stage's scene (14), and as it begins (4) and ends (0C: the last blows, the tally) while the maps have the
  stage, or while what was painted in them is one stretch of it (round 3's first scene, after the contest, fades in with
  the camera's record cleared); not the stories' pictures and scenes between rounds, nor the bonus rounds' tallies. By
  steps 8 and 14 alone, the stage's first frames and its tally were 4:3. Once a round is over the maps also count as
  the stage's while the near screen has three in four of the tiles it had in play: round 3's street burns on the far
  screen, a frame of the fire at a time, and with the boss killed while it did the rest was 4:3.
  - *Play*: the sides are open, but with Invisible walls (`widescreen_walls`), which leaves the game's state as the
    board's. A player is kept 20 to 160 from the camera (001E62; 016414 in a scene): those bounds 64 further out, or,
    the picture moved over at a stage's end, as far as it goes. The enemies' bounds are worked out each frame (0184EA:
    the camera's record's +1E and +1C, 30 past the picture): as much further, inside the 80 left and 200 right of the
    camera that 0026DA puts everything back to. Nobody goes past the part's own ends (the record's +1A and +18, the
    camera's least and most): what is seen past them is scenery (in round 1 they stood on its rock, behind its tree).
    What the game tests for being on the screen is always a place from the camera with a margin, compared unsigned
    (001178, the actor drawn at all; 34 places in all: a blow's and a charge's reach, horses, things thrown), or an
    edge at a time: each takes the wide screen's. Left as they are: the sound's place from left to right (0059C0 on),
    and the thirds of the screen the enemies choose by (60 and 120). What the ground is (002824) is read from the
    16-pixel screen's map, which is painted from 20 left of the camera: further left, from the layout. The camera
    going right waits for the player farthest back at 32 from it (+AE, 018860 on; +AC going left): at the wide
    picture's edge instead, or anyone in the added columns held it.
  - *What comes in*: the game makes it just past the board's picture, in the wide one: the part's list (00F65E: an
    entry when the camera is at its place) and its waves (052D56, 052D7E: places from the camera). An entry is made as
    soon as the wide picture's edge comes to its place, if the camera may go to the entry's own, and an enemy made just
    past the board's edges is put as far past the wide ones. Before it, in round 1's made-up play 34 of 40 enemies were
    first seen standing in the picture; after it 3 of 45, all where the game has them (a pot, a drop from above).
    Round 9's onlookers across the bridge (001426's, 464 from the camera on the board) are made well outside too. One
    made further out starts at the y the ground would give it at its own place: the game puts some a little inside a
    wall's edge, and round 6's second, made where that wall ends on a slant, walked into it and stayed.
  - *The dialogue's box and portrait* (05544A, one actor) are objects and its words the text screen's, which does not
    move with the picture: its pieces (told at 05D166) are given the shift back.
  - *Objects*: an actor is kept from 40 columns left of the screen to 40 right of it (001178), but the object writer
    (05D896 on) drops each 16-pixel piece past the board's last column, 1C0, or left of the raster's first (an unsigned
    compare). The game still drops them: hooks on its eight `bhi`s (05D89A ... 05DB08) keep the pieces that fall in the
    picture on the side, each with the place in the list it would have had (its A4), for each of the game's two lists
    (900000 and 904000, the one not shown begun at 05D102), and the list the picture is made from has them put in at
    those places when the board takes it (Video's objectsTaken; the list told by its first entries). Letting the game
    write them, as at first, changed its video memory and its time: a match's record, replayed with widescreen where
    the match had none, came apart from frame 841 (`check_online.sh`), and the game's state differed with widescreen
    on and off. Now its state is the same either way (hashes without the picture, 6,000 frames, with three and with
    four; since the sides are open, with Invisible walls), and the pieces kept are in the save state (frames put back
    show the lists as they were).
    The characters' writer (05D950 on) draws blocks of pieces and has its own tests, a block from 1C0 on (05D976,
    05D9FE) or one whose right end is left of 30 (05D998, 05DA06): hooked the same way, each piece kept as the writer
    would have made it (its y below d4, the character's colour, flipped when facing left). A piece is in the picture
    by its column less the shift (the picture moves the objects left by it: Video::DrawObjectsCps1); taken the other
    way, the tests let nothing through where the picture was shifted (round 2's left end: an enemy's arm cut off). The
    characters' tables are the program's: read as work RAM at first, every character past the edge was drawn in pieces
    of other ones (horses above all).
  - *The scroll screens*: a screen's record's painter (018CB2 the 16-pixel one's, 0194D6 the 32-pixel one's, its record
    at A5-478) paints a column 200 ahead of the camera going right and only 20 behind going left, so a round played
    from right to left (round 6) has columns in its left side that the map kept from long before; and after a camera
    held at a fight is let go, some on the right. Each cell the painters paint (018E40, 019626: D3 the stage's x of the
    column, or of a row's first cell) is written down with the stage's column it holds and the layout it is of (its
    table, blocks and set), in the save state, and forgotten when the map is cleared (0077AC, 0077C2); an added tile
    is the map's when its cell holds the column wanted of the stage played, and the layout's when not (by the column
    alone, round 3's grass, left in the map, stood over round 4's roof). (Told by comparing the two at first, three
    tiles in four alike, it was wrong where the game had put much in the map, round 6's crowd and round 7's white
    boards, or where two places have the same floor: round 3's street had the doors 1024 further on at its left.) The
    layout's is taken as the painters take it: the record's +80, a table of blocks 256 pixels square (a word for each,
    by x bits 8-12 and ~y bits 8-9); +A4, the blocks, 8 by 8 cells of 32 pixels (the 32-pixel screen's, 4 by 4 of 64;
    a word for each); +84, the tiles' set, four tiles a cell (added as a signed word), or (the 16-pixel screen's, with
    +6C) the set by the block's number (018DAC); and A5-1C6D bit 5, the game's own change of every tile (018E4A).
    Round 6 changes its tiles' sets and the near screen's blocks on the way (00FF02), the camera near 2340, for the
    stage left of 2304. Where a round burns (round 3's street, round 7's ship) the 16-pixel screen has a place of its
    own on every line (the row scroll), 3 columns from its one at most: the same tiles. The game animates water and
    fire by changing the map's tiles: what it has changed in the board's columns is changed in the layout's too.
    Checked: the board's own columns' tiles, so taken, are the map's in all 12 parts but for those.
  - *What stands still at the sides*: the game animates the map where the board may show it, round 4's water to x 1023: a
    tile of the map still as painted, of those at another frame now, is shown at that frame; and one the board's picture
    has nowhere goes as far on as most of its eight (an animation goes by eight tiles, whatever their colours).
  - *An animation past the picture's edge* is told from the rest of its eight tiles only where all of those on the board
    have moved, by eights: from two of the crowd's tiles, the haystacks of rounds 5 and 6 were drawn with bits of a tent.
  - *Round 6's crowd on the hill* (0519F2) is put in the map 256 columns at a time as the board's picture comes to it,
    its last soldier nowhere in the layout: the sides have it from the actor's tables, and the map as it is painted.
  - *Round 8's floor giving way* (the camera at 3072, from 772 down): the way down is drawn for the board's picture
    alone; the sides are that picture mirrored at its edges.
  - *The part's area* (the camera's least and most across, the record's +1A and +18, changed as the part goes on): the
    picture stays in it, moved over at its ends, so that the enemies come in from outside it as on the board, and not
    out of scenery the board never shows or another place's. Three places are kept in more: round 4's raft, which has
    only water at its left (the players go to its right end, 972, past the 880 of the board, and the enemies); the
    roof after it, by an embankment whose art is cut off; and round 9's bridge, which turns to water 32 past the
    board's picture as it falls and no further. And short of a barrier the part's list has yet to make (its next entry
    at A5-138, kind 08, +20 1), held back by a lock of the camera before it: round 9's second is drawn in the scenery
    past the fight at 1424, and is solid from 1425 on. A scene that walks the players out past the part's right end
    (round 7's hall, 3200 from 3104) ends at the board's picture.
  - *The ground* (002824) is read from the near screen's map: past the board's picture on either side, from the layout
    where the map has not got it. With round 6's wrong blocks two enemies hung at the bounds and never came; in round 7's
    last room the ship's deck was in the map still, and the enemies walked through the wall.
  - *Put back* (0026A2): nobody goes past 80 left of the camera or 1FF right of it; that far past the wide picture here.
    At a stage's end the picture is moved over to just there, and one running away as the boss fell ran on the spot.
  - *Arrivals*: in some rounds' first scene the game keeps the players 55 past the board's edge (0163D6) while the camera
    comes to them: the picture ends where the board's does on that side till the round is played (round 7's stood on the
    water).
  - *Moving over* goes 4 columns a frame, at once only at a cut (the camera jumped, or the picture was not wide): in
    round 2, where the game puts another far screen in as the camera passes 2303, the picture jumped 49 columns. The
    shift is kept in the save state, as the play's bounds go by it.
  - *Ends*: left of a part's start (its camera begins at 0, 00B308) there is no layout; past a round's end both
    screens are blank (4800 and 1C00: looked for in the layout, the map having blanks where it is not painted yet, which
    moved round 6's picture over and back, and an animation's blank frame); and outside where the game is played the
    layout has a filler, two tiles one above the other all the way down (left of round 7's ship's first room,
    1152-1279; past rounds 1's and 6's ends). There the picture is moved over by the columns missing, as Captain
    Commando's is. (The camera's +9A and +9C, its most and least, are the fights' locks, not the stage's ends.)
- **Side art** (game.cfg): the title, the story's map and illustration (its text, on scroll 1, left out), the character
  ranking's five (its objects only, without the CAPCOM logo on scroll 1) and Portor on his horse, made by
  `--make-side-art` and looked at.

What the sources keep from one frame to the next is in the save state (the modes', and the viewer's way to its part and
the place it asks for); the rest is worked out each frame from the game's memory.

## Four players

The Board page's Players has "Four, one chute" and "Four, a chute each" (four*.cpp):

- The fourth's place in memory: its record and what it has for a game in the first three entries of the last pool of
  objects (FFF03C, kept out of the pool while four play is on), what outlives a game in FFFF3C-FFFFFF (four.h).
- Its controls, Start, coin chute and players' task (it joins at the title as the three do; the masks of who plays
  have its bit 3, given to the game as three bits wherever it takes one whole for a table's index).
- The opening's character select (four_select.cpp): its cursor (palette 92, a "4P" of its own: four_label.cpp adds the
  "4" tile), its choosing, joining during the select, the time running out.
- In a round: started (001D68), placed (four places with four), run each frame with its controls (019BA6), its health
  carried to the next round; the count of players in play kept to three (the stage's script and the enemies' tables).
- Its own entries of the tables of three by the place (four_tables.cpp): its panel's ring, score, lives, next life.
- The panels (four_panel.cpp): four of 12 columns along the top where the board has three of 16, each bar 10 tiles
  (a boss's along the bottom as the game has it, in two parts when its health is more than one's),
  the words of a panel (ready, continue, game over, the join screen's name and count) fitted to its 12 columns.
- The enemies (four_enemies.cpp): their targets (turn counters, the nearest, at random, by table, who hit them), what
  is in front and ahead, their attack loops; the rounds' ends, the scenes' walks and the checks of the three by name
  (four_rounds.cpp, four_scenes.cpp, four_checks.cpp). A scene's walkers still on their way are a bit each (016170: the
  record's +1E and +1F), the fourth's too: without it round 4's scenes went on before it was there, left it in the water,
  and the top of the play area (A5-4E2) then went up without end and took everyone off the screen. Its step is cleared
  with theirs, and in the six scenes that have them hop back and run out (0164E8) too: it ran at once there, past round
  7's pillar. And 0160EE, which the clearing of those not in a scene (0160D0) goes on to, is called by itself as each
  lands on round 4's roof: cleared there, the fourth was put back down at the raft.
- Asked whether anyone stands (0102F8), the fourth's answer sends the game to 0102FC, which comes back while A5+1AE or
  +1AD is set: not sent there then (round for ever, it froze before round 4).
- The round's tally (four_tally.cpp, 01691A on): each player's column its record's +D6, the four panels' with four;
  the loops of the three go on to the fourth, which is given the round's bonus and time; the tally's words fitted to
  12 columns, its numbers (six big digits) at a column's left.
- The eating contest (four_contest.cpp, 05A934 on): four seats under the panels (x 30, 90, F0, 150), the fourth's run,
  started and fed by its controls, the computer at a seat nobody plays; the judge, counts and results in four columns.
- The training dummies' round (four_versus.cpp): the fourth among those standing (A5+202), one left of four ends it,
  the fourth can win (A5+204) or stand at time up. Its controls are cleared as it begins, as the three's are (012BD0):
  it walked off by itself, as the scene before had it.
- The ending's line-up (00BD5E): four places when the fourth is among those lined up. The character ranking counts the
  fourth's pick as the others' (A5-1C98, 018182 and 00C1C6).
- The score ranking at a game over (four_rounds.cpp, 00C616 on): the fourth's own score put in (00C6E0 gives any place
  past the second the third's), its initials typed with its own controls in its panel, its entry marked 80 while it
  types (+7: the place plus one for the three, the character times 4 once typed, so a 4 would be Kassar's) and its own
  task moved on when a better score pushes its entry down (00C666). Checked with a game over that put the fourth's
  95,600 second, its initials and Kadan's picture with it.
- Its panel's words: the nine enemy and thing names longer than 10 letters shortened (AKKILA O., TEMUJIN K.,
  KUBLAI D., SAMURAI S., KIKUICHI, KUSANAGI, RITEN YARI, IRONHAMMER, PEKINGDUCK), the rest of the line cleared; words
  in the middle of their panel; CONTINUE (a picture of 16 columns) and any big word wider than 12 in small letters.
- The title (four_title.cpp): a chute each, four columns of 12 (words and credits), the fourth's from its own chute
  (a credit there alone lets the title go on); one chute, UP TO FOUR PLAYERS from four credits on.
- The "4P" (four_label.cpp): a purple of its own in the palette the board takes, moved to a palette no other object
  in the list has when another has 12 (which the select and each stage fill as they will).
- What a look through the whole program found (every routine that names the three's records or masks and had no
  hook): the camera (four_camera.cpp: the x and y it follows, of all four), a player's blow at the others and things
  in flight at the players (0091E2, 009C6C), a barrier holding players back (054990), a close blow by who is near
  (01D0B8), the enemies' director and span (0526DA, 052726), the rider's side, run and lane (04AE52 on), a free horse
  looking for a rider (020606), the scenes' controls, dismounting, keeping on screen, hurrying and waiting to stand
  (0162C0-0164D8), a walk that waited on the fourth forever (015A1A), a scripted scene (015F20), the cutscene after
  the training dummies (017598, 017B12-017B3E), the strip under the panels (000F42) and two walk-ins (014B96, 014BCE),
  the ending's figures (05BB88: its table read past its end with the fourth's bit) and heroes (05C64A).
- Its record's address in a register is FFFFF03C, as the game's own are (wof.h's InRegister), not FFF03C: the program
  compares them whole ("is this one me?": cmpa.w a0,a1, 0091FE and nine more), and with FFF03C every blow of the
  fourth's struck itself.
- The object list (four_label.cpp): the board shows 256 objects and the game leaves out an actor with more pieces than
  there is room for (A5-1C38); the fourth, drawn last, was not at the eating contest under its words and its totals.
  With four the room is 384, the rest of the list put after the board's 256 in the picture's. (05D798 makes the room
  left in D1 and then puts the picture's kind in its low byte alone, a jump by the word: the high one cleared.)
- Its cursor blinks by its "4P", the arrow alone left: the purple is the arrow's too.
- The ending's tally of the bosses each beat (four_bosses.cpp, 00D934 on): the fourth's kept as it beats them (its
  own list of 16, four.h), and with it taking part the tally in two halves of the game's lines for two (the first and
  second above, the third and fourth below), TOTAL and the totals four along the bottom in 12 columns, the fourth's
  counted into its score. The ending where each player is shown in turn (four_ending.cpp, 00D632: "4PLAYER" and its
  character after the third's), its figure kneeling in the throne room after the three's (05D024's script; at the end
  of their line, -20, 60), the names the emperor thanks (05BB20), each one's shout (054878), a scene's two
  characters nobody plays (014F54: with four taken the one left is both), the eating contest's empty seats cleared by
  12 columns (000AFA's E-10, the fourth's too).

Online, a match is for four people when the host's Players is at one of the two choices of four (board.cpp gives
Game::matchPlayers, which only the tag teams gave before, and Game::matchOwner: two at a machine are players 1 and 2, or
3 and 4), and for two with any other. Checked with `tools/check_online.sh` (3,600 frames, 50 ms late and one packet in
twenty lost, HOST_FEATURES=board_player_mode=5,widescreen): PEOPLE 2,2, then 2,1,1, then 1,2,1, then 1,1,1,1, and
2,2 from the eating contest, every machine and the record's replay the same; and 2,2 from round 4 for 5,400 frames,
its pictures looked at. Widescreen in a match of four is the host's for all (Game::hostsWidescreen), where the other
games' matches of more than two are 4:3; in a match of two it is as everywhere, only when both have it on (WIDESCREEN=1:0,
0:1 and 1:1, and 1:0 and 0:1 with four: the machines and the replay the same).

Checked: `tools/check.sh` (translated code against the interpreter, and two runs alike) with four in both choices and
with three: 8,000 frames from round 1; 5,000 through the eating contest; 9,600 to round 4's tally; 4,000 of the
training dummies; 12,000 through the last fight and the ending; and three players over the same rounds.
`tools/check_rollback.sh` with four (board_player_mode=4: 12,000 frames, 3,801 rollbacks, the same in all three
ways; 8,000 frames again after the widescreen change below). `tools/check_online.sh` (two machines, 3,000 frames;
4,800 with both machines in widescreen): the machines and the record's replay the same. Four with widescreen:
`check.sh` 8,000 frames from round 1 and 9,600 to round 4's tally, `check_online.sh` (board_player_mode=4, both
machines in widescreen, 4,000 frames), the game's state the same with widescreen on and off (6,000 frames; since the
sides are open, with Invisible walls); the panels
stay in the middle 384 columns, and the bonus rounds and scenes stay 4:3 as with three. Pictures of each along the
way.

## What was checked

- The modes, started as the menu does (`--keys 60:cattract_start`, `cscore_start`, `cviewer_start`): each attract mode
  choice's shows over 8,000 frames; score attack with one made-up player to its game over (free play, the cheats and
  continue out of the way, the best score, 67,350, kept in score_attack.txt, and the board's own game after it); the
  stage viewer on each part, medium and fast, pictures along each way. `tools/check.sh` with the stage viewer (round 4)
  and with score attack running, besides the plain one.

- `tools/check.sh` (what `make GAME=wof check` runs): translated code against the interpreter, and two runs alike, over
  12,000 frames from the board's start, and from round 5 and round 7 with free play, straight to the title and the
  cheats. (`make GAME=wof check` itself stops at check-common on this branch, whose recomp-common/ differs from its
  recorded copy.)
- `--video check` over 6,000 frames of made-up play: every palette upload, object list, line and picture the same from
  the game's side and the board's.
- `tools/check_rollback.sh` (`make GAME=wof check-rollback`): the same over 12,000 frames (2,718 rollbacks), three ways;
  again with a stage to start at and the Board page's choices (FEATURES=start_stage=6,board_lives=3,...).
- `tools/check_online.sh` (`make GAME=wof check-online`): host and join the same over 2,998 frames, and the match
  replayed without the network the same (compared by hand: the script's `diff <(...)` cannot read its pipes under
  MSYS2's sh started from PowerShell, so it says FAILED with no frame).

- Made-up play from each of the 14 parts (Start at stage, with free play and straight to the title), each seen at its
  start.
- The model viewer: Play all for each of the five over 40,000 frames (every animation, round and round); each
  animation of both lists by itself (choices 1-17 and 129 on: a list has 128), each picture looked at;
  `tools/check.sh` with it (Kassar and Portor, Play all, 8,000).
- The stage viewer's 21 stages, each started as the menu does (`--keys 60:cviewer_start`, fast), pictures along each
  way looked at; the bonus rounds held for 8,000 frames. The places it jumps to: the near screen's map the same as the
  layout in the board's columns (266 tiles), and the far screen's map the same as the game's own there. `tools/check.sh`
  with the viewer at round 8's second place and at the eating contest (6,000 frames each); and without it, from round 7
  (12,000), and `check_rollback.sh` (6,000), since the hook on the tasks' wait (00086C) is on every frame's way.
- Widescreen: made-up play from each of the 14 parts with it on, a picture every 1,500 frames to frame 15,000 (126),
  each looked at, and none with a run of 40 black pixels down any of its added columns; round 1 to its right end; the
  stage's layout taken as the painter takes it the same as the map in the board's own columns (266 tiles); work RAM
  the same with it on and off after 20,000 frames; `--video check` over 6,000 frames of round 6 with it on;
  `tools/check.sh` (20,000 frames from round 6), `check_rollback.sh` (FEATURES=widescreen, 12,000 frames) and
  `check_online.sh` (HOST_FEATURES and JOIN_FEATURES widescreen, 5,998 frames, its replay too), all the same.
- Widescreen with the sides open (2026-12-13): four made-up players from each of the 12 parts that are rounds, 24,000
  frames each: no freeze, the picture never moved over at once but at a cut and round 2's far screen (eased
  since: above), pictures of each looked at. With Invisible walls, and with widescreen off, the game's state as
  without it (9,000 frames from rounds 2 and 6). `tools/check.sh` (9,000 frames from rounds 4 and 6, four players),
  `check_rollback.sh` (8,000 from round 6, four players) and `check_online.sh` (4,000, both machines in widescreen,
  its replay too): all the same.
- Four made-up players pushing on from each of the 12 parts that are rounds, in widescreen (2026-12-13, 24,000 frames
  each): none held in a scene, nobody off the play area. Round 3's boss killed in 8 fights, the street burning in two,
  the tally wide in all; and one from a moment saved on the build before: 4:3 there, wide now. With all of it in: the
  14 parts again (15,000 frames each), three players' runs and Invisible walls' as before it, `tools/check.sh` (7,000
  frames from the eating contest and rounds 4 and 6), `check_rollback.sh` (8,000 from rounds 1, 3 and 4 and the eating
  contest, four players) and `check_online.sh` (3,000, both machines in widescreen, its replay too): all the same.
- Played by hand from round 1 to the ending with four in widescreen (2026-12-14), what was seen in them made to happen again and put
  right. After each change: made-up play from all 14 parts (6,000 frames), three players' state as before it, Invisible
  walls' as 4:3's (rounds 1, 4 and 6), `tools/check.sh` (three parts), `check_rollback.sh` with four (five
  parts, 8,000 frames), and `check_online.sh` (both machines in widescreen; PEOPLE 2,2 too): all the same.
- Seen in play and left, as the board does it: the shadows that blink after a boss, half of them gone in the tally (each
  is drawn on every other frame by the frames' count, A5-1CCC, and its place in the list, the count at half speed
  there, then stopped; the same with three); one thrown by a player beside a railing landing beyond it (round 8's, 24
  fights beside it each way: 11 times in 4:3, 11 in widescreen); round 9's stairs stood on for the 240 frames before the
  scene that takes them up; and the scenes' walks in front of what stands there.
- What widescreen costs: 0.6 ms a frame with its picture (1.4 ms without it, headless, over 6,000 frames of three parts).
- Free play with no coin; the settings memory's coin mode set to 9 with it and back to 0 without; the test menu's
  System Configuration page with it (FREE PLAY, and the rest as a new board has them).
- Infinite health, lives and time with player 1 standing among the enemies of round 1: health at 0x68, lives at 2
  through three deaths, the clock at 3:00.
- The ranking kept (Keep the ranking): one made-up player with free play and no continue, from a new board, to its
  game over: 65,900 went into the ranking, fifth on the game's Score ranking screen, and scores.bin was written. The
  board started again from that saves folder had the same table at frame 300 and at 9,000.
- The Board page: lives "3, continue 3" gave three lives each, "Two, one chute" two players, difficulty 7 the
  variable 7.
