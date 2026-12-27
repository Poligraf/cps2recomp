// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club, Extra teams: the USA's and the UK's names, spelled by the port "USA" and "UK" (the game's "U S
// A", "U K", spaced out), with letters cut from the game's own names: the name picture (the team select, the score bar:
// tiles of the port's, bank 0, as the CO-OP label, made when the game starts) and the VS screen's, in the yellow font.
// The names the port makes are placed as the game's are (their middle at the frame's 40): the team select's start where
// the game's do.
#include "parts.h"

#include <algorithm>
#include <cstring>
#include <string>

namespace cps2recomp::csclub {

namespace {
    // The names the port spells, and its tiles for each (bank 0, below the board's graphics: as many as it takes)
    struct Named {
        uint8_t country;
        const char *spelled;
        uint32_t tiles;
    };
    constexpr Named kNamed[] = {{kUsa, "USA", 0xFC30}, {kUnitedKingdom, "UK", 0xFC34}};
    constexpr int kNames = static_cast<int>(std::size(kNamed));
    struct Name {
        bool ok = false;
        int tiles = 0, last = 0; // (its picture's tiles, its last column)
        uint32_t frame = 0;
    };
    Name g_names[kNames];
    // A name's place in its frame: its middle at the game's
    int NamePlace(const Name &name) {
        return (2 * kNameMiddle - name.last) / 2;
    }

    uint32_t ProgramLong(uint32_t address) {
        return (static_cast<uint32_t>(ProgramWord(address)) << 16) | ProgramWord(address + 2);
    }
    // A country's script in one of the game's tables of them (word offsets from the table), and its first frame
    uint32_t Script(uint32_t table, uint8_t country) {
        return table + static_cast<uint32_t>(static_cast<int16_t>(ProgramWord(table + country * 2u)));
    }
    uint32_t FirstFrame(uint32_t table, uint8_t country) {
        return ProgramLong(Script(table, country)) & 0xFFFFFF;
    }

    // A one-piece picture (the type 0 frames): its tiles' pixels, W x 16
    struct Picture {
        int width = 0, last = 0; // (its tiles' width; its last column, a made name's)
        uint8_t pixels[16][128];
    };
    void ReadPicture(const uint8_t *graphics, uint32_t frame, Picture &picture) {
        const uint32_t tile = kObjectBank + ProgramWord(frame + kFramePieceTile);
        const int tiles = ((ProgramWord(frame + kFramePieceAttributes) >> 8) & 0xF) + 1;
        picture.width = tiles * 16;
        for (int t = 0; t < tiles; t++) {
            uint8_t px[16][16];
            ReadTile(graphics, tile + static_cast<uint32_t>(t), px);
            for (int row = 0; row < 16; row++) {
                memcpy(&picture.pixels[row][t * 16], px[row], 16);
            }
        }
    }
    void WritePicture(uint8_t *graphics, uint32_t tile, const Picture &picture) {
        for (int t = 0; t * 16 < picture.width; t++) {
            uint8_t px[16][16];
            for (int row = 0; row < 16; row++) {
                memcpy(px[row], &picture.pixels[row][t * 16], 16);
            }
            WriteTile(graphics, tile + static_cast<uint32_t>(t), px);
        }
    }

    // Where each letter is cut from: a country whose name has it, and its columns in that name's picture (the names'
    // letters are 7 or 8 pixels wide with their outline, 0 or 1 apart: found by looking)
    struct Source {
        char letter;
        uint8_t country;
        int from, to;
    };
    constexpr Source kSources[] = {
        {'A', 0x00, 12, 20},                           // JAPAN
        {'U', kRussia, 10, 18}, {'S', kRussia, 18, 26}, // RUSSIA
        {'K', kUnitedKingdom, 29, 37},                 // U K
    };

    // The name spelled in the game's names' letters, a column apart
    bool MakeName(const uint8_t *graphics, const char *spelled, Picture &name) {
        memset(name.pixels, kClear, sizeof(name.pixels));
        int x = 0;
        for (const char *letter = spelled; *letter; letter++) {
            const Source *source = nullptr;
            for (const Source &one : kSources) {
                source = one.letter == *letter ? &one : source;
            }
            Picture from;
            if (!source || x + source->to - source->from > 128) {
                return false;
            }
            ReadPicture(graphics, FirstFrame(kNamePictures, source->country), from);
            if (source->to > from.width) {
                return false;
            }
            for (int row = 0; row < 16; row++) {
                memcpy(&name.pixels[row][x], &from.pixels[row][source->from], static_cast<size_t>(source->to - source->from));
            }
            x += source->to - source->from + 1;
        }
        name.width = (x + 15) / 16 * 16;
        name.last = x - 2;
        return true;
    }

    // The port's tiles for a name, drawn for the game's (an object, its frame the name's): as the game's writer
    // (03C612) puts a one-piece frame, from bank 0 (`placeX`: its own place across, a name's; else the frame's)
    Drawn DrawMade(M68K &c, uint32_t obj, uint32_t frame, uint32_t tile, int tiles, const int *placeX = nullptr) {
        uint16_t attributes = ProgramWord(frame + kFramePieceAttributes);
        const uint8_t own = Ram8(obj + kObjOwnPalette);
        if (own & 0x80) {
            attributes = static_cast<uint16_t>((attributes & 0xFFE0) | (own & 0x1F));
        }
        attributes = static_cast<uint16_t>(attributes + static_cast<int8_t>(Ram8(obj + kObjPaletteAdd)));
        attributes = static_cast<uint16_t>((attributes & 0xF0FF) | ((tiles - 1) << 8));
        const uint32_t place = ProgramLong(frame + kFramePiecePlace) & 0xFFFFFF;
        const int x = static_cast<int16_t>(Ram16(obj + kObjScreenX)) + (placeX ? *placeX : static_cast<int16_t>(ProgramWord(place)));
        const int y = 0x100 - static_cast<int16_t>(Ram16(obj + kObjScreenY)) + static_cast<int16_t>(ProgramWord(place + 2));
        PutPiece(c, x, y, static_cast<uint16_t>(tile), attributes, true, 0);
        return Drawn::Hidden;
    }

} // namespace

// The graphics as loaded: the names
void MakeCountryTiles(uint8_t *graphics, size_t size) {
    if (size < (kObjectBank + 0x10000u) * 128u) {
        return; // (the names' letters are read from the objects' bank, anywhere in it)
    }
    // (every name spelled before any is written: the UK's K is cut from its own name)
    Picture names[kNames];
    for (int n = 0; n < kNames; n++) {
        g_names[n].frame = FirstFrame(kNamePictures, kNamed[n].country);
        g_names[n].ok = MakeName(graphics, kNamed[n].spelled, names[n]);
    }
    for (int n = 0; n < kNames; n++) {
        if (g_names[n].ok) {
            WritePicture(graphics, kNamed[n].tiles, names[n]);
            g_names[n].tiles = names[n].width / 16;
            g_names[n].last = names[n].last;
        }
    }
}

Drawn FlagsObject(M68K &c, uint32_t obj) {
    if (!ExtraTeams()) {
        return Drawn::AsIs;
    }
    const uint32_t frame = Ram32(obj + kObjFrame) & 0xFFFFFF;
    for (int n = 0; n < kNames; n++) {
        if (g_names[n].ok && frame == g_names[n].frame) {
            // (the team select's: placed where the game's start, player 1's, or end, player 2's; elsewhere its middle
            // at the frame's, as the game's)
            int place = NamePlace(g_names[n]);
            if ((Ram32(obj + kObjHandler) & 0xFFFFFF) == kTeamNameHandler) {
                const int x = static_cast<int16_t>(Ram16(obj + kObjScreenX));
                place = x < kNamesMiddle ? kNameLeft - x : kNameRight - g_names[n].last - x;
            }
            return DrawMade(c, obj, frame, kNamed[n].tiles, g_names[n].tiles, &place);
        }
    }
    return Drawn::AsIs;
}

void MakeFlagsData(const std::function<void(uint32_t address, const std::vector<uint8_t> &bytes)> &write) {
    auto word = [](std::vector<uint8_t> &bytes, uint32_t value) {
        bytes.push_back(static_cast<uint8_t>(value >> 8));
        bytes.push_back(static_cast<uint8_t>(value));
    };
    auto longword = [&word](std::vector<uint8_t> &bytes, uint32_t value) {
        word(bytes, value >> 16);
        word(bytes, value & 0xFFFF);
    };
    // (the game's, read before any is written over)
    const uint32_t russiaVsName = FirstFrame(kVsNames, kRussia);
    uint32_t to = kMadeFrames;
    auto frameFor = [&](uint32_t table, uint8_t country, const std::vector<uint8_t> &frame) {
        write(to, frame);
        std::vector<uint8_t> script;
        longword(script, to);
        write(Script(table, country), script);
        to += (static_cast<uint32_t>(frame.size()) + 15) & ~15u;
    };
    for (int n = 0; n < kNames; n++) {
        const uint8_t country = kNamed[n].country;
        const std::string spelled = kNamed[n].spelled;
        // The VS screen's name, in the yellow font, as Russia's frame (its letters 16 apart: 0791CC), centred on 11
        // letters' width as the game's are ((11 - letters) x 8)
        {
            const uint32_t russiaPlaces = ProgramLong(russiaVsName + kFramePlaces) & 0xFFFFFF;
            const int firstX = static_cast<int16_t>(ProgramWord(russiaPlaces)), firstY = static_cast<int16_t>(ProgramWord(russiaPlaces + 2));
            std::vector<uint8_t> places, frame;
            int cursor = 0, last = 0;
            word(frame, static_cast<uint32_t>(spelled.size()));
            word(frame, 4);
            word(frame, 0x2000);
            word(frame, static_cast<uint32_t>(spelled.size()));
            for (size_t k = 0; k < spelled.size(); k++) {
                const int x = cursor;
                word(places, static_cast<uint32_t>(k == 0 ? firstX + x : x - last) & 0xFFFF);
                word(places, static_cast<uint32_t>(k == 0 ? firstY : 0) & 0xFFFF);
                last = x;
                cursor += 16;
            }
            write(to, places);
            longword(frame, to);
            to += (static_cast<uint32_t>(places.size()) + 15) & ~15u;
            for (char letter : spelled) {
                word(frame, kFontYellow + 10u + static_cast<uint32_t>(letter - 'A'));
                word(frame, ProgramWord(russiaVsName + kFrameFirst + 2));
            }
            frameFor(kVsNames, country, frame);
            std::vector<uint8_t> indent;
            word(indent, static_cast<uint32_t>((11 * 16 - cursor) / 2));
            write(kVsNameIndents + country * 2u, indent);
        }
        // The score bar's name (12D5A: its first entry; the y's bank bits 0 for the port's tiles), and the team
        // select's indent: the name starting where the game's do
        const Name &made = g_names[n];
        if (made.ok) {
            std::vector<uint8_t> bar;
            word(bar, static_cast<uint32_t>(-made.tiles * 8) & 0xFFFF);
            word(bar, 0xFFF8 - 0x2000); // (the game adds the bank bits, 0x2000: none for the port's tiles, bank 0)
            word(bar, kNamed[n].tiles);
            word(bar, static_cast<uint32_t>(((made.tiles - 1) << 8) | kScoreBarNamePalette));
            write(kScoreBar + country * 16u, bar);
            std::vector<uint8_t> indent;
            // (a byte's worth: 045D4A loads the slot into the word's low byte; the name placed by FlagsObject anyway)
            word(indent, static_cast<uint32_t>(std::clamp(kNamePlayerOne + NamePlace(made) - kNameLeft, 0, 0xFF)));
            write(kNameIndents + country * 2u, indent);
        }
    }
}

} // namespace cps2recomp::csclub
