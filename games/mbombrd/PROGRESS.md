# Muscle Bomber Duo: progress

## How it is made

- **The ROM set**: `mbombrd` (World 931206). No key file. The program is four byte-wide pairs joined with `+` and two files of words. The
  graphics and samples are Slam Masters' own files.
- **The board**: CPS-1 with QSound, as Slam Masters', with another CPS-B-21 (MAME's CPS_B_21_QS5).
- **The sources** are Slam Masters' (`sources = slammast`): this game was made from its program, and `family.h` says where the places
  they name are here. `tools/portmap.py` placed 59% of Slam Masters' instructions; `tools/places.py` found 11 of the 12 places, and the
  title's (00F5A0, the first step of the object that draws the logo) was found in the listing.

## What was checked

- `make check` (interpreter against translated code) over the ladder movie (40,000 frames, one player with the cheats) and the two-player
  one (12,000 frames, a team match to its end and game over); `check-blocks` (58 million blocks); `check-release` (40,000 frames);
  `check-rollback`; `check-online`; `--video gpu-check` over 4,000 frames; `--video check` over 9,000 frames of a two-player match.
- Free play, each cheat and the skip, each in a run of its own; the skip leaves the same states (3,000 frames).
- Slam Masters after its sources were shared: the same states as before over 8,000 frames, with the features and without.
- **Not checked**: the one-player game to its end, three and four players, the ending; the sound by ear; any play by hand.

## What is known of the game

As Slam Masters' (`../slammast/src/slammast.h`), at `family.h`'s places: the main step `FFCAD4` (13 is a match), players in `FFA008`, the
wrestlers `FF8FFE`, `200` apart (`+7C` health, full FF), the clock `FFA00C`-`0F`, free play `FFA239`.

## Widescreen

`src/widescreen.cpp` (2026-12-19), 64 columns more on each side, on every screen (its header has the places):

- **Matches** (the main step's 12-16, the attract show's too): the game paints each ring's floor and the crowd past the
  board's 384 columns, and its wrestlers are objects it keeps there (the CPS-1's object X read signed, `signedCps1X`).
- **The sides played in**: the game keeps each wrestler between 10 and 170 of its view (FF9FFC; 044F20, 045154,
  0452CE) and a held pair inside the same (0444A2); those bounds are 64 further out, and the camera's margins (0441D0,
  0430F8) 64 less.
- **The front corner posts** and the ropes from them to the ring's art are objects drawn only while the camera
  (FF8FF0) is near the ring's end (040374 under 150, 040400 from 1A0), and the ropes' shaking likewise (04048A,
  0404FC): 64 further each way, else the front ropes ended in mid air in the added columns. The board draws the
  posts only on steps 0 and D-10 (04034A); from the city card to the round called (8-C) its camera is at the ring's
  middle, where its picture shows neither, the wide one both: drawn there too (040350). The game stops making the
  city card's object list partway through it, and the entrance's first frames still show it, the screen black: the
  posts in it are taken off the picture while that list is shown.
- **The other screens**: their backgrounds are scroll 3 (32-pixel tiles), painted as wide as the board's picture and
  the game's blank tiles 2D00-2D0F past it; those are mirrored at the picture's edges (the tile as far inside, turned
  over). The city card is wide already.
- **The entrances** (steps 9-11, the camera panning the arena from 0 to 300 and back): scroll 2 holds the arena in three
  screens (90E000, 920000, 922000: the crowd's pictures, one a frame), its middle (90-3F0) painted once and its ends a
  column at a time, 8 before the camera or 188 past it (011C70, 011CCA; 26 columns at a scene's start, 011A86, 011AA6):
  64 further out, the middle's too (the arena is longer than the screen, so its ends share places with the middle's
  columns). The arena ends at 0 and 480 (the game's tables have black past them), so the camera stops 64 short of each
  end: where a scene starts it (d5 at 0115CC, 0116E8, 0117B4, 011852, 011908; 01FD0A), where it is moved (011CF2, 0 to
  2FF) and the pan's end (0224AC, 300). The light show there is placed in the arena to fill the board's picture: as the
  picture is drawn (`objectsTaken`, the game's state untouched) its beams (colour sets 0D, 13) are spread over the wide
  picture and its lasers (0E) drawn on along their slope to its edges, through the pan too (the beams going with the
  arena, from the end the camera is nearer). The menus' mirroring is off from the city card on (the arena's scroll 3
  holds the same blank tiles).
- **Wrestlers and the others at the sides**: the game queues a wrestler for drawing only while his place on the
  screen is within 20 to 1E0 (0432B2), the other characters and things likewise (074778: the lady running in, the
  animals), and shows a wrestler's arrow once he is outside the camera's 0 to 180 (044280): all 64 wider.
- **The ending** (step 17): its bars, its text's box and the credits' pages (the flags, the patterns between the
  names) are scroll 1, painted as wide as the board's picture; the map is as wide as the wide picture, so its other
  columns hold earlier pages (black blocks, strips of patterns). Those columns are drawn from the board's picture: a
  row whose four columns at the edge are one tile goes on with it to the picture's edge, any other has the columns 64
  further inside again (the patterns' 32-pixel pictures and the 64-pixel flags kept in step). While a page is wiped
  on or off within 64 of an edge, the sides show the wipe a second time.

Checked: the ladder's eight rings (an 80,000-frame one-player ladder, seeds 3 and 21, and a 60,000-frame one); the
wrestlers' places against the view in 844 samples of a match (with it: -48 to 432); the front posts at the ring's ends;
the title, ratings, profiles, select, versus, result, champion and city card; `--rollback-test` the same as without it
(8,000 frames); `--video check` and `gpu-check` (8,000 frames): every line from the records the board's; drawn at once,
a few frames where a screen's background is painted again during the frame (603, 604, 764...) differ in the added
columns; an entrance played out (its pan to both ends: the arena to its ends, no black; the lights across the picture)
and `gpu-check` over it; a four-player match, every wrestler within 40 past the board's picture drawn (101 samples); the
ending, reached by an auto player's ladder (seed 3, step 17 at frame 101,086, about 7,000 frames), `check` and
`gpu-check` over it: every line from the records the board's; drawn at once, 32 frames of the credits' wipes (the map
read as the frame ends).

## Next

- The Board page, the soundtrack's names and the modes: best made in Slam Masters' sources, for both games.
