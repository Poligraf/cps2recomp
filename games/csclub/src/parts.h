// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club: what the parts of the game's own sources share. The map of the game is csclub.h (and
// PROGRESS.md); each part keeps its own state, saved with the machine's (online play runs frames again from it).
//
//   game.cpp    the features (Sports, co-op, golden goal, Extra teams), the draw routine's hook (each part says what it
// makes of an object), and
//               the frame and the state, which go through every part
//   sound.cpp   sounds and music written into the game's sound queue
//   title.cpp   the title as Kick Stars': logo, background, palettes, its voices and the menu's music
//   attract.cpp the attract mode, soccer alone
//   select.cpp  the game select run unseen, and the mode select (its third entry, 2P VS CPU)
//   coop.cpp    2P VS CPU: two players on one team against the CPU
//   cheats.cpp  cheats (the CPU team idle, the clock stopped, the debug radar and menu)
//   giants.cpp  cheats drawn: big heads, a giant ball
//   countries.cpp  the new teams' countries made (colours, types), kit clashes
//   flags.cpp   the USA's and the UK's names, spelled
//   teams.cpp   16 teams to choose: the team select's second row, the tournament's draw
//   markers.cpp the markers over the players' characters: co-op's yellow 2P, and at the screen's edge when off it
//   widescreen.cpp  the picture in 16:9, menus and matches
#pragma once

#include "csclub.h"

#include <functional>
#include <vector>

namespace cps2recomp {
class Archive;
class Machine;
}

namespace cps2recomp::csclub {

// The sport the game is, chosen on the Game page (Sports): -1 all three, as the board has them; else kSportSoccer,
// kSportTennis or kSportBasketball alone, as a game of its own (its title, attract mode, straight to its mode select)
int OneSport();
// Kick Stars alone (Sports: soccer): the boot screen's name, its title and attract mode, the markers' arrows
bool SoccerOnly();
// Every sport's secret team from the start, and soccer's 16 teams (Extra teams)
bool ExtraTeams();
// Soccer's co-op, 2P VS CPU, on its mode select (Soccer co-op)
bool CoopOn();
uint16_t ProgramWord(uint32_t address);

// One piece into the object list (A4, on), as the game's writers put them (03C6DE, 03C928): X and Y the list's (an
// object's +34 plus its offset; 0x100 - its +36 plus its offset), a tile, its attributes (sizes, palette). Not when
// the frame's budget of pieces is spent (budget: false where the game has taken it already). `bank`: the y word's bank
// bits (the game's 0x2000; 0 for the port's own tiles, kCoopLabel).
void PutPiece(M68K &c, int x, int y, uint16_t tile, uint16_t attributes, bool budget = true,
              uint16_t bank = kObjectBankBits);

// A tile's 16 x 16 pixels (colours 0-15, F clear) in the graphics, and back: each row two halves of four bytes, a bit
// of each pixel's colour in each byte, the leftmost pixel the top bit (video/video.cpp's Unpack)
void ReadTile(const uint8_t *graphics, uint32_t tile, uint8_t pixels[16][16]);
void WriteTile(uint8_t *graphics, uint32_t tile, const uint8_t pixels[16][16]);

// What a part makes of an object the draw routine (03C552) is about to draw
enum class Drawn {
    AsIs,   // drawn as it is (perhaps after the part changed it)
    Hidden, // not drawn, as an object not shown
};

// sound.cpp: a sound or music into the game's sound queue, as the game's own requests are (only when the game takes
// sounds, and not when the queue is full)
void QueueSound(uint16_t code, uint8_t place = kSoundPlaceMiddle);

// Palettes into the objects' page (02639E: A0 the colours, D0 the first, D1 how many): a part that loads them itself
// returns true (the routine is done)
bool TitlePalettes(M68K &c);
bool SelectPalettes(M68K &c);

// title.cpp
void RegisterTitle();
Drawn TitleObject(M68K &c, uint32_t obj);
void TitleFrame();
// Each frame (and as a state is put back): the boot screen's title as the sport alone has it
void TitleBeforeFrame();
// The graphics as loaded: scroll 1's letters as object tiles (the title's "PRESS 1P OR 2P START" drawn as objects)
void MakeLetterTiles(uint8_t *graphics, size_t size);
void TitleState(Archive &ar);

// attract.cpp
void RegisterAttract();

// select.cpp
void RegisterSelect();
Drawn SelectObject(M68K &c, uint32_t obj);
void SelectFrame();
void SelectState(Archive &ar);
// From Start on the title to the mode select, run unseen
bool SelectSkipping();
// The graphics as loaded (Game::graphics): the third panel's label, "CO-OP", made where the board has no graphics
void MakeCoopLabel(uint8_t *graphics, size_t size);

// cheats.cpp
void RegisterCheats();
void CheatsBeforeFrame(Machine &machine);
void CheatsState(Archive &ar);

// giants.cpp: Big heads and Giant ball (cheats), their big pictures made as the graphics load, drawn in front of the
// characters' and the ball's own (after them in the object list: GiantsObject at 03C59A, the pieces written)
// golden.cpp: soccer's golden goal (level at injury time's end, "GOLDEN GOAL": the next goal wins)
void RegisterGolden();
void MakeGoldenGoal(uint8_t *graphics, size_t size);
Drawn GoldenObject(M68K &c, uint32_t obj);
void GoldenBeforeFrame();
void RegisterGiants();
void MakeGiants(uint8_t *graphics, size_t size);
void GiantsObject(M68K &c, uint32_t obj);

// coop.cpp
void RegisterCoop();
// (the picture's copy of the object list, as the board takes it: the team select cursor's tab, "COOP")
void CoopObjectsTaken(uint16_t *list, int last);
void MakeCoopCursor(uint8_t *graphics, size_t size);
void CoopBeforeFrame(uint16_t *players);
void CoopFrame();
void CoopState(Archive &ar);
// The mode select's third entry was chosen: the next games are 2P VS CPU
void CoopChosen(bool on);
// The game select set up: a new game (2P VS CPU no more till chosen again), or EXTEND PLAY's CONTINUE after the
// tournament won (2P VS CPU again, if it was)
void CoopGameBegins();
// 2P VS CPU being played (a match of it on)
bool CoopActive();

// markers.cpp
void RegisterMarkers();
// A player's marker kept below the score's line, drawn after his character (at 03C59A, its pieces written); none
// left from the frame before
void MarkersObject(M68K &c, uint32_t obj);
void MarkersBeforeFrame();

// flags.cpp
void MakeCountryTiles(uint8_t *graphics, size_t size);
Drawn FlagsObject(M68K &c, uint32_t obj);
// The USA's and the UK's names into the program ROM's data (countries.cpp keeps what was there)
void MakeFlagsData(const std::function<void(uint32_t address, const std::vector<uint8_t> &bytes)> &write);

// countries.cpp
void RegisterCountries();
void CountriesBeforeFrame();

// widescreen.cpp: the picture in 16:9
void RegisterWidescreen();
void WidescreenBeforeFrame(Machine &machine);
void WidescreenState(Archive &ar);
bool WideOn();
// The columns added on each side of the board's picture (0 without widescreen), and how far a match's picture is moved
// over near an end of the stage (negative: the pitch's objects drawn that much further right in the object list's
// places)
int WideSide();
int WidePitchShift();

// teams.cpp
void RegisterTeams();
Drawn TeamsObject(M68K &c, uint32_t obj);
void MakePlateTiles(uint8_t *graphics, size_t size);
void TeamsBeforeFrame();
void TeamsState(Archive &ar);

} // namespace cps2recomp::csclub
