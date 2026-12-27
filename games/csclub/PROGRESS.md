# Capcom Sports Club: progress and map

The port of `csclub` (Capcom Sports Club, Europe 971017, CPS-2). This page is the map of the game: what is where in
its memory, its code and its ROM, and how each thing was found, so that it is not looked for again. The same addresses
are named in [src/csclub.h](src/csclub.h), which the sources use.

## Where it stands

- Builds and runs: 73,766 68000 instructions translated (5,400 entries from `make explore` and play), the sound
  program's 4,568, nothing left to the interpreter in a 4,000-frame run.
- **Sports** (`sports`, Game: `all` by default, `soccer`, `tennis`, `basketball`; [src/game.cpp](src/game.cpp)): one
  sport alone is a game of its own, by the same hooks for each (`OneSport()`): its boot title ("SMASH STARS", "DUNK
  STARS"), its logo on the title (the sport logo routine 0036C2's frames by its scripts at 003912: 1FBF6A, 1FC0D2,
  1FBDAA; their palettes by the table at 003782), its background and their colours (the map's from 01240E, the
  pattern's by 0124B8 from 007B54), its name said on the menu (E7-E9), the attract mode's previews of its sport alone
  (each loop's calls from soccer's to its own, then to where they end; on its logo only its own character, 025B92 past
  the others'), every demonstration and ranking its own, and the game select passed unseen with its place chosen.
  Kick Stars (`sports` = `soccer`) adds the markers' arrows; soccer's co-op, golden goal and Extra teams are features
  of their own (Game page), in soccer with All three too (`CoopOn()`, golden.cpp's `On()`: the sport soccer). Checked: each sport's boot, attract mode (6,000 frames) and Start through its mode and
  team select into a match.
- **Kick Stars** (`sports` = `soccer`; at first `soccer_only`, which had co-op, golden goal and the teams too): Kick
  Stars as a game of its own. The boot screen (after the memory test) reads "KICK STARS" over the version and region (its text
  written over the program ROM's data: eight copies of the line, one a region, from `0236F3`; each record a word, the
  row, the colour, the text with a space between letters, FE the next line, FF the end; the game's put back when off).
  The title's "PRESS 1P OR 2P START" is centred between "CAP'S MINISOCCER" and "CAPCOM" (6 pixels lower than its
  row): scroll 1's letters keep to 8-pixel rows, so its text (0x17, row byte `0247F3`) is written to row 0x1E, off the
  screen, and its letters drawn from there as objects at the head of the objects' list (`03C130`, hooked), from the
  port's tiles `FA00`-`FA3F` (scroll 1's letters `3320`-`335F`, made as the graphics load) in objects' palette 0x10.
  The title shows Kick Stars' logo in place of Capcom Sports Club's, on soccer's green background (pattern
  and map), without the three characters, the pieces that build the old logo or the "STARRING" line; it fades in from
  white in Kick Stars' colours, with no voice in the attract mode (neither EB at the flash nor the 40/60 voice). The menu
  (a coin in), silent on the board, says "Kick Stars!" (E7) in place of the 40/60 voice, then plays the attract mode's
  music (1) 75 frames later (both written into the sound queue: `QueueSound`; the wait is in the state). Start goes
  straight to the mode select: the game select chooses soccer by itself, and it and Kick Stars' logo screen are run
  unseen (`SetFastForward`, kept in the state). The mode select shows only Kick Stars' little logo (Capcom Sports Club's,
  bottom left, is passed over). The attract mode shows soccer alone ([src/attract.cpp](src/attract.cpp)): in each of its
  three loops the soccer preview only (its name, then Kick Stars' logo, which ends as basketball's did, the title
  next), soccer's demonstration and ranking (the board's second and third loops are tennis's and basketball's), and
  not the winnings of all three sports. The opening (Capcom Sports Club's bubbles) is as the board has it.
- **2P VS CPU** (Soccer co-op, `coop`, Game page, on in Enhanced; [src/coop.cpp](src/coop.cpp), the mode select in
  [src/select.cpp](src/select.cpp)):
  a third panel on the mode select (the 2P VS panel again, labelled "CO-OP", palettes 0x14-0x17 of its own), played as
  1P PLAY (the tournament) with player 2 on player 1's team. The port says which of team 0's characters each player
  controls (+02), in place of the game's switching for team 0: the one with the ball plays as usual, the other moves,
  volleys (B1) and switches (the fourth button: the teammate nearest the ball, never the other player's, the ball's
  holder or the keeper, nor the one he is on, the next nearest then; nothing while he has the ball). A pass by a player
  gives its receiver to the other player as it is kicked, so he runs onto it (the passer keeps his own). A CPU teammate
  who gets the ball otherwise (a loose ball, an interception) goes to the other player than the one who last had it;
  the keeper holding it, to the player nearer him. Nothing switches by itself while defending: the Switch button does. Kickoffs: the first of each match alternates (player 1 first), after a goal the player who did not
  last have the ball; the kicker on field player 4, the other player on 3 (the kickoff's pass goes to him). A pass (ground or lob) to the other player is aimed as it is kicked: at its own speed (kept),
  straight at where the receiver will be as it gets there (his place, and his run of the last frame that many frames on,
  as far as 2 seconds); on its way it turns after that point at most a degree a frame and 15 in all (then straight on),
  3 seconds at most, only the receiver of his team catching it, opponents intercepting as usual; past 3 seconds, or the
  receiver tackled, loose. (At first it was not aimed and turned up to 4 degrees a frame and 90 in all: a strange curve.)
  Over the six co-op movies (made-up play, the receiver's run changing often): 81 passes, 80 reaching the receiver
  (caught, trapped or volleyed), 1 intercepted. Markers: "1P" red, "2P" yellow (palette 0xA, palette
  8's blue ramp turned yellow on a gold box; at first 0x17, which a goal's celebration draws fans with, `00D314` into
  0x14-0x17 at `03EEBC`: one recoloured each frame, as did the screens before and after a match), "COM" blue. Player 2's Start during it is not a challenger: dropped before the frame while player 1 is in (the
  top right prompt's object takes it, `004C86`, and the co-op match was left for 2P VS's team select; `001EA2`'s join,
  hooked at first, is not the way it goes). A new game ends co-op left over from the one before, with every sport
  (`002700`: with All three, a 1P game after a co-op one kept it). All in integers (online).
  (Until 2026-12, a CPU teammate within 32 pixels of the ball for 1.5 seconds while defending was taken by the player
  farther from the ball, and Switch went to the teammate in the direction held, a 90-degree cone: both gone for the two
  simple rules above, the pass's relay and Switch's nearest to the ball. Save states: CSC3.)
  The team select's cursor (and the tournament's bracket, the same pieces in its blue) reads "CO-OP" in co-op, not
  "1P": its top-left piece (tile `5406`, 2 x 1, palette 0x0E: the tab, "1P" in pen 1 on a box of pen 0, rows 3-12)
  and the frame's top edge right of it (`5408`) copied by the port as the graphics load (tiles `FA80`-`FA82`, bank 0):
  the tab taken off (the frame's edge and inside drawn again where it was over them) and CO-OP drawn in 2-pixel
  strokes, 8 rows, a pixel of pen 0 round them (a box of it looked a black rectangle), its middle 8 pixels left of
  "1P"'s; swapped in the picture's copy of the object list only (the cursor is not drawn through `03C552`), so the
  game's memory is the same.
  In the name entry (`FF8B9E`, after a won match or once the game is over) player 2 has his coin only too: player 1
  names the team. Player 2's controls count in a match's play only (modes 0xC-0x14: kickoffs, play, goals): anywhere else while co-op is
  on (team select, the screens before a match, RESULT, TRY AGAIN, EXTEND PLAY; player 1 in, or his TRY AGAIN up) only
  his coin goes in, his stick and buttons cleared before the frame (`CoopBeforeFrame`); his "PRESS START" prompt is
  hidden at TRY AGAIN too. Once the game is over, his Start begins a game of his own. Checked by movies: player 2
  mashing Start, B1, B4 and the stick through the team select, the screens before the match, RESULT and TRY AGAIN
  changed nothing (identical hashes); his coin and his play in the match still count; player 1's TRY AGAIN continues
  in co-op.
  The tournament won, EXTEND PLAY's CONTINUE plays it again in co-op (its game select, `002700`, keeps co-op when the
  sports cleared, `FF8BA0`, still have soccer: a new game clears them, `001E12`). Player 2's controls pass (`FF8BDB`
  bit 1) in a match only: CONTINUE takes the players in from them (`00510A`: `move.b BDB,BDC`), and with them on it was
  a team select of player 1 against player 2 (then a match of the two, co-op off); `034262` takes whose controls a
  screen reads from them too (`BDB` - 1: 3 read `FF8B36`). Co-op's matches need player 1 in (`BDC` bit 0): after a game
  over co-op stays chosen till the next game, and the attract mode's demonstrations were played as co-op (team 0 with
  two "COM" markers, its characters switched by the port).
- **STAR locked** (Extra teams off, the board's rule; [src/teams.cpp](src/teams.cpp)): as on the board (`FF8BFA` 0: its unlock at `01293E` is
  by a date, `C1E` ≥ 1997, or `BA2` 3), STAR is not on the team select till beaten. The 1P tournament won with a goal
  difference of 15 or more over its three wins (`FF8CC2`, `0396E4`) gives the game's own bonus match: RESULT, name
  entry, the bracket (120 frames, `039370`), "HERE COMES NEW CHALLENGER!" (mode 0x1C, `FF8CD2` 2), EXTRA STAGE against
  STAR on the dirt pitch. Won (the fourth win, `FF8C9C` 4), STAR is unlocked till the game is quit (the port's state:
  save states, rollback and online alike). At first the port had it always there. Checked with test pokes (the goal
  difference and scores put in): the bonus match reached, won 3-0, EXTEND PLAY's team select with STAR; before it, the
  eight flags (left wraps to Brazil, four rights reach Spain, up and down between the rows). With Extra teams on,
  every sport's secret team is there from the start (`FF8BFA` set each frame), STAR in the 16-team layout's middle:
  the port's own lock in that layout went with it.
- **16 teams** (Extra teams, `extra_teams`, Game page; [src/teams.cpp](src/teams.cpp), [src/countries.cpp](src/countries.cpp),
  [src/flags.cpp](src/flags.cpp)): the team select's bottom row the game's eight and STAR (the nine-flag layout's
  places), a row above of seven more, over the bottom's middle seven places: the UK,
  the USA, China, Korea, Taiwan, Singapore, Australia (countries of the sports' list with a voice of their own). At first
  nine, with Portugal and the Netherlands (made in Russia's and Canada's data, which soccer never plays): taken out, the
  voice of each country's name being Russia's and Canada's. Every country of the sports' list has its name said (0x80 +
  the country, `006472`: each of 0x80-0x96 played alone into the sound queue, a distinct voice of about a second; 0x97
  none). Their makeover (kits, portraits, flags, an emblem, names, "Kick Stars!" said for them) was taken out of the
  sources with them. Left/right along a row, up/down between them; the team shown (portrait, name, type)
  and the countdown up a row; the plate under the flags one, a row taller (its top row up a row, two rows of stone the
  port makes from its tiles between). The 1P tournament: the player's team and seven drawn from the other fourteen (not STAR), by
  the game's random numbers. China's and the UK's kits and portraits made from Spain's colours (China Korea's skin and
  hair; the UK's flag, name and voice the game's); their types and strengths given; the USA's and the UK's names (the
  team select's, the score bar's, the VS screen's) spelled by the port "USA" and "UK". Kits too close in colour: team 1
  in its change kit. All of it written over the program ROM's data while Extra teams is on, the game's put back when
  off.
- **Debug radar** (`debug_radar`, Cheats; [src/cheats.cpp](src/cheats.cpp)): the developers' map of the pitch (a dot,
  numbered, for each player, the ball's, the pass's target marked), left behind a debug switch: `FF8B37` (read from
  `8040B0` each frame, `001522`) bit 4, set as the match's objects are about to be drawn (`03C14A`); `03C164` keeps the
  objects' list for it, `03CCFE` draws it.
- **Debug menu** (a command on the Cheats page; [src/cheats.cpp](src/cheats.cpp)): the developers' TEST MENU, 13 rows
  (INPUT, OUTPUT, SOUND & VOICE, COLOR, DOT CROSS HATCH, MEMORY CHECK, CHAR TEST, BLOCK TEST, SCROLL TEST, HIT MAKER, BALL
  TEST, SHOOT EDIT, EXIT) in place of the operator's 9: the test switch held 6 frames, and as test mode's task wakes
  (`028D66`, `FF8BE0` set) on at `02ADC2`. On the board: player 1's Shot held as test mode begins (`028D7E`), with
  `FF8C17` set or `FF8BA2` 1. Strings: the operator's by `0294F0` from the table `02DAFC`, the developers' by `02D848`
  from `02F202` (each: x, y, colour, the text, "/" a new line, FF the end).
- **Idle CPU team** (`idle_cpu`, Cheats; [src/cheats.cpp](src/cheats.cpp)): in play (mode 0x14) the field players of
  the team no human plays (its bit not in `FF8BDC`: the opponents of 1P PLAY and of 2P VS CPU; none in 2P VS) neither
  run (`04FF94`: their heading `+E2` none, 0xFF) nor take an AI move (`0502AA`: none). Their keeper plays, their
  kickoffs are taken (the game's forced kick), tackles take the ball from them as usual.
- **Infinite time** (`infinite_time`, Cheats; [src/cheats.cpp](src/cheats.cpp)): the match clock (`FF8C92`-`FF8C95`:
  minutes, tens, units, the second's frames) never ticks: its tick (`078230`; another sport's `1E1EDE`) goes straight
  to its drawing (`07828A`; `1E1FA6`). The match goes on till the player leaves it.
- **Golden goal** (Soccer golden goal, `golden_goal`, Game page, on in Enhanced; [src/golden.cpp](src/golden.cpp)): injury time is the game's, level or not (its
  step, `07830A`: `FF0AF0`, 0x4B0 at most from 0'00", and `FF8CD4`, the stoppages, counted down, the match over at
  `078318` as either runs out). Only if it runs out with the scores level does golden goal begin: injury time goes on
  (at `0783B8`, counting nothing), called GOLDEN GOAL, and the next goal wins. The game's stoppages are its goals' only
  (80-130 frames each, `03EE66` from the table at `03DAEA`): a goalless match has none, and went from 0'00" straight to
  golden goal; so with golden goal on injury time lasts 600 frames (10 seconds) at least (`FF8CD4` raised on its first
  frame). At first golden goal began at 0'00" whenever level, the game's injury time skipped. While it goes on, injury time's frames (`FF0AF0`) are kept at 0x7FFF;
  the scores no longer level, that says the goal was golden. Its celebration and GOAL wipe over, as `03EFDA` puts the
  kickoff's set up next (mode 0xC, step 0), the port puts play instead (mode 0x14, steps 0, the clock going:
  `FF8CAA` 2, as the kick sets it, `03EDC0`; `FF8BEF` 0) with `FF0AF0` 0x7FFE, and the clock's task ends the match at
  once, the game's own way (`078318`): RESULT (WIN/LOSE) next, no kickoff. (At first the kickoff was set up and
  taken at once, its waits, `FF070C`, cut, the kick forced, `03EDAC`, the match ending as play started: the ball back
  in the middle first. With only the mode put to play the clock stood still, `FF8CAA` 0, and the GOAL wipe stayed.) (The clock's task waits outside play, so the match can't end in the goal's celebration or the kickoff's
  set up; and the celebration is mode 0x10 running the kickoff's wait too, `03ED20`: the set up, 0xC, tells the
  kickoff's apart.) The label in the clock's place reads GOLDEN GOAL from then (INJURY TIME before it, as
  the game's), and so would the announcement across the screen (`0497C2`/`0497AA`; made at 0'01", before golden goal,
  so INJURY TIME now): the announcement's font has O, L, E, N (G, D, A drawn by the port as its letters are drawn: 5-pixel
  strokes, a 2-pixel outline, the L's colours by the row), the label's drawn whole at 7 pixels a letter (74 pixels: the
  game's 8 would make 83, more than the 80 between the scores), tiles `FF00`-`FF24`. Checked by a test bot: golden
  goals by either team (the match over about 270 frames after, a win on to the next match, a loss to TRY AGAIN), one
  37 seconds long (past the game's 20), an equaliser in the game's injury time going on to golden goal, a lead at
  0'00" (the game's injury time, as without it), off (a draw lost, as the game); three movies rolled back (identical).
  Since golden goal waits for injury time's end: level at 0'00" with 300 frames of stoppages (put in for the test),
  INJURY TIME for those 300 frames, then GOLDEN GOAL; without stoppages, GOLDEN GOAL at 0'00" at first, now INJURY
  TIME for 600 frames, then GOLDEN GOAL (checked: a goalless match with the CPU idle).
  (A cheat, `golden_goal`, at first, then Soccer only's own rule; a feature of its own since.)
- **Big heads** and **Giant ball** (`big_heads`, `giant_ball`, Cheats; [src/giants.cpp](src/giants.cpp)): only drawn
  (the game plays as it does). As the graphics load, every soccer character's frame (type 4, `21E000`-`22A000`: 1,627
  records, 1,497 with a head) is drawn whole, its head found (hair colours 13-14, the skin 9-12 joined to it within a
  head's size, each row's eyes and mouth between) and made twice as big about the chin; every ball frame
  (`21EAE0`-`21ED90`, types 0xC and 4: a 14-pixel ball) three times as big about its bottom. Cut into tiles (each
  once: about 5,700 for the heads) in the graphics' empty first bank from tile `0100`. As the draw routine has written a
  character's or the ball's pieces (`03C59A`), the big picture's go into the object list after them (on a CPS2 the
  list's later entries are in front: first, they went behind, the small head showing over the big one), placed, mirrored and coloured as `03C814` (a character's) or `03C6DE`/`03C67A` (the ball's) place theirs,
  the object budget (`FF8C70`) charged. The markers (`03C952`) are raised 20 pixels over
  the big heads (the game's own drawn by the port then: `03CE22`/`03CE2A` a player's, `03CE32`/`03CE3A` the CPU's).
- **Markers' arrows** (Kick Stars, every mode, and co-op; [src/markers.cpp](src/markers.cpp)): a player's arrow points the way
  his team scores (team 0 to the right, past x 0x500; team 1 to the left): co-op's player 2 "2P>". A player's character
  off the screen (the pitch is wider and taller) has his marker kept at the screen's edge nearest him, its arrow
  pointing his way (above or below only: the way he scores). On the screen, a player's marker that would go into the
  score's line (a character near the top: co-op's player 2 at every kickoff, his "2P" over the clock) is kept below it
  and drawn after his character (`03C59A`, in front of his head: before it, as the game draws markers, the head
  covered it; under his feet, the kicker in front of him did).
  The game calls `03C952` for every controlled character, on the screen or not (screen x from `+34` - 0x40, the list's
  y less 16 the screen's).
- **Widescreen** (`widescreen`, Display, the launcher's first page under Full screen; off unless switched on;
  [src/widescreen.cpp](src/widescreen.cpp)): the whole game in 16:9, 64 columns more on each side (`Video::wide`), with
  Kick Stars or without. Only the picture is wider: the camera and the players keep the board's bounds. The menus'
  backgrounds are patterns that go on past the board's edges, and their objects stay where the game puts them (the
  board's picture in the middle). The galaxy behind the titles (Capcom Sports Club's, Kick Stars') is painted only as
  wide as the board's picture, black beside it (the port's hole filling was tried: the black is painted, not the
  backdrop, and it smeared the QSound screen's text). In a match the game draws its characters, stands and crowd in the
  added columns too (it keeps an object far past the screen), and the pitch (scroll 3) and the stands at its ends
  (scroll 2) are painted there. Past the stage's ends they are not: the 16-pixel screen's map is 1024 pixels across
  (the camera's C0-340 plus the board's 384 columns) and wraps round to the other end's stand; basketball's courts have
  nothing past theirs. So within 64 of where the camera stops, the picture is moved over by the columns missing: the
  scroll screens and the objects, not those of the score's line (palettes 10-17: its flags, scores, clock, texts, the
  attract mode's logos, the goal's fans). The camera's record and its ends are taken from its routine each frame
  (`0400C4` soccer's, `196C4C` basketball's: A6), the place from the registers' values (`FF8B06`, `FF8B0E`) as the
  frame begins, which is what that frame's picture is drawn with; the routine is not run while a goal is celebrated, so
  a match counts as on for 240 frames after it last ran (in the state). Tennis's court is shown whole. The markers
  (markers.cpp) are kept at the wide picture's edges: so with widescreen a marker at the edge goes in the object list
  at another place (the only difference in the machine's state: work RAM the same, checked over 6,000 frames).
  Checked: shots of every screen (boot, title, attract mode's three loops with Kick Stars and without, the game and
  mode selects, team select, tournament, ranking, a soccer match at both ends and sliding frame by frame at 12 pixels
  a frame, the beach pitch's ends in the demonstration, basketball's court at its end, tennis); `check-rollback` (it
  has widescreen on) and a 6,000-frame rollback test of a 1P match in widescreen (identical).
- **Widescreen, more** ([src/widescreen.cpp](src/widescreen.cpp)): the wipe between screens (routine 040B9A's 42
  panels, palette 0x0F: its left and right columns drawn again 64 further out, unmoved near a stage's end; the GOAL wipe
  is the same controller, 04094C, by 03B5D6); basketball's dunk (scroll 2's red streaks, tiles 35DD-35EF palette 0x1F,
  the board's edge tile of each row in the added columns; scroll 3's solid 000F past the right edge blanked; the shift
  taken from scroll 3, the court, so the court and players stay put as it begins and ends); the intro's spotlights
  (palette 2 blocks, 6C4B and 6C42: a row reaching the board's edge goes on past it); and near a stage's end only the
  stage's palettes are moved (0-4, 8, 9, 0x0E, 0x0F, 0x18-0x1F), so GOAL!, TIME UP! (0x0B) and the score's line stay
  where the game puts them. A light circle at the edge of the spotlights is still cut there.
- **Widescreen, matches** ([src/widescreen.cpp](src/widescreen.cpp)): the court or pitch (scroll 3, `FF8B0E`) is at
  the camera's place, so the shift is taken from it on every frame of a match, and each other scroll screen is moved by
  what its own place says: at the camera's pace, at half or a quarter of it about 256 (soccer's city, scroll 1:
  (x + 256) / 2; the rooftop court's city, scroll 2, and girders, scroll 1), or still (the dunk's streaks, the
  three-pointer's galaxy: not moved). At first the shift was taken only with scroll 2 at the camera's place: none on the
  rooftop court, nor as a dunk began (two frames) nor in a three-pointer, the court and players jumping 64 pixels, and
  past the court's end a solid block (white or yellow by the palette). A match counts as on for 240 frames after the
  camera's routine last ran (the three-pointer's galaxy: 118 frames without it).
  Basketball's camera narrows its ends to the half the ball is in for a while (`196CA0`, `196CDC`): the shift is from
  the widest ends since the camera was set up (soccer's `040008`, the courts' `196B7E`, `1970B2`, `1973CC`: one record
  for all, `FF9652`), not the narrowed ones, which moved the picture over by up to 64 at once as a player crossed half
  court. Soccer's city is streamed into scroll 1's map, a ring 512 pixels across, as the camera goes (`03F9E2`, task
  `FF9552`: 16-pixel columns, the city's x 0-3FF, from `06BCD2` + the table at the task's +60, a word for each 256
  pixels, the lower 32 rows' from +8, + (x & F0) << 4; two map columns of 32 rows each), as much as the board's picture
  and a margin need, a gap of 32 blank pixels left: the wide picture, as wide as the ring, showed the gap (a black corner
  at the top) and columns 512 pixels old on the side the camera went towards. Past the board's columns its tiles are
  the stage's own, from where the game writes them from. Its art ends at x 3A0 (blank after, `3020`): where a row ends
  in sky (`3CC2`), the sky goes on to the picture's edge (a black corner at the top right, otherwise). The rooftop court's city (scroll 2) is painted a little past
  what the board shows at the camera's ends: past its art, its last columns mirrored (flipped) round its edge. The
  three-pointer's galaxy (scroll 2, tiles 34F0-35D0, 27 columns from 0, its right edge its left mirrored, each line
  waving) went blank past its art in the wide picture (black curves): its art goes on round from its other edge; the
  titles' galaxy is the same tiles, its sides filled the same way now (black before). Basketball's score after a basket
  (tiles 2240 + 2 x the digit, 2 x 2, palettes 12 and 13, but 09 as it blinks white) stays where the game puts it, as
  the score's line (the white frames were moved with the court, 64 pixels from the yellow). The wipe's rows of one
  piece (basketball's purple, tennis's balls) are filled across the added columns from their own spacing (the game
  leaves out the purple behind the rolling ball, which left a hole past the board's right edge; a row of one ball at
  the edge, a gap); the others' edge column is copied 64 further out as before. After the tournament, WINNING TEAM's
  rays (scroll 2, painted only as wide as the board's picture, tiles 3450-34EF at its edges) are mirrored past its
  edges, as a city at its own pace is; and off soccer's pitch, scroll 2's map past the board's columns, which the game
  never clears there, is blank in a row blank at the board's edge (the results showed specks of the match's pitch and
  stands at their sides). Found with a test hook (not kept) that put the player's team's score at 9 in every match: the
  tournament, STAR's bonus match and the ending played through. Checked by shots of made-up play:
  basketball's three courts at both ends, dunks, a three-pointer (frame by frame), the score's blink, the purple
  transition and tennis's wipe; soccer at both ends and turning back from the left end, the city at both ends, the
  screens after a match; the titles.
  The scroll registers are written by the IRQ (`0013E8`) from `FF8B00`, `FF8B08`, `FF8B10`: the frame before's
  `FF8AFE`, `FF8B06`, `FF8B0E`. The picture is drawn with the former: the shift is taken from them (from the latter
  at first, a frame ahead as the camera went: a strip of 8-12 pixels at the picture's edge as it came out of a stage's
  end, past it the other end's stand or black, and the city jerking). A basket's flash puts scroll 3 alone on a solid
  colour (`FF8B10` 1024, 000F from column 32, the camera's place staying): not moved (its blank edge showed, the
  court beside it). Basketball's cheering crowd after a basket and in a three-pointer (tiles 5500-71FF, palettes 4-7,
  none in play) stays where the game puts it, as the score (moved with the court, it was off the middle). An object's
  tile is compared without its bank (from the entry's y). The city's fraction of the shift is from its place as the
  game rounds it, with the camera where the picture shows it. Checked: soccer scrolled into and out of both ends
  frame by frame against the board's picture (every frame the board's at one place, but the markers), basketball's
  flashes (red, yellow, white) and the cheer's frames.
  Soccer's GOAL! (letters palette 0x0B, as TIME UP!; its burst palette 0x0F, tiles 5500-62FF, not the wipe's) is
  across the middle of the screen, not at the goal: kept where the game puts it (it was moved with the pitch, 64 pixels
  off the middle at a pitch's end). The score after a goal (the teams' names and 0 - 1, palettes 12-13) was already
  kept. Checked against the board's picture at a goal at the left end.
- Checked: the mode select's three panels and cursor (round both ways), co-op matches with made-up play for both
  players (six 20,000-frame movies: 47 magnetized passes, 41 caught by their receiver, 4 volleyed, 1 loose at 90
  degrees; the control rules held on every frame of play), Switch's directions, `check-rollback`, and a rollback test
  over 9,000 frames of a co-op movie (straight and rolled back identical); the attract mode in Kick Stars over 16,000
  frames (shots: three loops of soccer, the demonstrations on different pitches), rolled back over 15,000 frames with
  made-up controls (1,082 rollbacks, identical). Co-op's kickoffs (after a first try by hand: the players swapped
  characters as the kick was taken) logged frame by frame over the six movies: 69 kickoffs, the kicker on 4 and the
  receiver on 3 till play, no swap, the controllers always the players'; rolled back over 9,000 frames of two of them
  (identical). The idle CPU team over the six movies: the CPU's field players still all through play (positions
  unchanged over 2,000 frames), a player put next to the CPU's holder takes the ball with a slide tackle, the CPU's
  only passes its keeper's, a goal (put in by a test hook) followed by the CPU's kickoff (forced after its wait, to its
  player 3, who then stands); rolled back over 9,000 frames of two movies, with and without it (identical). Co-op played
  through by a test bot (both players: dribbling past defenders, shooting, passing, tackling; won 6-2, 4-0, 5-1 against
  the CPU): the whole tournament and STAR's bonus match (its last score put in by a test hook), the ending, EXTEND PLAY
  and a second co-op tournament; lost, TRY AGAIN by player 1 (co-op again; by player 2 too at first, no longer: his controls are left out there); a game over (one
  credit) and the attract mode's demonstrations after it; player 2's own game after a co-op game over. Their movies
  rolled back (40,000, 13,000, 17,000 frames: identical). 73 aimed passes over six seeded matches: 60 caught by their
  receiver, 2 volleyed, 3 intercepted, 8 missed (the receiver turned back as it was kicked: the aim follows his run of
  the last frame, the turn at most 15 degrees). Not done: cheats, board options, other modes,
  README; `check-online` not run.

## The sources

- `parts.h`: what the parts share; `csclub.h`: the map, as constants.
- `game.cpp`: the features, the hooks shared by parts (the draw routine 03C552: each part says what it makes of an
  object; the palette loader 02639E), `PutPiece` (a piece into the object list, through the bus: object memory is not
  work RAM), the frame and the state.
- `sound.cpp`: sounds and music into the game's sound queue. `title.cpp`: the boot screen's line and the title as Kick Stars'. `select.cpp`: the game
  select run unseen, the mode select's third entry. `attract.cpp`: the attract mode, soccer alone. `coop.cpp`: 2P VS
  CPU. `cheats.cpp`: the idle CPU team, the clock stopped, the debug radar and menu. `giants.cpp`: big heads and a giant
  ball (cheats drawn). `golden.cpp`: golden goal. `teams.cpp`, `countries.cpp`, `flags.cpp`: Extra teams (the 16-team
  select, the new countries' colours, flags and names). `markers.cpp`: the markers' arrows and places.
  `widescreen.cpp`: the picture in 16:9.
- After the tournament won (EXTEND PLAY, CONTINUE): the game select shows a moment (soccer chosen, the cursor kept on
  it: the board would move it to a sport left), then the team select (no mode select).
- Not verified: the unseen run in the window (headless shots show every frame); `check-rollback` passes but its 3,000
  frames do not reach Start.

## The ROM set

| Part | Files | Notes |
| --- | --- | --- |
| Program | `csce.03a`-`csce.07a` | 5 × 512 KB, 000000-27FFFF; `code_end = 280000` |
| Graphics | `csc.73`-`76`, `63`-`66`, `83`-`86`, `93`-`96` | 16 × 512 KB in four groups of four, starting at **800000** (`@800000`) |
| Sound program | `csc.01` | 128 KB |
| Samples | `csc.51`-`csc.58` | 8 × 512 KB, one after another |
| Key | `csclub.key` | |

The clone `csclub1`'s 2 MB `csc.14m`, `.16m`, `.18m`, `.20m` are `csc.73-76`, `.63-66`, `.83-86`, `.93-96` joined, and
its `csc.11m` + `csc.12m` are `csc.51-58` joined. The graphics fill the board's second bank of sockets (14m-20m), so
the game's tile numbers count from 800000: without `@800000` every tile reads blank and the picture is black (the
palette and the layers were all right; it was the first thing that went wrong).

## Work RAM (A5 = FF8000)

| Address | Size | What |
| --- | --- | --- |
| `FF00B8` | word | Game select cursor: 0 tennis (left), 1 soccer (middle, the start), 2 basketball (right). `-0x7F48(a5)` |
| `FF8BA0` | byte | Sports cleared this credit: bit 0 soccer, bit 1 tennis, bit 2 basketball; 7 all. `0xBA0(a5)` |
| `FF8AE9` | byte | Credits (`FF8C21` counts coins) |
| `FF9152` | 0x400 | The sound queue: 16-byte entries (+0 code, +2, +4 words, +6 place: 0x10 the middle, +7, +8 long), write index `FF8AFA`, read index `FF8AFC` (`005F8C`) |
| `FF8BE5`, `FF8BE2`, `FF8BDE` | bytes | Sounds taken if any is set (`005F78`; `006020` looks at the last two: the demonstrations' sound, a game played) |
| `FF8C18` | byte | Music not taken (`005E90`) |
| `FF8C92` | 4 bytes | The match clock: minutes, tens, units, the second's frames (2'00" is `02000000`; `078230` ticks it) |
| `FF8BF2` | byte | The sport chosen: 0 soccer, 1 tennis, 2 basketball (also set by the attract mode). `0xBF2(a5)` |
| `FF8BDB` | byte | The map is the sport's (else Capcom Sports Club's blue, 3). `0xBDB(a5)` |
| `FF8B06`, `FF8B0E` | words | Scroll 2's and scroll 3's x for the registers (`FF8AFE` scroll 1's), as a frame begins what its picture is drawn with: a match's camera's place (soccer's `FF95F2` and `FF9672`; basketball's by `142E94`). The match's scroll 1 x is (x + 256) / 2, but 0 in the attract mode's demonstration |
| `FF8B4E` | byte | Set (`st`) when the palette in video memory changed |
| `FFD03E` + n × 0x80 | 0x80 | Object slots (A6 in their code), below |
| `914000` | | Palette: page 0 objects, 1, 2 scroll 2, 3 scroll 3 (0x400 each; a palette is 16 words of brightness+RGB) |

### An object slot (A6)

| Offset | Size | What |
| --- | --- | --- |
| `+00` | byte | In use |
| `+01` | byte | Shown (the draw lists take it only with `+00` and `+01`: 011CA0-011D26) |
| `+03` | byte | Which of its kind (the select's panels: their place, as the cursor) |
| `+12` | long | Frame record being drawn (ROM) |
| `+16` | long | Animation script's next step (6-byte steps: frame long, time word) |
| `+20`, `+24` | word | x, y (objects: screen x + 0x40) |
| `+2E` | byte | Palette override (negative: low 3 bits, 03C584) |
| `+2F` | byte | Added to every piece's palette (03C726; Kick Stars' logo sets 0x16) |
| `+30` | long | Its routine |

## Code

| Address | What |
| --- | --- |
| `0400C4` | Soccer's camera each frame (A6 its record, `FF9652`, basketball's too: place across `+20`, ends `+6C` C0 and `+6A` 340, set at `040008`; not run while a goal is celebrated). Hooked: `SoccerCamera` (widescreen) |
| `196C4C` | Basketball's camera each frame, every court's (`196C1A`, `197144` ... go there; set up at `196B7E` ends -40/240, `1970B2` and `1973CC` -20/220; narrowed for a while at `196CA0`, `196CDC`; A6 `FF9652`). Hooked: `BasketballCamera` (widescreen) |
| `142E94` | Basketball's scroll values from its cameras (`FF9606` into `FF8B06`, `FF9686` into `FF8B0E`) |
| `001DE0`, `02774C` | Start: no credit taken with free play (`FF8BDA`), which the settings' load sets from the coin mode (the record `FF025E` + 0x20, 0x24 free play). Free play (game.cpp): the flag set each frame |
| `011BBC` | Animation stepper: the next script step's frame into `+12`, the script on into `+16` |
| `011CA0`-`011D26` | Put A6 on one of the draw lists if in use and shown |
| `011D28` | Take a free object slot (A0; Z set when none) |
| `03C552` | **Draw one object** from its frame record: count from the frame's object budget (`0xC70(a5)`), then the writer chosen by the record's second word (jump at `03C5A4`: 0 → `03C612`, 4 → `03C6DE`, 8 → `03C67A`), which writes the pieces to the object list (A4). Its `rts` at `03C5A2` is how an object is skipped. Hooked: `DrawObject` (golden goal's announcement first) |
| `03C6DE` | Frame writer type 4: block objects, positions from the long after the count |
| `0029A2` | Game select, each frame: input (`002E68`), then left/right by the jump table at `0029BE` (indexed by `FF8BA0`: one sport left → no movement) |
| `0029DE` | Game select left/right: right `002A3A`, left `002A64`, both past cleared sports. Hooked: `SelectMove` |
| `002782`-`0027A4` | Game select start: cursor 1 (soccer), else the first sport not cleared |
| `002EB4` | Cursor place → sport's bit in `FF8BA0` |
| `001E12`, `001F18` | Clear `FF8BA0` (a game begins) |
| `002C48` | The mode select's objects made. Hooked: `ModeSetUpDone` (the third panel's two objects, its palettes) |
| `003152` | A panel chosen or not. Hooked: `PanelChooses` (the third's by the cursor 4) |
| `002CAA`, `002CBA` | The mode select's right and left. Hooked: `ModeRight`, `ModeLeft` (three, round) |
| `002D96` | The mode chosen. Hooked: `ModeChosen` (4: 1P PLAY with co-op) |
| `03920C` | The controls let through. Hooked (co-op): B2/B3 held back for the player whose teammate has the ball |
| `049B9E`, `049BA6` | Team 0's switching. Hooked (co-op): the stick of the player with the ball; the players' characters back |
| `03E3FA` | A character touching the ball. Hooked (co-op): only the receiver of his team catches a magnetized pass |
| `06467A` | The ball each frame. Hooked (co-op): the magnetized pass turned (integers: cos/sin of 4° as 16.16) |
| `064DFA`, `0654E6`, `065000` | Aiming, landing loose, bouncing loose. Hooked (co-op): not for a magnetized pass |
| `03ED9C` | The kickoff's wait. Hooked (co-op): its forced kick into player 2's controls when he kicks off; the CPU's, player 2's own input let go |
| `04AB28` | A character's frame (A6), its controls just copied (`04AADC` team 0, `04AB04` team 1). Hooked (co-op): team 1's cleared, but in the CPU's kickoff's wait |
| `044DD4`, `044E78`, `04534E`, `0456BE`, `04571A`, `045A16`, `0451FC` | The team select: set up, layout, cursor moved, flag placed and sliding, cursor placed, countdown. Hooked (teams.cpp): 16 teams, two rows |
| `046496` | The tournament drawn. Hooked: the player's team and seven of the other fourteen, in the port's table |
| `038F76` | Team 1's kit chosen. Hooked (countries.cpp): kit clashes |
| `028D66` | Test mode's task waking. Hooked (the Debug menu command): the developers' test menu (`02ADC2`) |
| `078230`, `1E1EDE` | The match clock's tick, each frame (`FF8C95` from `FF0AF2` each second, the digits borrowed; 0'00" time up; `FF0AF4` counts the seconds for the crowd's cheers), then drawn at `07828A`, `1E1FA6` (`07829C` a sound at 1'05"). 2'00" set at `0780E4` (3'00" when `FF8BF1`). Hooked (`infinite_time`): straight to its drawing |
| `07830A`, `0783B8` | Injury time's step (the clock's task, in play only) and its going on (the label "INJURY TIME" in the clock's place, then `rts`). Hooked (Soccer golden goal): `InjuryTime`, `InjuryLabel` |
| `049498`, `0495BE` | The time's announcements made (2'30" ... 0'01"); 0'01" "INJURY TIME" (`0497C2`, "LOSS TIME" `0497AA` with `FF8C0B` 0). Drawn as GOLDEN GOAL by golden goal (golden.cpp, from `DrawObject`, Soccer golden goal) |
| `03C59A` | An object's pieces written (A4 past them; on to `03C36A`). Hooked (`ObjectDrawn`, giants.cpp, markers.cpp): the big heads and the giant ball after them, in front (a CPS2's later list entries are in front), then a player's marker kept below the score's line |
| `022E4C`, `022E04`, `022EC2` | Scroll 1's texts: text D1 from the table `023674` (word offsets; each line x, y, colour, the letters, FE the next, FF the end; D1 negative clears), letters `3300` + the character (`3000` + by `022E04`), at `906408` + x × 128 + y × 4. "PRESS 1P OR 2P START" is text 0x17 (by `00593E`, with the credits) |
| `03C0FA`, `03C130` | The objects' list begun each frame: its budget 0x341, A4 at `708010` from `03C130`. Hooked (`ObjectListBegins`, Kick Stars): the title's PRESS START letters first in it |
| `03C814` | A character's pieces (type 4 with A6 below the ball, `FFB5FE`; from `03C6DE`): a piece's palette not 4, 5 or E has the team's two added (`+6D` × 2), `+6` negative its own; mirrored (`+7`) x = `+34` - place - width, flipped. The giants' big heads are placed by it (giants.cpp) |
| `03C14A` | The match's objects about to be drawn. Hooked (`debug_radar`): the debug switches' radar bit set |
| `04FF94`, `0502AA` | An AI character's heading (`+E2`), an AI team's next move. Hooked (`idle_cpu`): none for the CPU team's field players in play |
| `001EA2` | Player 2 joining. Hooked (co-op): not |
| `004C86`, `004D10` | A player's prompt's object waiting for his Start: player 2's in a 1P game makes him a challenger (2P VS's team select next). In co-op his Start is dropped before the frame (`CoopBeforeFrame`) |
| `0013E8` | The IRQ's scroll registers: x from `FF8B00`, `FF8B08`, `FF8B10`, each the frame before's `FF8AFE`, `FF8B06`, `FF8B0E` (copied there after): what the picture is drawn with. A basket's flash writes `FF8B10` alone (1024) |
| `03F9E2` | Soccer's far city streamed into scroll 1's map (task `FF9552`, routine `03F93E`): 16-pixel columns from `06BCD2` + the task's table at +60 (a word for each 256 pixels; the lower 32 rows' at +8). Widescreen paints the added columns from the same data |
| `196CA0`, `196CDC` | Basketball's camera's ends narrowed to the half the ball holder is in (+6C 1B0, +6A 50) |
| `03EFDA` | A goal's celebration over (its GOAL wipe closed): the kickoff's set up next (mode 0xC, steps 0). Golden goal puts play there instead, the match ending at once |
| `039A54`, `0308DA` | The name entry (mode 0x18 step 0xC; `FF8B9E` set while it goes on, at `039AF6`, `00451A` after a game over) |
| `03C952` | A marker. Hooked (`Marker`, markers.cpp): co-op's player 2 on team 0 "2P" in palette 0xA; a player's arrow the way his team scores; a player's character off the screen, his marker at its edge (below the score's line at the top), the arrow on his side (its tile mirrored to the other side: "<1P", "2P>"); on the screen, one that would go into the score's line kept below it, after his character (`03C59A`) |
| `0026E4` | The select task's step (`+0x10`): 0 `002700` game select set up (hooked: `SelectSetUp`, the unseen run begins; co-op off but after EXTEND PLAY), 4 `00295A` game select, 8 `002B12` a sport chosen, 0xC `002B96` mode select set up, 0x10 `002C60` mode select, 0x14 `002D22` |
| `0029A6` | Game select: the controls just read into D7 (buttons bits 4-6 choose at `0029F0`). Hooked: `SelectButtons` (a button) |
| `002C7C` | Mode select: its controls read, each frame it is up. Hooked: `ModeSelect` (the unseen run ends) |
| `002B96` | Mode select's objects: routines `36C2` (Kick Stars' logo screen), `30C8`, `33DC`, `354E` |
| `0036C2` | Kick Stars' logo object: palettes from the table at `003782` (by sport) into `0x16`-`0x19`, `+2F` = 0x16. With `+2` = 1 (made at `002BA2`) the mode select's little corner logos: index 1 Capcom Sports Club's (x 128, frame `00399C`, hidden), index 0 the sport's (x 384) |
| `006020` | **Ask for a sound** (D0), if the demonstrations' sound is on or a game is played (`FF8BE2`, `FF8BDE`); `00602C` queues it (`005F8C`). `0060AE` the same with place/volume in D1-D4; `005E90`, `006040` others. One small routine a sound at `0061DE`-`006450` |
| `0062D8` | The title's sound as its logo is made (EB, by `0060AE` with D1 0x10, D2 7, D3 0x10, D4 0x40), called from `01D410` |
| `0060AE` | A sound with its queue fields: entry +0 code, +4 D2, +6 D1, +7 D3, +8 D4 (`006020` puts 0 at +4, 0x10 at +6 and leaves +7/+8 as the last entry had them). Hooked: `TitleLogoSound` (EB not asked for) |
| `006302` | The title's voice: 40 then 60 (by `006020`), when a title object's countdown (`+2C`, `01D37C`) ends: as the attract title is done (~2760) and ~60 frames after a coin brings the title back. Hooked: `TitleVoice` (not said; with a credit in, E7 and, 75 frames later, music 1, both into the queue) |
| `005E90` | **Ask for music** (D0), unless `FF8C18`; `005F78` then the queue |
| `0063FC` | A sport's name said (table `006418`: E7 "Kick Stars!", E8 tennis, E9 basketball), when one is chosen (`002A24`) |
| `005A24` | Start a task (D0: type in the high word, a value in the low); `0011BE` waits D0 frames (`trap #3`) |
| `012190` | The title's (and game select's) background: map palette by `0123BA`, pattern by `01243C` with 3 |
| `01243C` | Scroll 3's pattern and palette for the background in D0 (0 soccer ... 3 Capcom Sports Club's; tilemaps `010C38`, palettes `007B54`, table `0124B8`). Hooked: `Scroll3Background` (3 → 0) |
| `0123C8` | Scroll 2's map palette for D1 (table `01240E`: 0 `007394` green, 3 `007354` blue; `0123BA` picks 3 unless `FF8BDB`). Hooked: `Scroll2MapPalette` |
| `02639E` | Palettes from ROM into page 0 (A0 colours, D0 first, D1 count; brightness kept); `0263A8`, `0263B2`, `0263BC` pages 1-3. Hooked: `LoadObjectPalettes` (the title logo's 8 → Kick Stars' 4 + the rest) |
| `025D9E` | The title's fade from white (table `0260EA`, as data), a step `025DDA` (A2 colours, A1 dest, D5 palettes, D7 white added per channel). Hooked: `FadeFromWhite` |
| `02508C` | **The attract mode** (after the warnings): three loops alike but for their sport, then again (`0252B8`). Each: the opening (Capcom Sports Club's bubbles), the previews, the title (`025792`), a fade (`026058`), a demonstration (600 frames of a game playing itself: task 0x80 from `039116` soccer, `079426` tennis, `140432` basketball; `025872`, `0258A0`, `0258CE`), its sport's ranking (`02594A`, `025954`, `02595E`, by `032662` with FF8BF2), a fade, the winnings of all three (`025968`, sport 3), a fade (`025FFA`). Hooked (Kick Stars): `DemoTennis`, `DemoBasketball`, `RankingTennis`, `RankingBasketball` (→ soccer's), `Winnings` (not shown) |
| `025110`... | The previews, in each loop (`025110`, `0251B0`, `025250`): a sport's name in letters (`02599A`, `0259A8`, `0259B6`, sound by `0063CC`), then its logo with the characters of the sports so far (`025AFE`, `025B0C`, `025B1A`, its name by `0063E0`); the title's galaxy loaded before basketball's (`025C48`, again by the title at `0257D8`). Hooked (Kick Stars): `OtherPreviews1`-`3` at `025118`, `0251B8`, `025258` (after soccer's, on to `02512C`, `0251CC`, `02526C`) |
| `025B26` | A logo's screen (the sport in FF8BF2): frames in `FF0252` (0x58; 0x68 and the characters told so by D3 = 1, +4 of their objects, for basketball, the last), a character's object made at `025B8E` (`025C96`, handler `01DE34`), the frames counted at `025BFC`; at the end the last stays (`025C02` → an `rts`), the others wipe out (`025C0C`, `005A24`). Hooked (Kick Stars): `LogoCharacters`, `LogoFrames` (soccer's ends as the last) |
| `025E36` | Fade to black (brightness down by the table at `025EA8`); `005B..`-`005D..` a brightness fade task |
| `0265DA` | Every colour of a page to full brightness |

## ROM assets (frame records)

A frame record: word piece count, word writer type, word, then (type 4) word count, long positions table, and the pieces
(tile word, attributes word: bits 8-11 width-1 and 12-15 height-1 in 16-pixel blocks, 0-4 palette).

| Address | What |
| --- | --- |
| `1FB4EE` | Title: "STARRING" (tile `638B`, 5×1) and "BASKETBALL TENNIS & SOCCER" (`63B0`, 16×1), palette 3. Script step at `01D5F4` (title scripts from `01D53A`, word offsets at `01D540`) |
| `1FBCE6` | Title: Capcom Sports Club's logo (46 pieces, palettes 0-6), the end of the logo's script (`01D552`); built by pieces with indices 1-10 (`1FB776`, `1FB7AE`, `1FB572`...) |
| `1F8954`, `1F8974`, `1F8920` | Title: the basketball, tennis and soccer characters (indices 11, 12, 13) |
| `1FBF6A` | Kick Stars' logo, "KICK STARS / CAP'S MINISOCCER" (87 pieces, palettes 0-3 + `+2F`), at x 256, y 144 |
| `009994` | Kick Stars' logo palettes for soccer (4); `009A14` tennis's, `009914` basketball's logos |
| `009814` | Title logo's palettes (8) |
| `007354`, `007394` | Map palettes: Capcom Sports Club's blue, soccer's green |
| `007BF4`, `007C34` | Pattern palettes: Capcom Sports Club's, soccer's (`007B54` + the table's offset) |
| `010C38` | Pattern tilemaps (by `0124B8`): soccer's tiles `056D`-`0584`, the club's `0569`-`0574` |
| `1F7DC0` | Game select: tennis panel, border + picture + logo, 88 pieces (object `2F24`, index 0) |
| `1F7D00` | Game select: soccer panel, 100 pieces (index 1) |
| `1F7C30` | Game select: basketball panel, 92 pieces (index 2) |
| `1F6E0C` | The select screens' heading plate (object `354E` kind 1, palette 0x1B) |
| `003692` | "GAME SELECT" text on the plate (object `354E`); the mode select's "MODE SELECT" is `0036A6` (tiles 20EC, 221B) |
| `0034CC`, `003520` | Game select countdown digits (object `33DC`) |
| `02F202`-`030200` | The developers' test menu: its string table (`02F202`), TEST MENU (13 rows, `02F448`), its tests' texts (OBJECT/SCROLL/BLOCK TEST, HIT MAKER, per sport); the operator's are at `02DAFC` on |

Graphics tiles seen: game select panels `5524`-`55E0` (borders `55A5`-`55A8`), "CLEAR!" letters `2950`-`295A` (palette
`1A`), title logo `62BB`-`6420`, title characters `57D3`-`582A`.

## The mode select

- Made at `002B96`-`002C44` (slots from FFD2BE down): `36C2` kind 1 ×2 (the corner logos), `30C8` indices 0-3 (the
  panels), `33DC` ×2 (the countdown's digits, tiles 2206+, palette 0x11, list `011CDA`), `354E` kind 0 ("MODE SELECT"),
  kind 1 (the plate). Draw lists: `011CDA`, then `011CF4`, then `011CC0` (later on top); panels behind or in front by
  `+28`, the corner logos last.
- Panels (`0030C8`, init `0030EE`): the PC-relative table `003132` by (index & 2) × 4 (indices 0-1 x 0, y 0x90, `+58`
  0xC4; 2-3 x 0x200, y 0x89, `+58` 0x13C), `+2F` from `003142` (0, 3, 7, 4), frames by `0032BC` (1F89F0 1P picture,
  1F8A70 1P border + "1P PLAY" label 58C7, 1F8ACC 2P border + "2P VS" label 58D0, 1F8A34 2P picture). Sub-state `+A`: 0
  slide in (±0x10 a frame), 4 (`0031B4`): `+28` to 0 when chosen (`003152`: (index & 2) == cursor), else 0xF; y = 0x90 -
  (`+28` >> 1), x = `+58` ± a swing (`003200`, negated for index bit 1); 8 (once `-7F46` = 2) out (`003290`), freed.
  128 pixels wide each: three fit edge to edge (x 0x88, 0x100, 0x178, overlapping by 8: the port's).
- Labels: a piece of the border's frame, 6 x 2 tiles: "1P PLAY" 58C7, "2P VS" 58D0 (the letters only 1 2 P L A Y V S; the
  rest of 5880-591F: panel borders, thin-font labels). "2P VS" in colours (border palette): 0-3 the letters' stripes,
  by the column, two pixels each ((7 - x / 2) & 3), which `002CCA` turns in turn (every 5 frames while the panel is
  chosen: the stripes run left; every 2 once it is confirmed: right), 4-7 their darker edges, 8-B the plate's striped
  edges, C outline, D shadow, E the purple plate, F clear (CPS-2 objects: F is the clear colour, not 0); its rows 0-4
  are clear, its inside rows 10-25, columns 2-92. The port's "CO-OP" (`MakeCoopLabel`, by the toolkit's
  `Game::graphics`, once before the first frame): the 2P VS label's tiles copied, the inside cleared to E, the yellow
  font's C O - O P (outline E there) painted in, their body in the same stripes, their outline C; written as tiles
  FE00-FE05 and FE10-FE15 where the board has no graphics (the first 0x10000 tiles: the set's start at @800000; an object
  reaches them with its y word's bank bits 0, the game's objects having 0x2000), and drawn in place of 58D0 as the port
  draws the 2P border (`DrawCoopBorder`, as `03C6DE`): it dims and shines as the others, in their direction.
- Palettes: `002F06` on every move (`004398` for cursor 0, `0043B8` else; entries: colours, first, count): pictures
  bright C9D4/CA34, dim CA94/CAF4 (0-2 left, 4-6 right); borders dim CB54, the chosen one (3 or 7) flashing through
  CB74-CBD4 every 4 frames (`002CCA`, tables `0043A8`/`0043D0`). Used on the screen: 00-07, 11, 13, 1B.
- The cursor: `002C7C` reads the players' new presses (`002E68`, ORed over BDC): buttons choose (`002C9C`, sound E3/E4),
  left `002CBA`, right `002CAA` (eori #2, `002F06`, sound E1/E2). Read by `0027A8` (clear), `002B84`/`002B62` (skips),
  `002CEA`, `002F14`, `00315A`, `002D9C`. `002D96` takes non-zero as 2P VS. `028834` counts plays.
- Fonts (object tiles, palette 0x11): small 8 px 2000 + ASCII; pink outlined 16 px 2070 + ASCII (0x20-0x5F); yellow
  italic 16 px 0-9 2100, A-Z 210A, "-" 2133 (sprites: colour F is the clear one, not 0); huge yellow 32×32 (w2h2) 2240+; thin A-Z 2340+.
  Words: 20E0 "INSERT COIN PRESS START", 20EC MODE, 20EE GAME, 2210-221F WINS / FIELD SELECT / TEAM SELECT; panel labels
  in the 58E0-5900 rows (PLAYER SELECT, COURT, TOURNAMENT, HANDICAP). Scroll 1: 0x3000 + ASCII.
- The object pool (allocator `011D28`, run by `040E3C`): 48 slots FFBB3E-FFD2BE, its free count at FFA6C6.

## Soccer match (Kick Stars)

Found with `--ram-log` per frame, the listing and movies (2P VS against 1P PLAY), not yet used by the port.

- **Mode select's choice** (`002D96`, step 0x14 sub-step 3): 2P VS (cursor `FF00BC` ≠ 0) sets `BF1`=2 (0 1P, 1 a
  challenger, 2 2P VS; read in 59 places), `BDC`=3 (players in: bit 0 P1, bit 1 P2), `BDB`=3 (whose controls pass,
  `039224`), `BE1`=2, `C00` = 1 or 2 at random (the player who pressed Start, `001E48`; `C00`-1 into `CAF`/`CAE`, the
  team that kicks off, `0393AE`; `BDC` reloaded from it at `0397C0`). 1P: `BDC`=`BDB`=1, `BF1`=0, `C00`=1. (All
  offsets from A5 = FF8000.) After 1P PLAY: team select for P1, the tournament bracket. After 2P VS: team select for
  both, field select (lawn, beach), handicap, VS, a 3:00 match. **2P VS costs one credit** in all. In a 1P match P2's
  coin and Start is "HERE COMES NEW CHALLENGER!" (`BF1`=1, `BDC`=`BDB`=3, `C00`=2): only as an opponent.
- **Characters**: 10 structs of 0x100 at `FFABFE` + team × 0x500 + i × 0x100 (team 0 `FFABFE`, team 1 `FFB0FE`); index 0
  the keeper, 1-4 field players. `+00` active, `+02` controller (0 none, 1 P1, 2 P2), `+03`/`+05` index, `+04` facing 0-7
  (0 up, 2 right), `+0A`/`+0C`/`+0E` state, action, sub-step, `+20` x, `+24` z, `+28` y (16.16), `+34`/`+36` screen,
  `+38`/`+40`/`+48` velocities, `+5E`/`+5F` controls now/before, `+6F` new presses, `+6B` has the ball, `+6C` kick type,
  `+6D` team, `+89` marked as the pass target, `+8D` kick kind, `+90` animation.
- **Team 1's "COM" character in co-op**: it has `+02` 2, so its controls are `C9A`, player 2's copy: nothing in 1P
  (`BDB` without bit 1), but co-op lets player 2's controls pass, and they reached him (a CPU holder passed on player
  2's B2). The port clears team 1's `+5E` at `04AB28` (each character's frame, after the copy at `04AB04`), but for the
  CPU's kickoff: the game kicks it by forcing 0x20 into `C9A` at the wait's end (`03EDAC`, `C98` + `CAF` x 2), where
  player 2's own input (copied for the kicking player, `03ED96`) is let go first (`03ED9C`).
- **Human or CPU**: a character is played by a human when its team's bit (`+6D`) is in `BDC` and `+02` ≠ 0
  (`04AD8E`-`04ADA4`); else the AI (`04ADD2`; a team with no human `04AE08`: scripts by `05019E`/`05014C`, run by
  `0502AA`, jump table `0502CE`, chosen by tactic `+A2`, role `+05`, situation `+BB` from `05A73A`/`05B0CA`). Every
  character not controlled is placed by `04FF94` (heading `+E2`); keepers (`+05` 0) `05062E`. Controls reach a
  character by its `+02`: `+5E` = the word at `FF8C96` + 2 × `+02` (`04AADC`/`04AB04`; `C96` 0 nobody, `C98` P1, `C9A`
  P2), copied each frame from `FF8B32`/`FF8B34` by `03920C`, cleared unless `BDB` has the player's bit; `+6F` `04ABD6`.
- **Who is controlled**: the character with `+02` 1 (P1) or 2 (P2); team 0 is P1's, team 1 P2's (in 1P team 1's has 2
  too, the "COM" marker, without controls). Team control structs `FFB70E` (team 0), `FFB71E` (team 1): `+0` the
  controlled one (when attacking), `+2` the pass target. Switching: task `049A9A` (`FFB6FE`), each match frame from
  `03EBC6`, one team a frame by `049B6A` → `049C96`. Attacking (`FFB669` held and `CB0` the team, `04A12E`): the ball's
  holder (`04A16E`/`04A1AC`), so a pass caught switches. Defending or a loose ball (`049DA6`-`04A0CA`): of the field
  players on screen, the nearest the ball (|dx|+|dy|) on each side of it; `04A924` gives `+02` and clears the team's
  others; the old one let go (`04A980`) past 0x64/0x56 from the ball unless the stick points at it. The keeper only
  while he holds the ball. Set up: `04A9DA` (P1), `04AA22` (P2, with `BDC` bit 1).
- **Ball**: `FFB5FE`, each frame `06467A` (from `03EBFC`). `+20`/`+24`/`+28` x/z/y, `+38`/`+40`/`+48` velocities, `+44`
  gravity (0x6000), `+58`-`+5C` last place, `+54` (`FFB652`) owner, `+6B` (`FFB669`) held, `+A8` (`FFB6A6`) state: 0
  still, 1 loose, 2 held, 3 a pass in flight, 4 a shot. `CB0` the team with it; `+6D` (`FFB66B`) the last toucher's
  team. Gained: `04BD7C`-`04BDE8` (action 0x0C, `04BD58`/`04BD64`). **A pass** (`04C3C6`): state 3, the team's target
  (`FFB710`/`FFB720`) into the passer's and the ball's `+54`: in flight the owner is the receiver. A shot: `04DA54`,
  state 4, owner the shooter.
- **Controls** (table `04D902`, as data, by new buttons b1 1, b2 2, b3 4, + 16 with the ball; into `+0C`, jumps
  `04AC64`): with the ball B1 shoot (0x48), B2 ground pass (0x10, kick type 2), B1+B2 lob pass (0x10, type 3), B3 a hop
  keeping it (0x18); without it B1 an overhead or volley at a high ball (0x4C), B2 stands ~35 frames (0x34, a standing
  kick?), B3 slide tackle (0x2C). The pass target: on gaining the ball the nearest teammate ahead (`04A26A`), then the
  one in a newly pressed direction (`04A370`); kept in `FFB710`/`FFB720`, marked `+89`.
- **Inputs**: vblank reads `804000` (`00150E`) into `FF8B32` (P1, `B33` before) and `FF8B34` (P2): directions and
  lp/mp/hp (bits 0-6), P2 in the high byte. **A 4th button** (game.cfg's 4th `buttons` name = lk) reaches the 68000 only
  at `804010` bit 0 (P1) / bit 4 (P2); csclub reads `804010` only at `001300` when `C0E` is set (not in play), and
  `804000` bit 7 only in a development pause (`001382`). The game never sees it: the port reads it itself.
- **Kickoffs**: game mode word `FF8000` (dispatch `039258`): 8 before the match, 0xC the kickoff set up (`039402`: `038A32`
  → `038A60`, `03F28C`: `FF8DA5` = `CAF`+1 the kicking player, `DA6` 0), 0x10 the kickoff's wait or a goal (`03953C` →
  `03ED04` by `DA6`: 0 kickoff, 4 goal), 0x14 play, 0x18 over. Field player 4 of the kicking team (`CB2`) holds the ball,
  index 4 of each team gets `+02` (`049AB8`/`049AFA`), index 3 is the pass target; the kick is always a ground pass to 3
  (`04E79C` → `04C3C6`, `DAD` = 1 at `04E7D6`). During the wait (`03ED20`) `C98`/`C9A` are cleared each frame and only
  player `DA5`'s controls copied back (`03ED96`); the kicker kicks on any new button (`04E776`); after 0x78 frames
  (`FF070C`) 0x20 is forced into `C98` + `CAF` × 2 (`03EDAC`). All characters `+0A` 4 while waiting. Who kicks off:
  `CAF` (`C00`-1 at first, `0393B4`; a goal: the team scored on, `03B526`/`03B534`). The kick taken (`DAD` 1), the
  next frame `03EDBE` clears `DA5`, `DAD` and the mode's step (`FF8002`), and play (0x14) begins at once. A goal's
  celebration is mode 0x10 too, with `DA6` 0 and `DAD` 0 (as a kickoff's wait looks): a kickoff's wait is told by the
  set up (0xC) before it. Writing `DA5` during a goal's 0x10 hangs the game (a loop that never ends: found by the port's
  first co-op, which took it for a kickoff).
- **Goals**: ball routine `065262` (x > 0x500: team 0 scores, `DA3` 2) and `06528C` (x < 0x100: team 1, `DA3` 1), with
  0x122 ≤ y ≤ 0x1BE, z < 0x34, mode 0x14. Scores: words `FF8CB4` (team 0), `FF8CBA` (team 1). `03F29E` starts the goal's
  sequence. The 1P ladder: `FF8C9C` counts wins (`0396C8`); above 3 `039940` (the ending?); the field alternates with it.
- **Catching** (collision pass `03E23A`, each frame from `03E1D8`; the ball's box type 8: `03E3FA`): none while a keeper
  holds or the character's z ≠ 0; states 0/1: anyone; 2/4: none; 3 (a pass): any of the passer's teammates (`+6D` the
  ball's `+6D`, `+05` ≠ the ball's `+05`), timers `D9A`/`D9E`/`D9C`/`FF0704` zero; accepted at `03E456` (`+8A` 1, then the
  gain action `04BD58`). Refused by `03E1EC` (an rts). Opponents never catch a pass: they deflect (box 0x14, `03E604`:
  loose), grab (0x18, `03E680`), steal (0x1C, `03E828`) or slide into it (0x10, `03E4C2`).
- **Passes in flight**: kicked by `064D92`-`064DD0` (`+C0` flight frames, `+C4` aims, `+C6`/`+C8` 2); each kind's flight
  (`0648F8`-`0649B6`) aims it at the owner `+54` every `+C8` frames, `+C4` times (`064DFA`: snaps, by the table at
  `065884`); at `+C0` 0 a ground pass lands loose (`064970` → `0654E6`: state 1, gravity 0x6000); a bounce (`064FC8`,
  friction `06502E`) makes it loose too (`065000`-`06501C`) unless a shot. Changing `+54` in flight retargets it.
- **Loose**: state 1 and `FFB669` 0 (`+54`, `CB0`, `+6D` kept). Deflected: `03E658`-`03E67E`. Tackled: `03E5D2`-`03E5E8`
  (the victim's `+6B` 0, `D9C` 0x1E).
- **Tackled**: `+0A` 0x0C (`03E5EE`; handler `04C7C0`; `+0E` 0 hit, 4 in the air ~31 frames, 8 landing, 0xC lying), back
  to 0 ~100 frames later; `+1A` bit 4 that frame. Lost the ball to a steal: `+0A` 0x10 (~75 frames).
- **Start and coin**: `804020` inverted (`0014A0`) into `FF8B2C` (bit 0 Start P1, bit 1 Start P2; `B2D` before) and
  `FF8B2E` (coins). Joining during a game: `001E96` (P1) / `001EA2` (P2, a0 `AEA`) through `001EDC`: a credit, the bit
  into `BDB`/`BDC`/`AF0`, `BE1`++, `BF1` 1 when `BE1` ≥ 2. Skipped: on at `001EAE`.
- **Markers**: drawn by `03C928` before each object on the lists (`03C18A`), for characters with `+02` ≠ 0 (off the
  screen too), from the
  budget (`C70` - 3). Tiles by `03CE22` (data): team 0 player "1P" 4080…, team 0 CPU 4083…, team 1 player "2P" 4086…,
  team 1 CPU "COM" 4089… (by team and BDC, not `+02`), 4 frames by `FF06FA`; a 3×1 piece, attributes 0x208 (palette 8:
  1-6 a blue ramp, 9-13 red/pink, 15 0x930), at `+34`-0x18, 0x100-`+36`-0x44. The pass target (`+89`) only on the
  debug radar (`03CCFE`, `B37` bit 4).
- **Keeper with the ball** (1P): `+02` moves to him ~3 frames after he catches, back to the receiver ~5 frames into his
  pass.
- **Free object palettes** over team select and a whole match: 5, 7, 10, 22, 23 (the port's yellow marker: 23).
- Not established: B2 without the ball; `BE1`; past a ladder win.

## Teams

- **Slots and countries**: a team select slot (a flag's place) → a country by the table `FF8B50` points at (region
  tables `078806`: here `07884A` = Germany, Japan, Italy, France, Spain, Mexico, Argentina, Brazil, then STAR as 8, the
  hidden ninth, and 9, the bonus match's). Nearly all of a team's data is the country's: the sports' list of 23
  (00 Japan, 01 Korea, 02 China, 03 Taiwan, 04 Hong Kong, 05 Philippines, 06 Singapore, 07 India, 08 Egypt, 09 Cameroon,
  0A UK, 0B France, 0C Germany, 0D Italy, 0E Spain, 0F Russia, 10 Canada, 11 USA, 12 Mexico, 13 Brazil, 14 Argentina, 15
  Australia, 16 STAR). Coloured for soccer: the eight, STAR, Korea, Taiwan, Singapore, USA, Australia; the others grey
  (placeholder kits and portraits).
- **Team select** (task `044C9E`; set up `044DBE`): `FF8C1A` 1 for the nine-flag layout (STAR unlocked: `FF8BFA`, set
  at `01293E`). Players' structs `FF0988`, `FF099C` (+1/+2 controls, +4 the slot under the cursor, +6 step, +D countdown);
  their slots into `FF8C96`/`FF8C97` (`0450CC`). `FF0A06` the layout (`1E413A` + `C1A` × 8: word flags − 1, word 0,
  long neighbours, 2 bytes a slot); the flags made at `044EBA` (handler `045684`, +3 the slot; +34 from `456F8` eight or
  `45708` nine, +36 sliding from 8 to 0x30, `04571A`); cursor moved `04534E`; a player's cursor over his flag `045A16`.
  The plate under the flags `0457BA` (frame 1F8C00), the heading `04560A`; the team shown: big flag `045B82`, portrait
  `045A64`, its frame `045BFE`, name `045CFE`, type `045EFE`, underline `045FA6`, "TEAM TYPE" `046018`; the formation
  `045DE2`; the countdown a sprite list at `0451FC` (y 0xA4).
- **Tournament** (`046410`): slots 0-7 its eight teams (B50), placed by `B58` and one of 16 shuffles (`013180`, the
  shuffle random, `FF0A34`); the player's slot 8 (STAR) played as 7 with `B54`. Bracket `FF0A0C` (4 bytes: +2 country, +3
  slot); the opponent the neighbour (`0467B8` into `C97`); others' results by strength (`03DA3A` + c × 4, spread
  `03DA92`). Three wins the title; a goal difference of 15 (or `BA2` 3) a bonus match against slot 9 (STAR, `04675E`).
  Random numbers: `01183A` (`FF8C90` × 5 + 0x3711).
- **A country's data**: kits `066EA6`/`067466` (shirts, keepers), change kits `067186`/`067746` (32 bytes: 0-3 shirt,
  4-6 its other part, 7-8 shorts, 9-12 skin, 13-14 hair); loaded `038EAE` (team 0), `038F10` (team 1: the change kit
  when the same team, `038F76` its tables chosen); portrait palettes `009F14` (4 × 32 bytes; same team: `00AA94`); type
  `0788E8` (0, 1, 8 offensive, 2-3 balanced, 4-5 defensive, 6-7 counter-attackers; skills `03D118`, places `03E016` by
  type); voice `006472` (0x80 + c), `00648C` (0xA0 + c). Flags and names, scripts in word-offset tables: small flag
  `1E39B8` (type 0 frame: one 2 × 1 piece), name `1E3EE8` (one piece 3-5 tiles; indent `013266`), portrait's big flag
  `0789F2` (type 0xC: one palette, a tile each), VS flag `1E3BCE` (type 4, 12 × 6), VS name `078DAA` (yellow font
  letters, `0791CC` places; indent `0791F8` = (11 − letters) × 8); palettes small flag `013200` (0x1B-0x1F), big
  `01321A` (`009B34` + it × 32 into 0x14/0x15); score bar `12D5A` (16 bytes: name and flag entries, x, y with bank
  bits, tile, attributes; `012794`/`0127C8`); results flag `13234` (`078022`). STAR's 0x16 is 0x17/0x18 in some.
- **Names on the team select**: each name's picture is placed so that its middle is at the frame's 40; player 1's at
  0x50 less the indent (`045D2C`), player 2's at 0x160 plus it (`045D54`): the game's names start at x 81 (player 1's)
  and end at 431 (player 2's). The indent must stay a byte's worth: `045D4A` loads the slot into the low byte of the
  word the indent was read into, so a negative indent makes the slot a wrong one (and the name a wrong frame). The
  port's names (PORTUGAL, NETHERLANDS, USA, UK: flags.cpp) are placed by FlagsObject on the name's object (handler
  `045CFE`) to start at 81 or end at 431; elsewhere their middle at 40. USA and UK (the game's spaced out: "U S A",
  "U K") are spelled from the game's letters (K from the UK's own name). The yellow font has a stop: tile `2132` (its
  dot in the tile's columns 6-10).
- **TRY AGAIN** (lost): each player's prompt object (A4, `+2` its player) reads the Start presses by `011A86` (`FF8B2C`
  new against `FF8B2D`: 0 none, 1 player 1's or both, 2 player 2's) and compares D0 − 1 with `+2`: as its TRY AGAIN
  counts down at `0049CE`/`00482E` (its digit by `005752` into `FF8BFB`), as it waits for a game of its own at
  `004D5A`. Player 1's object reads first. In co-op player 2's Start went to his own object: a new game of his alone
  (his team select) while player 1's TRY AGAIN ran out. Hooked (`TryAgainOne`/`TryAgainTwo`, `OwnStart`): in co-op
  player 2's Start is taken as player 1's on his TRY AGAIN (both go on, co-op again), and not as a game of player 2's
  own while that TRY AGAIN is up (seen this frame or the last). (Since, player 2's controls are cleared there: only
  player 1 continues; the hooks still say when TRY AGAIN is up.)
- **EXTEND PLAY** (the tournament won, after the ending): player 1's prompt object, step 0x24 (`004F82`; its jump
  table `00468C` has 11 steps, the listing shows 7): the sport marked cleared (`004FA4`, `FF8BA0`; all three: `00512E`),
  CONTINUE / END read from player 1's controls when `FF8BDB` has his bit (`00509E`), else player 2's; CONTINUE
  (`FF00C6` 0) takes the players in from whose controls pass (`00510A`: `FF8BDB` into `FF8BDC`), then the game select
  (`002700`) and the team select, no mode select. `004F82`-`0052FF` is not in the listing (run by the interpreter):
  disassembled with `tools/m68k.py` (`decode(mem, addr)`, an instruction's `text` and `length`).
- **The match's end**: at 0'00" (`078268`: sounds `C3`/`C4`, `110`) injury time, its step (`07830A`): its frames
  (`FF0AF0`, 0x4B0) and the stoppages' (`FF8CD4`) counted down each frame of play, the match on while neither has run
  out (`0783B8`: its label in the clock's place), then over (`078318`: in play only, its steps `FF8002`/`FF8004` 0, not
  with a shot in the air; the results' tallies, the mode to 0x18 at `078390`). Without stoppages it ends at once. The
  announcement "INJURY TIME" shows at 0'01" in every match (`049498`, the time's announcements' object, routine
  `04952C`). Then RESULT: WIN, LOSE or DRAW.
  In the 1P tournament a draw is lost (TRY AGAIN).
- **Players' prompts** ("INSERT COIN", "PRESS START", "JOIN IN!"; records from `024C80`, player 1's at x 0x46, player
  2's at 0x166, y 0xF0): 8 entries kept at `FF9E74` as the object list has them, copied into it each frame at
  `03C45E`. Hooked (`PromptsCopied`, co-op from its team select on: player 2's left out).
- The plate under the flags (`0457BA`, frame `1F6ECC`): 336 × 32, its top row a 4-pixel border then stone, its bottom
  row stone then a border (its stone the top's, mirrored). The 1-tile pieces' rows are 16 apart.
- Free: program ROM `26EB7A`-`27FFFF` (FF), the port's tables from `26F000`; graphics bank 0 (tiles 0000-FFFF: the
  set's start at @800000), the port's tiles 0100-F9FF (giants.cpp's big pictures), FA00-FA3F (scroll 1's letters, title.cpp), FB68-FB8C (the
  plate's stone), FC30-FC36 (flags.cpp's names), FE00-FE15 (CO-OP),
  FF00-FF19 and FF20-FF24 (golden.cpp's GOLDEN GOAL: the announcement's, the label's).

## Sounds seen

Music (by `005E90`, logged before its check):

| Code | What | When |
| --- | --- | --- |
| `26` | Opening, 7.5 s | Start of the attract mode (frame 472) |
| `1` | The attract mode's music, plays on | From the sport previews (1752) through the title, which fades it out (~3600) |
| `2` | Plays on | After the demonstration (4330): the winnings and rankings |
| `3`, `4`, `7`, `8`, `9`, `A` | Play on | Not yet placed (the games') |
| `5`, `6` | Short | |

The attract mode's demonstrations (soccer, then tennis...) have no music, only the games' sounds. The menu (the title
with a credit in) has none either: a coin stops the attract mode's (FFFF and 1 by `005F78`).

Sounds:

| Code | When | Through |
| --- | --- | --- |
| `E0` | A coin | `006246` |
| `E1`-`E4` | Game select cursor moves and choice | `006202`, `00621A` |
| `E7`, `E8`, `E9` | "Kick Stars!" (E7 confirmed by ear, alone), tennis's and basketball's names, when a sport is chosen | `0063FC` |
| `EA`, `EC` | Title: the old logo's pieces flying in (frames ~2421, ~2437 of a cold start) | `0062B8`, `0062C8` |
| `EB` | Title: as the logo is made, with the white flash (~2554); loud | `0062D8` |
| `40`, `60` | Title: its voice, ~1.7 s each, at its end (~2760) and after a coin | `006302` |
| `46`/`49`, `67`/`6A`, `48`/`4B` | The attract mode's previews of soccer, tennis, basketball, ~1 s each (tables `006408`, `006410`) | `0063CC`, `0063E0` |
| `42` | Mode select | `006358` |
| `0x1xx`, `0x2xx` | The games' sounds (player 1, 2), with a place | `006040` |

## How things were found (for the next ones)

- **Screens at a frame**: `--headless --frames N --shot-every N:prefix` (PNG), with `--movie FILE` for input (lines
  `frame p1 p2`, hex bits: right 1, left 2, down 4, up 8, buttons 10/20/40, Start 400, Coin 800). Coin at 900 and
  Start at 1000 reach the game select by 1190. A contact sheet: `ffmpeg -pattern_type glob -i 'f_*.png' -vf tile=6x5`.
- **Memory at a frame**: `--dump-ram N:file` writes work RAM, `.video`, `.objects` (both banks of the object list:
  x, y, tile, attributes words) and `.regs` (CPS-A, CPS-B, object registers, little-endian words).
- **A variable**: dumps at frames that differ only by one input, then the bytes that follow it (the cursor).
- **Who writes something**: `--cpu interp --watch-writes LOW-HIGH` with `CPS2RECOMP_WATCH_REPORTS=100000000` (the
  default 2,000 reports are used up by the start's memory test). Object RAM is `700000`-`70FFFF`: watching it for a
  tile number found the frame writer.
- **A clock**: three dumps a second apart, the bytes falling by one each time; the clock's seconds digit then the
  code that reads the block (`lea 0xC92(a5)`). `--watch-writes` (the interpreter) stops with Kick Stars on (a port
  hook's call: "instruction FFFF at FEDCBA"), so the listing was searched instead.
- **A frame record's pictures**: the records walk one after another (type 4: 12 bytes and 4 a piece; type 0xC: 12 and
  2 a tile), and one is told apart by its pieces' tiles adding up to its first word. Drawn whole from the graphics (the
  `Game::graphics` buffer) they show what each colour is (a soccer character: hair 13-14, skin 9-12).
- **What draws an object**: from its tile in `.objects`, the frame record in `work/csclub/program.bin.data` (the
  program as data reads see it), the RAM long that points at the record (the slot's `+12`), the routine that loads it.
  A hook on `03C552` printing A6's slot (`+30`, `+03`, `+12`) lists every object drawn in a frame.
- The translator's listing is `work/csclub/program.lst` (`>` marks a block start: a hook must be at one).
- **Data read PC-relative** (`lea x(pc)`, `move x(pc,dn)`) is in `work/csclub/program.bin` (the deciphered program);
  other data reads are in `program.bin.data`. A table read the wrong way looks like noise. (`0260EA` is read as data,
  `003782` PC-relative.)
- **Which sound is which**: a temporary hook on `00602C` and `0060AE` printing D0 and the frame; then a hook that
  returns at once for chosen codes (muting them) and `--audio-dump`, its level in 10-frame bins against the run with
  nothing muted (Python's `wave`): a code's bins drop where it plays. EA and EC are 30-40 frames each, EB the loud
  burst at 2550-2590. **What a code is alone**: write it into the sound queue (`FF9152` + the write index `FF8AFA`, which
  moves on by 0x10, masked 0x3F0, unless it would meet the read index `FF8AFC`) from the frame hook at a silent moment
  (the menu after a coin is silent), then the dump's level: music plays on, a voice ~1.7 s, a jingle ~1 s. A track that
  replaces another cannot be found by muting it (the one before plays on). Clips to listen to: `ffmpeg -ss SECONDS -t 2.6 -i dump.wav clip.wav` (frame / 59.637 s).
- **The title's objects at a frame**: a temporary print in the `DrawObject` hook (handler, index, frame, script).
- Strings are not ASCII in the game's screens (they are graphics); ASCII is only in the debug menus.
