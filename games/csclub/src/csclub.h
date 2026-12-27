// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club (csclub, Europe 971017): what the port knows of the game's memory and code. Every address here
// was found in this set's program (games/csclub/PROGRESS.md says how, and has the rest of the map).
#pragma once

#include "game.h"
#include "lift.h"
#include "machine.h"

namespace cps2recomp::csclub {

// --- Work RAM (A5 = FF8000 throughout the game) ---

// The game select's cursor (word): its place on the screen, 0 Smash Stars (tennis, left), 1 Kick Stars (soccer, the
// middle, where it starts), 2 Dunk Stars (basketball, right). -0x7F48(a5).
constexpr uint32_t kSelectCursor = 0xFF00B8;
constexpr uint8_t kPlaceTennis = 0, kPlaceSoccer = 1, kPlaceBasketball = 2;
// The sports this credit has cleared (byte, 0xBA0(a5)): bit 0 soccer, bit 1 tennis, bit 2 basketball. The select
// screen marks a cleared one "CLEAR!" and its cursor goes past it (002A58, 002A7E); with one left (3, 5, 6) the cursor
// does not move (the jump table at 0029BE); 7 is all three (0319B4 and others). Cleared when a game begins (001E12,
// 001F18) and by the settings' reset (030A08).
constexpr uint32_t kCleared = 0xFF8BA0;
constexpr uint8_t kClearedSoccer = 1, kClearedTennis = 2, kClearedBasketball = 4;

// The objects: slots of 0x80 bytes from FFD03E (A6 in their code). Offsets in a slot:
constexpr uint32_t kSlots = 0xFFD03E, kSlotSize = 0x80;
constexpr uint32_t kObjActive = 0x00;  // byte: in use
constexpr uint32_t kObjIndex = 0x03;   // byte: which of its kind (the select's panels: their place, as kSelectCursor)
constexpr uint32_t kObjFrame = 0x12;   // long: the frame record drawn (ROM, below)
constexpr uint32_t kObjScript = 0x16;  // long: the animation script's next step (6 bytes a step: frame, then time)
constexpr uint32_t kObjX = 0x20, kObjY = 0x24; // words: where it is (screen x + 0x40 for objects)
constexpr uint32_t kObjHandler = 0x30; // long: its routine
// The wipe between screens (after the team select, before a challenger's match, after a goal): a grid of panels, six
// columns of 64 pixels across the board's picture, that turn over one by one (its objects' routine 040B9A). Its pieces'
// palette (no other object uses it then)
constexpr uint16_t kWipePalette = 0x0F;

// --- Code ---

// Draws one object (A6) from its frame record: the record's first word is its pieces (taken from the frame's object
// budget, 0xC70(a5)), the second chooses the writer by a jump at 03C5A4 (0 03C612, 4 03C6DE, 0xC 03C67A), which put the
// pieces in the object list (A4).
constexpr uint32_t kDrawObject = 0x03C552;
// (03C59A: its pieces written, A4 past them: the routine goes on to 03C36A)
constexpr uint32_t kObjectDrawn = 0x03C59A;
// The game select's and mode select's task: its step (+0x10 of its slot) chooses by the jump at 0026E4: 0 002700 the
// game select set up (its own +0x12 0 the first frame), 4 00295A the game select, 8 002B12 a sport chosen, 0xC 002B96
// the mode select set up, 0x10 002C60 the mode select, 0x14 002D22
constexpr uint32_t kSelectSetUp = 0x002700;
// The game select's buttons (in 0029A2, after the controls are read into D7 by 002E68: bits 4-6 the buttons, which
// choose the sport under the cursor at 0029F0; bit 0 right, 1 left)
constexpr uint32_t kSelectButtons = 0x0029A6;
// The mode select (1P PLAY / 2P VS, after a sport is chosen) reads its controls here, each frame it is up
constexpr uint32_t kModeSelectControls = 0x002C7C;
// The sport backgrounds. 01243C: scroll 3's pattern and its palette (page 3, entry 0) for the sport in D0 (0 soccer, 1
// tennis, 2 basketball, 3 Capcom Sports Club's own, the title's and the game select's; 4-8 others); tilemaps from
// 010C38 and palettes from 007B54 by the table at 0124B8. 0123C8: scroll 2's map palette (page 2, entry 0) for the one
// in D1, from the table at 01240E (0 007394 green ... 3 007354 blue); 0123BA chooses 3 unless FF8BDB is set, then
// FF8BF2's.
constexpr uint32_t kScroll3Background = 0x01243C, kScroll2MapPalette = 0x0123C8;
constexpr uint8_t kBackgroundClub = 3;
// Capcom Sports Club's own colours as the loaders take them: the map's and the pattern's
constexpr uint32_t kClubMapPalette = 0x007354;
constexpr uint32_t kClubPatternPalette = 0x007BF4;
// A fade from white, a step (A2 the colours, A1 where they go in the palette, D5 how many palettes: the title's fade
// in, 025D9E, by its table at 0260EA, read as data: 914000 from 009814 (8, the objects'), 914100 from 006614, 914200
// from 066CA6, 914240 from 00C814 (14), 914800 from 007354 (the map), 914C00 from 007BF4 (the pattern))
constexpr uint32_t kFadeFromWhite = 0x025DDA;
// Palettes from ROM into the palette (A0 the colours, D0 the first palette, D1 how many; each colour's brightness kept
// as video memory has it): 02639E the objects' page, 0263A8 page 1, 0263B2 scroll 2's, 0263BC scroll 3's (all at
// 0263C2)
constexpr uint32_t kLoadObjectPalettes = 0x02639E;
// The title logo's eight object palettes (the title loads them with 02639E at 0121E8, and fades them in from white)
constexpr uint32_t kTitleLogoPalettes = 0x009814, kTitleLogoPaletteCount = 8;
// The sport chosen (byte, 0xBF2(a5): 0 soccer, 1 tennis, 2 basketball), and whether the map is the sport's (0xBDB(a5))
constexpr uint32_t kSport = 0xFF8BF2;
constexpr int kSportSoccer = 0, kSportTennis = 1, kSportBasketball = 2;

// Each sport as a game of its own (Sports), by kSport...: its logo (the routine 0036C2's, by its scripts at 003912:
// frame 1FBF6A Kick Stars, 1FC0D2 Smash Stars, 1FBDAA Dunk Stars, all at x 256, y 144) and its four palettes (the table
// at 003782); its background (01243C's and 0123C8's number) and their colours as the loaders take them (the map's from
// the table at 01240E, the pattern's from 007B54 by the table at 0124B8); its name said (E7-E9); its place on the game
// select
constexpr uint32_t kSportLogoFrame[] = {0x1FBF6A, 0x1FC0D2, 0x1FBDAA};
constexpr uint32_t kSportLogoPalettes[] = {0x009994, 0x009A14, 0x009914};
constexpr uint32_t kSportMapPalette[] = {0x007394, 0x0073B4, 0x007374};
constexpr uint32_t kSportPatternPalette[] = {0x007C34, 0x007C54, 0x007C14};
constexpr uint16_t kSportVoice[] = {0xE7, 0xE8, 0xE9};

// Set (st) after the palette in video memory is changed (the loaders at 02639E-0263E6 do)
constexpr uint32_t kPaletteChanged = 0xFF8B4E;
// The object palettes (page 0 of the palette at 914000: 16 colours of a 4-bit brightness and RGB a word, 32 bytes each)
constexpr uint32_t kObjectPalettes = 0x914000;
// The game select's left and right (in the routine at 0029A2, run every frame of the screen): the jump table at 0029BE
// comes here unless one sport is left; it moves the cursor (002A3A right, 002A64 left) past the cleared ones.
constexpr uint32_t kSelectMove = 0x0029DE;

// Sound: 006020 asks for the sound in D0 (when the demonstrations' sound is on or a game is played: FF8BE2, FF8BDE),
// into the queue (005F8C: 16-byte entries at FF9152, the write index at FF8AFA, the read index at FF8AFC); 0060AE the
// same with its fields (+4 D2, +6 D1, +7 D3, +8 D4; 006020 puts 0 at +4 and 0x10 at +6); 006040 with a place (D1), the
// games' sounds. 005E90 asks for music (D0; not while FF8C18 is set). A small routine for each sound at 0061DE-006450.
constexpr uint32_t kRequestSoundPlaced = 0x0060AE;
constexpr uint32_t kSoundQueue = 0xFF9152, kSoundQueueWrite = 0xFF8AFA, kSoundQueueRead = 0xFF8AFC;
constexpr uint16_t kSoundEntry = 0x10, kSoundQueueMask = 0x3F0;
// An entry: +0 the sound, +2 a word, +4 a word (006020: 0), +6 its place (006020 and 005E90: 0x10, the middle), +7 a
// byte, +8 a long; 005E90's are all 0 but +6
constexpr uint8_t kSoundPlaceMiddle = 0x10;
// Whether sounds are taken (005F78: any of them set; 006020 and 0060AE look at the last two), and no music (005E90)
constexpr uint32_t kSoundAlways = 0xFF8BE5, kSoundDemonstrations = 0xFF8BE2, kSoundPlaying = 0xFF8BDE;
constexpr uint32_t kMusicOff = 0xFF8C18;
// The music (by 005E90): 26 the opening (7.5 s, at the start), 1 the attract mode's (from its sport previews through
// the title), 2 after the attract mode's demonstration (the winnings); 3, 4, 7, 8, 9, A also play on (the games', not
// yet placed); 5, 6 short. The menu (the title with a credit in) has none: a coin stops the attract mode's (FFFF, 1 by
// 005F78).
constexpr uint16_t kMusicAttract = 0x0001;
// The title's sounds: EA and EC its logo's pieces flying in (0062B8, 0062C8), EB as its logo is made (0062D8, by
// 0060AE); its voice, 40 then 60 (006302), when a title object's countdown (+2C, 01D37C) ends: as the title is done in
// the attract mode, and as a coin brings the title back. Each about 1.7 s alone.
constexpr uint32_t kTitleVoice = 0x006302;
constexpr uint16_t kTitleLogoSound = 0xEB;
// Others: E7 "Kick Stars!", E8 tennis's, E9 basketball's name (006418, by 0063FC when a sport is chosen); E1-E4 the
// game select's cursor and choice; E0 a coin; 46/49, 67/6A, 48/4B the sport previews' (soccer, tennis, basketball:
// tables 006408 and 006410, 40/60 being Capcom Sports Club's own); 42 the mode select's. Credits (byte); FF8C21 counts
// coins
constexpr uint32_t kCredits = 0xFF8AE9;
// Free play: FF8BDA set, Start needs no credit (001DE0) and the title waits for none (001CD8). The game sets it from its
// settings record (FF025E, the settings memory's copy: 02766E) as it loads it (02774C): the coin mode, +0x20 less its
// bit 0, 0x24 free play
constexpr uint32_t kFreePlay = 0xFF8BDA, kSettingsRecord = 0xFF025E, kSettingCoinMode = 0x20;
constexpr uint8_t kCoinModeFreePlay = 0x24;

// --- ROM: frame records (header word count, word writer, ..., then the pieces: tile, attributes) ---

// The title's "STARRING / BASKETBALL TENNIS & SOCCER", one record of two block objects (tile 63B0, 16x1 blocks, and
// 638B, 5x1, palette 3), held by the script step at 01D5F4 (the title's scripts from 01D53A).
constexpr uint32_t kTitleStarringFrame = 0x1FB4EE;

// The title's objects: all with the routine 01D270 and scripts from 01D53A (word offsets at 01D540). The logo
// (kObjIndex 0, frame 1FBCE6 at the end of its script, 01D552) at x 256, y 160; the three characters, indices 11-13
// (frames 1F8954 basketball, 1F8974 tennis, 1F8920 soccer); the "STARRING" line (index 0, kTitleStarringFrame). Its
// "PRESS START", "CAPCOM" and "CREDIT" are another routine's (01D5FC, palettes 13 and up).
constexpr uint32_t kTitleHandler = 0x01D270, kTitleScripts = 0x01D53A, kTitleScriptsEnd = 0x01D600;
// Kick Stars' logo ("KICK STARS / CAP'S MINISOCCER"), shown when soccer is chosen: the object with the routine 0036C2,
// frame 1FBF6A (87 block objects, palettes 0-3 plus its 0x2F, which it sets to 0x16), at x 256, y 144. Its four
// palettes for soccer are at 009994 (the table at 003782, read PC-relative: 0 009994 soccer, 1 009A14 tennis, 2 009914
// basketball).
constexpr int16_t kKickStarsLogoX = 0x100, kKickStarsLogoY = 0x90;
constexpr uint32_t kObjPaletteAdd = 0x2F; // byte: added to every piece's palette (03C726)
// The same routine (0036C2) draws the sports' little logos in the mode select's corners (+2, kObjKind, 1: made at
// 002BA2): index 1 Capcom Sports Club's (x 128, y 48, frame 00399C), index 0 the sport's (x 384, y 48)
constexpr uint32_t kSportLogoHandler = 0x0036C2;
constexpr uint32_t kObjKind = 0x02; // byte: which kind of its routine's objects
constexpr uint8_t kSportLogoSmall = 1;
// The game select's panels: one object each, with this routine, its kObjIndex its place (kPlace...); each draws its
// whole panel (border, picture and logo) from one frame: 1F7DC0 tennis (88 pieces), 1F7D00 soccer (100), 1F7C30
// basketball (92). The screen's other objects: its heading plate (handler 00354E kind 1, frame 1F6E0C) and "GAME
// SELECT" on it (00354E, 003692), the countdown's digits (0033DC, frames 0034CC and 003520, low ROM).
constexpr uint32_t kPanelHandler = 0x002F24;


// --- The mode select (1P PLAY / 2P VS; Soccer co-op adds 2P VS CPU) ---

// The cursor (word, -0x7F44(a5)): 0 1P PLAY, 2 2P VS; the port's third, 4, 2P VS CPU. Moved by left (002CBA) and right
// (002CAA), each an eori #2, then the palettes again (002F06) and a sound (006202); chosen at 002D96 (non-zero: 2P VS:
// BF1 2, BDC and BDB 3, BE1 2, C00 at random).
constexpr uint32_t kModeCursor = 0xFF00BC;
constexpr uint16_t kModeOnePlayer = 0, kModeVersus = 2, kModeCoop = 4;
constexpr uint32_t kModeRight = 0x002CAA, kModeRightOn = 0x002CB4, kModeLeft = 0x002CBA, kModeLeftOn = 0x002CC4;
constexpr uint32_t kModePalettes = 0x002F06, kModeChosen = 0x002D96;
// Its set-up has made its objects (002B96-002C44), the select task in A6 just after
constexpr uint32_t kModeSetUpDone = 0x002C48;
// A panel: routine 0030C8, kObjIndex 0 1P's picture (frame 1F89F0, palettes 0-2), 1 1P's border and "1P PLAY" (1F8A70,
// palette 3), 2 2P's border and "2P VS" (1F8ACC, palette 7), 3 2P's picture (1F8A34, palettes 4-6); +2F from the table
// at 003142 (0, 3, 7, 4). Each 128 pixels wide; +58 its x when settled (1P 0xC4, 2P 0x13C), x = +58 and a swing when
// not chosen, y = 0x90 - (+28 >> 1), +28 going to 0 when chosen, 0xF when not (003152: chosen if (index & 2) is the
// cursor: 00316A, else 003186). +28 under 5: drawn in front (011CF4), else behind (011CDA).
constexpr uint32_t kPanelHandlerMode = 0x0030C8, kPanelSettledX = 0x58;
constexpr uint32_t kPanelChooses = 0x003152, kPanelChosen = 0x00316A, kPanelNotChosen = 0x003186;
constexpr int16_t kPanelLeftX = 0x88, kPanelMiddleX = 0x100, kPanelRightX = 0x178;
// The palettes 002F06 loads (by 02639E, from the table at 004398 for the cursor 0, 0043B8 for another): the 2P
// picture's bright CA34, dim CAF4 (palettes 4-6), its border dim CB54 (7; chosen, it flashes through CB74-CBD4: 002CCA)
constexpr uint32_t kVersusPictureDim = 0x00CAF4, kVersusBorderDim = 0x00CB54;
constexpr uint8_t kVersusPicturePalette = 4, kVersusBorderPalette = 7;
// The third panel's palettes (unused on this screen), its picture's and its border's: the 2P panel's, 0x10 on
constexpr uint8_t kCoopPaletteAdd = 0x10;
// A frame record the writer at 03C6DE draws (its type 4): +6 a word, its pieces; +8 a long, their places (words x, y:
// the first from the object's place, each after from the one before); from +12 the pieces (tile, attributes). The
// piece's palette: +6(a6) bit 7 one of its own (its low 5 bits), else the piece's plus +2F(a6); +7(a6) set: drawn
// mirrored
constexpr uint32_t kFramePieces = 6, kFramePlaces = 8, kFrameFirst = 12;
constexpr uint32_t kObjOwnPalette = 0x06, kObjMirrored = 0x07;
// The 2P border's frame and its "2P VS" label (a piece of 6 x 2 tiles, the purple plate with the letters on it:
// 1F8ACC's ninth piece, at -48, 48 from the border's place). In the border's palette: 0-3 the letters' stripes (by the
// column, two pixels each: (7 - x / 2) & 3), which flash in turn when the panel is chosen (002CCA), 4-7 their darker
// edges, 8-B the plate's striped edges, C the outline, D shadow, E the purple plate, F clear; its rows 0-4 are clear,
// its inside rows 10-25, columns 2-92
constexpr uint32_t kVersusBorderFrame = 0x1F8ACC;
constexpr uint16_t kVersusLabel = 0x58D0;
constexpr int kLabelTilesAcross = 6, kLabelTilesDown = 2;
constexpr int kLabelInsideTop = 10, kLabelInsideBottom = 25, kLabelInsideLeft = 2, kLabelInsideRight = 92;
constexpr uint8_t kLabelFill = 0xE, kLabelOutline = 0xC, kClear = 0xF;
// The third panel's label, "CO-OP": tiles the port makes (MakeCoopLabel) where the board has none, the first 0x10000
// tiles (the set's graphics start at the second: @800000), which an object reaches with its y word's bank bits 0 (the
// game's own objects have 0x2000: kObjectBankBits, tile + 0x10000)
constexpr uint32_t kCoopLabel = 0xFE00, kObjectBank = 0x10000;
constexpr uint16_t kObjectBankBits = 0x2000;
// The yellow font's colours (palette 0x11): E its outline, F clear, the rest its body (yellow to white, top to bottom)
constexpr uint8_t kFontOutline = 0xE;
// The object pool's allocator: a free slot in A0, D0 1; none: Z (its count of free slots at FFA6C6)
constexpr uint32_t kTakeObject = 0x011D28, kFreeObjects = 0xFFA6C6;
// The yellow italic 16-pixel font (palette 0x11): 0-9 at 2100, A-Z at 210A, "-" 2133
constexpr uint16_t kFontYellow = 0x2100, kFontDash = 0x2133;
constexpr uint8_t kTextPalette = 0x11;
// Where objects' places go in the object list: x + 0x34(a6) | FFA6B6 (the bank, copied to FF06F6), y 0x100 - (0x36(a6)
// - y - FF06EC), its budget (FF8C70) less one a piece
constexpr uint32_t kObjListBank = 0xFFA6B6, kObjListCameraY = 0xFF06EC, kObjBudget = 0xFF8C70;
constexpr uint32_t kObjScreenX = 0x34, kObjScreenY = 0x36;
// The draw routine's own (03C552): the list's x bits for this object (FF06F6: FFA6B6's, or +2E's low 3 bits as bits
// 13-15 when +2E is negative), no budget kept when FF06FC is set, +2F added to a piece's attributes (not a character's)
constexpr uint32_t kObjNoBudget = 0xFF06FC, kObjBankOwn = 0x2E, kObjShown = 0x01;
// Frame records (+12 of an object): +0 its tiles (the budget), +2 its writer (0 one piece, 4 pieces, 0xC tiles), +6
// the pieces (type 4: tile and attributes each, from +12) or the attributes (type 0xC: its tiles from +12), +8 the
// places (the first's x and y, then each next's from the last). Type 4 for a character (A6 below the ball, FFB5FE)
// by 03C814: a piece's palette not 4, 5 or E has its team's two added (+6D x 2); +6 negative its own. Mirrored (+7):
// x = +34 - the place - the piece's width, flipped
constexpr uint16_t kFrameFour = 0x4, kFrameTiles = 0xC;
// The soccer characters' frames (type 4) and the ball's (types 0xC and 4: the ball 14 pixels across)
constexpr uint32_t kCharacterFramesFrom = 0x21E000, kCharacterFramesTo = 0x22A000;
constexpr uint32_t kBallFramesFrom = 0x21EAE0, kBallFramesTo = 0x21ED90;

// --- A soccer match (Kick Stars; PROGRESS.md "Soccer match") ---

constexpr uint32_t kTeam0 = 0xFFABFE, kTeam1 = 0xFFB0FE, kCharSize = 0x100;
constexpr int kTeamSize = 5; // 0 the keeper, 1-4 field players
constexpr uint32_t kChrActive = 0x00, kChrController = 0x02, kChrState = 0x0A, kChrX = 0x20, kChrY = 0x28, kChrTeam = 0x6D;
constexpr uint8_t kChrTackled = 0x0C; // +0A: knocked down by a slide tackle (03E5EE)
constexpr uint32_t kBall = 0xFFB5FE;
constexpr uint32_t kBallX = 0x20, kBallY = 0x28, kBallVX = 0x38, kBallVY = 0x48, kBallGravity = 0x44,
                   kBallOwner = 0x54, kBallHeld = 0x6B, kBallState = 0xA8;
// (+A8 a word: 0 still, 1 loose, 2 held, 3 a pass in flight, 4 a shot; +44 a long, +54 a word: a character's slot)
constexpr uint16_t kBallLoose = 1, kBallHeldState = 2, kBallPassed = 3;
constexpr uint32_t kBallLooseGravity = 0x6000;
// A pass that lands goes loose here (state 1, gravity 0x6000: 0654E6); the game's own aiming of a pass at its receiver,
// every +C8 frames, +C4 times (064DFA)
constexpr uint32_t kBallLands = 0x0654E6;
// A ball bouncing (064FC8, the ground's friction by 06502E): its rise (D0 into +40), gravity 0x6000, then loose unless
// a shot (065000-06501C)
constexpr uint32_t kBallBounces = 0x065000;
// The game's aiming of a pass at its receiver (+54), from each kind's flight (0648F8-0649B6: every +C8 frames, +C4
// times; +C0 the flight's frames, at 0 a ground pass is loose: 064970 → 0654E6)
constexpr uint32_t kBallAims = 0x064DFA;
constexpr uint32_t kBallVZ = 0x40;
// Game mode (word): 8 before the match, 0xC the kickoff set up, 0x10 the kickoff's wait or a goal, 0x14 play, 0x18 over
constexpr uint32_t kMatchMode = 0xFF8000;
constexpr uint16_t kModeBefore = 0x08, kModeKickoffSetUp = 0x0C, kModeKickoffWait = 0x10, kModePlay = 0x14,
                   kModeOver = 0x18;
// The kickoff: the team kicking (CAF), its player (DA5, 1 or 2: only that player's controls during the wait, 03ED96),
// 0 kickoff / 4 goal (DA6), taken (DAD), the wait's frames (FF070C: at 1 the kick is forced, 03EDAC, into P1's)
constexpr uint32_t kKickTeam = 0xFF8CAF, kKickPlayer = 0xFF8DA5, kKickPhase = 0xFF8DA6, kKickTaken = 0xFF8DAD,
                   kKickWait = 0xFF070C;
constexpr int kKicker = 4;   // field player 4 kicks off, a ground pass to 3
constexpr uint32_t kKickoffWaitControls = 0x03ED9C;
// Players in (bit 0 P1's team, bit 1 P2's), whose controls pass (bits), 1P/challenger/2P VS (0, 1, 2)
constexpr uint32_t kPlayersIn = 0xFF8BDC, kControlsIn = 0xFF8BDB, kTwoPlayers = 0xFF8BF1;
// (the name entry going on: set at 039AF6 after a won match, 00451A once the game is over, cleared as it ends, 030BC6)
constexpr uint32_t kNameEntryOn = 0xFF8B9E;
constexpr uint32_t kControlsP1 = 0xFF8B32, kControlsP2 = 0xFF8B34; // now, before; bits 0-3 right left down up, 4-6 B1-B3
constexpr uint8_t kStickRight = 1, kStickLeft = 2, kStickDown = 4, kStickUp = 8, kButton2 = 0x20, kButton3 = 0x40;
constexpr uint32_t kControlsCopy = 0x03920C; // into FF8C98/FF8C9A, each character's +5E by its +02
// Each character's frame (A6), team 0's then team 1's (04AADC, 04AB04: +5E/+5F the word at FF8C96 + 2 x +02, then here)
constexpr uint32_t kCharacterFrame = 0x04AB28, kChrControls = 0x5E;
constexpr uint32_t kControlsP2Copy = 0xFF8C9A;
// The switching task, team 0's turn: its controls word FF0A60 (P1's), then 049C96 with A6 = FFB70E; back at 049BA6
constexpr uint32_t kTeam0Switches = 0x049B9E, kTeam0Switched = 0x049BA6, kSwitchControls = 0xFF0A60;
// A character touching the ball (A6 the character, A4 the ball): a pass in flight (state 3) is caught by any of the
// passer's teammates (03E3FA); refused by its way out, an rts (03E1EC)
constexpr uint32_t kBallTouch = 0x03E3FA, kBallTouchNone = 0x03E1EC;
constexpr uint32_t kBallMoves = 0x06467A; // the ball each frame
// The AI of a character no human plays (from its action's handlers, 04ADD2 and on): 04FF94 its heading where it runs
// (+E2; 0xFF none: it stands, 04FF86), for every team; 0502AA its script's next move (pass, shoot, tackle: the jump
// table at 0502CE), for a team no human plays (04AE08: its bit not in FF8BDC). +05 the role (0 the keeper, his own at
// 05062E)
constexpr uint32_t kAiHeading = 0x04FF94, kAiScript = 0x0502AA;
// A match's camera (A6 its record: its place across at +20, the scroll screens' from it, and its ends across at +6C and
// +6A, the left and the right; its routine by +08, 0 setting it up, 4 each frame). Soccer's: set up at 040008 (its ends
// C0 and 340, the same on every pitch), each frame 0400C4 (not while a goal is celebrated). Basketball's: one for each
// court (set up at 196B7E, 1970B2, 1973CC: ends -40 and 240, or -20 and 220), each frame from 196C4C (196C1A, 197144
// ... go there), whose ends can be narrowed for a while (196CA0, 196CDC). Their places go to FF8B06 (scroll 2's x) and
// FF8B0E (scroll 3's), the registers' values for the picture (basketball's by 142E94, from FF9606 and FF9686).
constexpr uint32_t kSoccerCamera = 0x0400C4, kBasketballCamera = 0x196C4C;
// (their set ups: soccer's, then each court's)
constexpr uint32_t kSoccerCameraSetUp = 0x040008, kCourtCameraSetUp = 0x196B7E, kCourtCameraSetUp2 = 0x1970B2,
                   kCourtCameraSetUp3 = 0x1973CC;
constexpr uint32_t kCameraRightEnd = 0x6A, kCameraLeftEnd = 0x6C;
// (the scroll screens' x as the frame's code leaves them: FF8AFE, FF8B06, FF8B0E; scroll 3's the camera's place)
constexpr uint32_t kScroll3XValue = 0xFF8B0E;
// (their x as the IRQ writes them to the registers, 0013E8: the picture's, the frame before's values; a basket's flash
// puts scroll 3's there alone)
constexpr uint32_t kScroll1XNext = 0xFF8B00, kScroll2XNext = 0xFF8B08, kScroll3XNext = 0xFF8B10;
// The debug switches (FF8B37, from 8040B0 each frame, 001522; FF8B36 from 8040B1): bit 4 the radar (03C164, 03CCFE),
// set as the match's objects are about to be drawn (03C14A)
constexpr uint32_t kDebugSwitches = 0xFF8B37, kMatchObjectsDrawn = 0x03C14A;
// Test mode begins (028D54's task, 028D7E): the developers' test menu (02ADC2, its strings by 02D848 from the table
// 02F202: TEST MENU with 13 rows) when player 1 holds Shot (FF8B32 bit 4) and FF8C17 is set or FF8BA2 is 1; else the
// operator's (028D8E; strings by 0294F0 from 02DAFC: 9 rows)
// (028D66: the test mode's task waking, each frame, till FF8BE0 is set)
constexpr uint32_t kTestModeBegins = 0x028D66, kTestModeOn = 0xFF8BE0, kDebugTestMode = 0x02ADC2;
constexpr uint8_t kDebugRadar = 0x10;
// The match clock (FF8C92-FF8C95: minutes, tens, units, the second's frames; 2'00" set at 0780E4, 3'00" for 2P VS):
// ticked each frame at 078230 (the second's frames from FF0AF2, the seconds' digits borrowed, time up at 0'00"), then
// drawn at 07828A (07829C a sound at 1'05"). Another sport's copy ticks at 1E1EDE, drawn at 1E1FA6
constexpr uint32_t kMatchClock = 0xFF8C92, kClockTicks = 0x078230, kClockDrawn = 0x07828A, kClockTicksOther = 0x1E1EDE,
                   kClockDrawnOther = 0x1E1FA6;
constexpr uint32_t kChrRole = 0x05, kChrHeading = 0xE2;
// The scores (words): team 0's, team 1's
constexpr uint32_t kScoreZero = 0xFF8CB4, kScoreOne = 0xFF8CBA;
// Injury time: at 0'00" the clock's task (078230) sets its frames (FF0AF0: 0x4B0, 20 seconds at most) and goes on to
// its step 4 (07830A), each frame: both its frames and the stoppages' (FF8CD4) counted down, on (0783B8) while neither
// has run out; then the match ends (078318), but only in play (mode 0x14, its steps FF8002 and FF8004 0) and not with a
// shot in the air: the results' tallies, then the mode to 0x18 (078390). 0783B8 draws its label (tile 2764 "INJURY
// TIME", 2760 "LOSS TIME" with FF8C0B 0: four across, palette 0x11) in the clock's place, x 0xE0E0 y 0x2018 (the bank's
// bits, 0x2000, the list's own: kInjuryLabelY without them), then returns
constexpr uint32_t kInjuryTime = 0x07830A, kInjuryGoesOn = 0x0783B8, kMatchEnds = 0x078318;
constexpr uint32_t kInjuryFrames = 0xFF0AF0, kInjuryStoppages = 0xFF8CD4, kMatchStep = 0xFF8002, kMatchSubStep = 0xFF8004;
constexpr uint16_t kInjuryMost = 0x4B0;
constexpr uint16_t kInjuryLabelX = 0xE0E0, kInjuryLabelY = 0x0018;
// (the clock, FF8CAA: 0 stopped by a goal, 03EE46; 1 shown, still, by the kickoff's set up, 03942C (FF8BEF cleared
// there too); 2 going, as the kick is taken, 03EDC0: the clock's task, 0780A8)
constexpr uint32_t kClockOn = 0xFF8CAA, kMatchPaused = 0xFF8BEF;
// The time's announcements (an object, routine 04952C, made at 049498 as the clock reaches 2'30", 2'00" ... 0'01"): at
// 0'01" (its +50 0x100) "INJURY TIME" across the screen, frame 0497C2 (type 4: 1 x 2 "I", 5 x 2 "NJURY", 4 x 2 "TIME",
// palette 0x11), 0497AA "LOSS TIME" with FF8C0B 0: whether there will be injury time or not
constexpr uint32_t kInjuryTimeFrame = 0x0497C2, kLossTimeFrame = 0x0497AA;
// Their fonts: the announcements' (16 x 32: a letter's top tile and the one under it, +0x10), L O S T I M E N J U R Y
// from 2844; the label's (8 x 16, 2-pixel strokes), its L the first of "LOSS TIME" (2760)
constexpr uint16_t kBigFontL = 0x2844, kBigFontO = 0x2845, kBigFontE = 0x284A, kBigFontN = 0x284B;
constexpr uint16_t kLabelFontL = 0x2760;
// The boot screen (after the memory test): each region's three lines (from 0236E6; each a word, its row, its colour,
// the text, FE the next line, FF the end), the first "      C A P C O M   S P O R T S   C L U B" (41 characters; the
// version "9 7 1 0 1 7" under it, centred on the same column), in eight copies
constexpr uint32_t kBootTitles[] = {0x0236F3, 0x023762, 0x0237D1, 0x023840, 0x0238B1, 0x023920, 0x02398F, 0x0239FF};
constexpr uint32_t kBootTitleSize = 41;
// Scroll 1's texts (8-pixel letters): 022E4C writes text D1 (the table 023674 of word offsets; each line x, y, colour,
// the letters, FE the next line, FF the end; D1 negative clears it, 022E90), each letter 0x3300 + its character, at
// 906408 + x * 128 + y * 4 (022EC2: a column of 32 rows, a cell a code and its colour). The title's "PRESS 1P OR 2P
// START" (text 0x17, by 00593E with the credits) at x 0x0E, row 0x16 (y 176), its colour 2 (scroll 1's page)
// (scroll 1's letters in the graphics: 64 bytes a code, from the second 8 MB, each row's left half)
constexpr uint32_t kScroll1Graphics = 0x800000;
constexpr uint32_t kScroll1Cells = 0x906408, kScroll1Column = 128, kScroll1Row = 4;
constexpr uint16_t kScroll1Letters = 0x3300;
constexpr uint32_t kPressStartRow = 0x0247F3; // (the text's row byte)
constexpr uint8_t kPressStartColumn = 0x0E, kPressStartLetters = 20, kPressStartLine = 0x16;
// The objects' list each frame (03C0FA): its budget set (0x341, less 0x80 with the debug switches' bit 5), then from
// 03C130 A4 at 708010, and the budget less 0x110 more when FF9E4E is set
constexpr uint32_t kObjectListBegins = 0x03C130, kObjectListFirst = 0x708010, kObjectListMore = 0xFF9E4E;
constexpr uint16_t kObjectListMoreBudget = 0x110;
// --- Teams (PROGRESS.md "Teams") ---
//
// A team select slot (a flag's place) is turned into a country by the table FF8B50 points at (B50[slot]; the region's,
// 07884A here: Germany, Japan, Italy, France, Spain, Mexico, Argentina, Brazil, then STAR as slot 8, the hidden ninth,
// and 9, the bonus match's); nearly all of a team's data is the country's (0x00-0x16, the sports' own list).
constexpr uint32_t kSlotCountry = 0xFF8B50;
// The team select (task 044C9E): its set up (044DBE; hooked at 044DD4, after it) clears FF8C1A then sets it to 1 when
// STAR is unlocked (FF8BFA): the nine-flag layout, read at 044E78 (hooked: the 16-team layout's); the players' structs
// FF0988, FF099C (+1 controls new, +2 before, +4 the slot under the cursor); FF0A06 the layout (1E413A + FF8C1A x 8:
// word the flags less one, word 0, long the neighbours, 2 bytes a slot); the flags made at 044EBA, one for each slot
// (their handler 045684, +3 the slot)
constexpr uint32_t kTeamSelectSetUp = 0x044DD4, kTeamSelectLayout = 0x044E78;
constexpr uint32_t kNineFlags = 0xFF8C1A, kTeamLayout = 0xFF0A06;
// Every sport's secret team there (byte, 0xBFA(a5)): set by 01293E (a date, or BA2 3), read as each sport's select is
// set up, into its own byte: soccer's 0xC1A (044DC6), tennis's 0xC1B (1347C2), basketball's 0xC1C (194C62)
constexpr uint32_t kSecretUnlocked = 0xFF8BFA;
// The 1P tournament's wins (FF8C9C: 3 the title, 4 the bonus match against STAR won too, 0396C8) and its goal
// difference (FF8CC2, added up at 0396BE); 15 or more after the third win (or BA2 3) sets FF8CD2 to 1 (0396EE): the
// bracket shown 120 frames (039370), then "HERE COMES NEW CHALLENGER!" (mode 0x1C; FF8CD2 2) and EXTRA STAGE, STAR
// The cursor moved (04534E: A4 the player's struct, D7 its new presses: bit 0 right, 1 left), a flag placed (0456BE:
// +34 from A0's table by D0, the slot x 2: 456F8, eight, or 45708, nine; +36 8), sliding up (04571A: 2 a frame to 0x30,
// then its next step, 04572C), a cursor placed over it
// (045A16: D1 the slot, +34 the same tables', +36 0x30)
constexpr uint32_t kTeamCursorMoves = 0x04534E, kFlagPlaced = 0x0456BE, kFlagSlides = 0x04571A, kFlagSlidesOn = 0x04572C;
constexpr uint32_t kTeamCursorPlaced = 0x045A16;
constexpr uint32_t kFlagsNine = 0x045708; // (the eight-flag layout's, STAR locked: 0456F8)
// (the plate under the flags: 0457BA, frame 1F8C00; 04560A is the "TEAM SELECT" heading's, at the top)
constexpr uint32_t kFlagHandler = 0x045684, kFlagPlateHandler = 0x0457BA, kTeamHeadingHandler = 0x04560A;
// (the plate's frame: 336 x 32, its top row a 4-pixel border then stone, its bottom row stone then a border; the port's
// stone tiles, bank 0)
constexpr uint32_t kFlagPlateFrame = 0x1F6ECC;
constexpr int kPlateBorder = 4;
constexpr uint16_t kPlateStone = 0xFB00;
constexpr int kFlagsRowY = 0x30;
// The team shown over the flags, a player's (moved up for a second row of flags): its big flag (045B82), portrait
// (045A64), frame (045BFE), name (045CFE), type (045EFE), its underline (045FA6) and "TEAM TYPE" (046018)
constexpr uint32_t kTeamShown[] = {0x045B82, 0x045A64, 0x045BFE, 0x045CFE, 0x045EFE, 0x045FA6, 0x046018};
// The countdown's digits, a sprite list (0451FC: D5 x, D6 0x2000 | y 0xA4)
constexpr uint32_t kTeamCountdownDigit = 0x0451FC;
constexpr uint16_t kTeamCountdownY = 0x20A4;
// The 1P tournament's draw (046410, the first time: 046496 just after its random number): slots 0-7 are its eight teams
// (B50[slot]), placed by B58 and one of 16 shuffles (013180); the player's slot C96 (P1) or C97 (P2): 8 (STAR) is
// played as 7 with the table B54. Then C97 is each round's opponent (0467B8), 9 the bonus match's (04675E: STAR)
constexpr uint32_t kTournamentDraw = 0x046496;
constexpr uint32_t kTeamOneSlot = 0xFF8C96, kTeamTwoSlot = 0xFF8C97;
// The game's random numbers (01183A: FF8C90 x 5 + 0x3711)
constexpr uint32_t kRandom = 0xFF8C90;
// Countries (the sports' list)
constexpr uint8_t kJapan = 0x00, kKorea = 0x01, kChina = 0x02, kTaiwan = 0x03, kSingapore = 0x06, kUnitedKingdom = 0x0A,
                  kRussia = 0x0F,
                  kCanada = 0x10, kUsa = 0x11, kAustralia = 0x15, kStar = 0x16;
// Where the port's own tables go: the program ROM's unused end (FF from 26EB7A on), read as data
constexpr uint32_t kPortTables = 0x26F000;

// --- A country's data (by its number in the sports' list) ---
// Kits, 16 colours a country (038EAE team 0's, 038F10 team 1's, into palettes 0-1 and 2-3): the shirts (0-3 the shirt,
// 4-6 its other part, 7-8 the shorts, 9-12 skin, 13-14 hair), the keepers' (and the like); and the change kits, team
// 1's when both are the same team (or, here, close: 038F76, its tables chosen in A0/A4, D1 its country, D0 team 0's)
constexpr uint32_t kKitShirts = 0x066EA6, kKitKeepers = 0x067466, kKitShirtsChange = 0x067186, kKitKeepersChange = 0x067746;
constexpr uint32_t kKitSize = 32, kKitSkin = 9, kKitHair = 13, kKitShirtMain = 2, kKitShirtOther = 5;
constexpr int kKitsClash = 8; // (the two shirts' colours this close, red, green and blue apart in all)
constexpr uint32_t kTeamTwoKit = 0x038F76;
// The portrait (one drawing for every team, 0789CA): its four palettes a country, and when both players have the same
// team, the second's (loaded 045AF6/045B30, 042668, 0429EA)
constexpr uint32_t kPortraitColours = 0x009F14, kPortraitColoursSame = 0x00AA94, kPortraitSize = 0x80;
// A country's team type (a byte; 0, 1, 8 offensive, 2-3 balanced, 4-5 defensive, 6-7 counter-attackers: its skills,
// 03D118, and places, 03E016, are the type's), and its strength for the tournament's other results (046652: two words)
constexpr uint32_t kTeamTypes = 0x0788E8, kTeamStrengths = 0x03DA3A;
constexpr uint8_t kTypeOffensive = 1, kTypeBalancedOther = 2, kTypeBalanced = 3, kTypeDefensive = 5;
constexpr uint8_t kSpain = 0x0E;

// A country's flags and names: scripts (6 bytes: the frame, a long, then two bytes), in tables of word offsets from
// the table, by country: the small flag (1E39B8; a one-piece frame, type 0: +6 the attributes, +8 its place, +12 the
// tile: a 2 x 1 picture), the name (1E3EE8: a picture 3 to 5 tiles wide), the portrait's big flag (0789F2: type 0xC,
// one palette at +6, a tile word each from +12, its places at +8), the VS screen's big flag (1E3BCE: type 4, 12 x 6)
// and name (078DAA: type 4, the yellow font's letters, 16 pixels apart, 0791CC). Their palettes: the small flag's 0x9B
// + 013200[country] (an object's own: 0x1B-0x1F), the big flags' 009B34 + 01321A[country] x 32 into 0x14/0x15 (013080).
// The names' indents: the team select's 013266 (words), the VS screen's 0791F8 (words: (11 - letters) x 8)
constexpr uint32_t kNamePictures = 0x1E3EE8, kVsNames = 0x078DAA;
constexpr uint32_t kNameIndents = 0x013266, kVsNameIndents = 0x0791F8;
// (a one-piece frame's, type 0: +6 its piece's attributes, +8 its place, +12 its tile; where a type 4 frame has its
// pieces' count, places and first piece)
constexpr uint32_t kFramePieceAttributes = 6, kFramePiecePlace = 8, kFramePieceTile = 12;
// The team select's names: each name's picture placed so that its middle is at 40 (the frame's place); player 1's at x
// 0x50 less the indent (045D2C), player 2's at 0x160 plus it (045D54): the names start at 81 (player 1's) and end at
// 431 (player 2's). The indent is a byte's worth (045D4A loads the slot into the word's low byte). 045CFE the name's
// object's handler
constexpr int kNameMiddle = 40, kNameLeft = 81, kNameRight = 431, kNamePlayerOne = 0x50, kNamesMiddle = 0x100;
constexpr uint32_t kTeamNameHandler = 0x045CFE;
// The score bar's name and small flag (012794 team 0's, 0127C8 team 1's): 16 bytes a country at 12D5A, two entries of
// x, y (added to 0xE0C8/0xE138, 0x20B0: the y's bank bits too), tile, attributes
constexpr uint32_t kScoreBar = 0x012D5A;
constexpr uint16_t kScoreBarNamePalette = 0x13;
// The port's frames for the VS screen's names (the program ROM's unused end, after the teams' tables)
constexpr uint32_t kMadeFrames = kPortTables + 0x100;

// Player 2's credit and Start while a game is played: joins, or a challenger (001EA2; on at 001EAE without it)
constexpr uint32_t kJoinPlayer2 = 0x001EA2, kJoinPlayer2Not = 0x001EAE;
// The players' prompts ("INSERT COIN", "PRESS START", "JOIN IN!"... from the table at 024C80: player 1's at the top
// left, x 0x46, player 2's at the top right, 0x166): 8 entries kept at FF9E74 as the object list has them, copied into
// it each frame at 03C45E
constexpr uint32_t kPromptsCopied = 0x03C45E, kPrompts = 0xFF9E74;
constexpr int kPromptEntries = 8;
constexpr uint16_t kPromptRight = 0x100, kPromptTop = 0x30;
// Each player's prompt object (A4, +2 its player: 0 or 1) reads the Start presses by 011A86 (FF8B2C new against FF8B2D:
// D0 0 none, 1 player 1's or both, 2 player 2's) then compares D0 less 1 with +2: at 0049CE and 00482E as its TRY AGAIN
// counts down (on at 0049D4, 004834), at 004D5A as it waits for a game of its own (on at 004D60)
constexpr uint32_t kTryAgainOne = 0x0049CE, kTryAgainOneThen = 0x0049D4, kTryAgainTwo = 0x00482E,
                   kTryAgainTwoThen = 0x004834, kOwnStart = 0x004D5A, kOwnStartThen = 0x004D60;
constexpr uint32_t kStartButtons = 0xFF8B2C, kStartButtonsBefore = 0xFF8B2D, kPromptPlayer = 0x02;
// EXTEND PLAY (the tournament won, after the ending; player 1's prompt object, its step 0x24 at 004F82): the sport
// marked cleared (004FA4, into FF8BA0; all three: on at 00512E), CONTINUE or END read from player 1's controls when
// FF8BDB has his bit (00509E), else player 2's; CONTINUE (FF00C6 0) takes the players in from whose controls pass,
// FF8BDB into FF8BDC (00510A), then the game select (002700) and the team select. 034262 (a screen's task) reads the
// buttons of player FF8BDB (FF8B32 + (FF8BDB - 1) x 2) The marker over a controlled character (03C928; hooked at
// 03C952, past its early ways out): A1 its tiles, by team (+6D) and whether the team is a player's (BDC): 03CE22 team 0
// player "1P", 03CE2A team 1 player "2P", 03CE32 team 0 CPU, 03CE3A team 1 CPU "COM"; 4 frames, by FF06FA; one piece
// 3x1 blocks, palette 8 (attributes 0x208) at +34 - 0x18
constexpr uint32_t kMarker = 0x03C952, kMarkerFrame = 0xFF06FA;
constexpr uint32_t kMarkerOne = 0x03CE22, kMarkerTwo = 0x03CE2A, kMarkerComZero = 0x03CE32, kMarkerCom = 0x03CE3A;
// (co-op's "2P": palette 0xA, which nothing in a match draws with. Not 0x17, at first: a goal's celebration draws its
// fans with it, 0x14-0x17 from 00D314 at 03EEBC, and so do the screens before and after a match)
constexpr uint8_t kMarkerPalette = 8, kMarkerTwoPalette = 0x0A;

// --- The attract mode (its task at 02508C, after the warnings) ---
//
// Three loops, alike but for their sport (soccer, tennis, basketball), then again (0252B8). Each: the opening (Capcom
// Sports Club's bubbles), the sport previews, the title (025792), a fade (026058), a sport's demonstration, its
// ranking, a fade, the winnings of all three sports, a fade (025FFA). The previews, in every loop (025110, 0251B0,
// 025250): a sport's name in letters (02599A soccer, 0259A8 tennis, 0259B6 basketball; their sound by 0063CC) then its
// logo, with the characters of the sports shown so far (025AFE, 025B0C, 025B1A; their name by 0063E0); before
// basketball's logo, the title's galaxy loaded (025C48, which the title does again, 0257D8). The calls after the soccer
// preview (tennis's letters on) and where the previews end (the title next):
constexpr uint32_t kOtherPreviews1 = 0x025118, kOtherPreviews2 = 0x0251B8, kOtherPreviews3 = 0x025258;
constexpr uint32_t kPreviewsDone1 = 0x02512C, kPreviewsDone2 = 0x0251CC, kPreviewsDone3 = 0x02526C;
// (and each loop's calls for soccer's preview, its first, and basketball's letters, its last: one sport alone goes from
// the first to its own, and from after its own to where they end)
constexpr uint32_t kSoccerPreviews1 = 0x025110, kSoccerPreviews2 = 0x0251B0, kSoccerPreviews3 = 0x025250;
constexpr uint32_t kBasketballPreviews1 = 0x025120, kBasketballPreviews2 = 0x0251C0, kBasketballPreviews3 = 0x025260;
constexpr uint32_t kSoccerPreviews[] = {kSoccerPreviews1, kSoccerPreviews2, kSoccerPreviews3};
constexpr uint32_t kTennisPreviews[] = {kOtherPreviews1, kOtherPreviews2, kOtherPreviews3};
constexpr uint32_t kBasketballPreviews[] = {kBasketballPreviews1, kBasketballPreviews2, kBasketballPreviews3};
constexpr uint32_t kPreviewsDone[] = {kPreviewsDone1, kPreviewsDone2, kPreviewsDone3};
// A logo's frames (word, -0x7DAE(a5)): 0x58, 0x68 for the last (basketball's, which also tells its characters, +4 of
// their objects, by D3 = 1); 025B8E makes a character's object (each sport's up to the shown one), 025BFC counts the
// frames down. At the end the last logo stays (025C02: an rts) where the others wipe out (025C0C)
constexpr uint32_t kLogoCharacters = 0x025B8E, kLogoFrames = 0x025BFC, kLogoFramesLeft = 0xFF0252;
// (025B92: on to the next character, the one before: the first made is the shown sport's, D4 0, then D4 set)
constexpr uint32_t kLogoNextCharacter = 0x025B92;
constexpr uint16_t kLogoLastExtra = 0x10;
// The demonstrations (600 frames of a sport's game run by itself: its task 0x80 from 039116 soccer, 079426 tennis,
// 140432 basketball) and the sport's ranking (by 032662, the sport in FF8BF2); 025968 the winnings of all three (its
// sport 3)
constexpr uint32_t kDemoSoccer = 0x025872, kDemoTennis = 0x0258A0, kDemoBasketball = 0x0258CE;
constexpr uint32_t kRankingSoccer = 0x02594A, kRankingTennis = 0x025954, kRankingBasketball = 0x02595E;
constexpr uint32_t kWinnings = 0x025968;
constexpr uint32_t kDemos[] = {kDemoSoccer, kDemoTennis, kDemoBasketball};
constexpr uint32_t kRankings[] = {kRankingSoccer, kRankingTennis, kRankingBasketball};

} // namespace cps2recomp::csclub
