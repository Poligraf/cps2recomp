// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 cps2recomp contributors. Part of cps2recomp.
//
// Capcom Sports Club, cheats drawn: Big heads (the soccer characters' heads twice as big) and Giant ball (the ball
// three times as big). Both are only drawn: the game plays as it does (the ball is caught, kicked and scored as its own
// size).
//
// The board's objects can't be scaled, so the port makes the scaled pictures as the graphics load (Game::graphics),
// into the graphics' first bank (empty on the board: an object reaches it with its y word's bank bits 0): every soccer
// character's frame (type 4, kCharacterFramesFrom-To) is drawn whole, its head found (its hair, colours 13 and 14, and
// the skin, 9-12, joined to it, within a head's size of the hair; each row's eyes and mouth between), made twice as big
// about its chin (the chin stays where it was), and cut into tiles (the same tile once); every ball's frame
// (kBallFramesFrom-To) the same, the whole ball three times as big about its bottom (it stays on the ground).
//
// As the draw routine (03C552) has written a character's or the ball's pieces (03C59A), the big picture's go into the
// object list after them (in front: on a CPS2 the list's later entries are), placed, mirrored and coloured as the
// game's writers do theirs (03C814 a character's, 03C6DE and 03C67A the ball's): the small head, the small ball
// covered.
#include "parts.h"

#include <algorithm>
#include <array>
#include <map>
#include <unordered_map>
#include <vector>

namespace cps2recomp::csclub {

namespace {
    constexpr int kHeadScale = 2, kBallScale = 3;
    constexpr uint16_t kGiantsFirstTile = 0x0100, kGiantsLastTile = 0xF9FF; // (FA00 on: the port's other tiles)
    constexpr uint8_t kHairFrom = 13, kHairTo = 14, kSkinFrom = 9, kSkinTo = 12;
    constexpr int kHeadMost = 40; // a head no wider (its hair) than this: else not a head
    constexpr uint32_t kProgramFrom = 0x200000, kProgramTo = 0x280000;

    uint32_t ProgramLong(uint32_t address) {
        return (static_cast<uint32_t>(ProgramWord(address)) << 16) | ProgramWord(address + 2);
    }

    // A frame's picture: pixels by place (the frame's own: its first place's from the object's +34 and +36), each with
    // its colour and its piece's palette
    struct Pixel {
        uint8_t colour;
        uint8_t palette;
    };
    using Picture = std::map<std::pair<int, int>, Pixel>; // (y, x): rows in order

    // A frame record's pieces: tile, attributes, place
    struct Piece {
        uint16_t tile;
        uint16_t attributes;
        int x, y;
    };
    // (none when it isn't one)
    std::vector<Piece> Pieces(uint32_t frame) {
        std::vector<Piece> out;
        const uint16_t type = ProgramWord(frame + 2);
        const uint32_t places = ProgramLong(frame + kFramePlaces) & 0xFFFFFF;
        if (places < kProgramFrom || places >= kProgramTo) {
            return out;
        }
        if (type == kFrameFour) {
            const int n = ProgramWord(frame + kFramePieces);
            if (n < 1 || n > 24) {
                return out;
            }
            int tiles = 0, x = 0, y = 0;
            for (int k = 0; k < n; k++) {
                const uint16_t attributes = ProgramWord(frame + kFrameFirst + 4u * k + 2);
                tiles += (((attributes >> 8) & 0xF) + 1) * ((attributes >> 12) + 1);
                x += static_cast<int16_t>(ProgramWord(places + 4u * k));
                y += static_cast<int16_t>(ProgramWord(places + 4u * k + 2));
                out.push_back({ProgramWord(frame + kFrameFirst + 4u * k), attributes, x, y});
            }
            if (tiles != ProgramWord(frame)) {
                out.clear();
            }
        } else if (type == kFrameTiles) {
            const int n = ProgramWord(frame);
            if (n < 1 || n > 4) {
                return out;
            }
            const uint16_t attributes = ProgramWord(frame + kFramePieces);
            int x = 0, y = 0;
            for (int k = 0; k < n; k++) {
                x += static_cast<int16_t>(ProgramWord(places + 4u * k));
                y += static_cast<int16_t>(ProgramWord(places + 4u * k + 2));
                out.push_back({ProgramWord(frame + kFrameFirst + 2u * k), static_cast<uint16_t>(attributes & 0x7F), x, y});
            }
        }
        return out;
    }

    Picture Draw(const uint8_t *graphics, const std::vector<Piece> &pieces) {
        Picture picture;
        uint8_t pixels[16][16];
        for (const Piece &p : pieces) {
            const int across = ((p.attributes >> 8) & 0xF) + 1, down = (p.attributes >> 12) + 1;
            const bool flipX = p.attributes & 0x20, flipY = p.attributes & 0x40;
            for (int by = 0; by < down; by++) {
                for (int bx = 0; bx < across; bx++) {
                    ReadTile(graphics, kObjectBank + ((p.tile + bx + by * 16) & 0xFFFF), pixels);
                    for (int r = 0; r < 16; r++) {
                        for (int k = 0; k < 16; k++) {
                            if (pixels[r][k] == kClear) {
                                continue;
                            }
                            const int x = flipX ? across * 16 - 1 - (bx * 16 + k) : bx * 16 + k;
                            const int y = flipY ? down * 16 - 1 - (by * 16 + r) : by * 16 + r;
                            picture[{p.y + y, p.x + x}] = {pixels[r][k], static_cast<uint8_t>(p.attributes & 0x1F)};
                        }
                    }
                }
            }
        }
        return picture;
    }

    bool Hair(uint8_t colour) {
        return colour >= kHairFrom && colour <= kHairTo;
    }
    bool Skin(uint8_t colour) {
        return colour >= kSkinFrom && colour <= kSkinTo;
    }

    // A character's head: its hair, the skin joined to it within a head's size, and each row's pixels between
    Picture Head(const Picture &whole) {
        std::vector<std::pair<int, int>> hair;
        for (const auto &[at, pixel] : whole) {
            if (Hair(pixel.colour)) {
                hair.push_back(at);
            }
        }
        if (hair.size() < 8) {
            return {};
        }
        int left = 1 << 20, right = -(1 << 20), top = 1 << 20, bottom = -(1 << 20);
        for (const auto &[y, x] : hair) {
            left = std::min(left, x);
            right = std::max(right, x);
            top = std::min(top, y);
            bottom = std::max(bottom, y);
        }
        const int wide = right - left + 1;
        if (wide > kHeadMost || bottom - top + 1 > kHeadMost) {
            return {};
        }
        const int boxLeft = left - 3, boxRight = right + 3, boxBottom = top + std::max(bottom - top, wide * 95 / 100);
        std::map<std::pair<int, int>, bool> in;
        std::vector<std::pair<int, int>> next = hair;
        for (const auto &at : hair) {
            in[at] = true;
        }
        while (!next.empty()) {
            const auto [y, x] = next.back();
            next.pop_back();
            for (const auto &to : {std::pair{y, x + 1}, std::pair{y, x - 1}, std::pair{y + 1, x}, std::pair{y - 1, x}}) {
                if (in.count(to) || to.second < boxLeft || to.second > boxRight || to.first < top || to.first > boxBottom) {
                    continue;
                }
                const auto pixel = whole.find(to);
                if (pixel != whole.end() && (Hair(pixel->second.colour) || Skin(pixel->second.colour))) {
                    in[to] = true;
                    next.push_back(to);
                }
            }
        }
        std::map<int, std::pair<int, int>> rows; // each row's leftmost and rightmost
        for (const auto &[at, yes] : in) {
            auto row = rows.find(at.first);
            if (row == rows.end()) {
                rows[at.first] = {at.second, at.second};
            } else {
                row->second.first = std::min(row->second.first, at.second);
                row->second.second = std::max(row->second.second, at.second);
            }
        }
        Picture head;
        for (const auto &[y, span] : rows) {
            for (int x = span.first; x <= span.second; x++) {
                const auto pixel = whole.find({y, x});
                if (pixel != whole.end()) {
                    head[{y, x}] = pixel->second;
                }
            }
        }
        return head;
    }

    // A picture `scale` times as big about its bottom's middle
    Picture Scaled(const Picture &small, int scale) {
        int left = 1 << 20, right = -(1 << 20), bottom = -(1 << 20);
        for (const auto &[at, pixel] : small) {
            left = std::min(left, at.second);
            right = std::max(right, at.second);
            bottom = std::max(bottom, at.first);
        }
        const int ax = (left + right + 1) / 2, ay = bottom + 1;
        Picture big;
        for (const auto &[at, pixel] : small) {
            for (int i = 0; i < scale; i++) {
                for (int j = 0; j < scale; j++) {
                    big[{ay + scale * (at.first - ay) + j, ax + scale * (at.second - ax) + i}] = pixel;
                }
            }
        }
        return big;
    }

    // A big picture as the object list has it: its tiles (one palette, the one most of its pixels have) and places
    struct Tile {
        uint16_t tile;
        int16_t x, y; // its top left, from the frame's place
    };
    struct Made {
        uint32_t first, count; // in g_tiles
        uint8_t palette;
    };
    std::vector<Tile> g_tiles;
    std::unordered_map<uint32_t, Made> g_heads, g_balls;

    struct Maker {
        uint8_t *graphics = nullptr;
        uint32_t next = kGiantsFirstTile;
        std::map<std::array<uint8_t, 256>, uint16_t> made; // each tile's pixels once

        bool Make(const Picture &big, Made &out) {
            if (big.empty()) {
                return false;
            }
            int left = 1 << 20, top = 1 << 20;
            std::map<uint8_t, int> palettes;
            for (const auto &[at, pixel] : big) {
                left = std::min(left, at.second);
                top = std::min(top, at.first);
                palettes[pixel.palette]++;
            }
            out.palette = std::max_element(palettes.begin(), palettes.end(),
                                           [](const auto &a, const auto &b) { return a.second < b.second; })->first;
            std::map<std::pair<int, int>, std::array<uint8_t, 256>> cells;
            for (const auto &[at, pixel] : big) {
                const int cy = (at.first - top) / 16, cx = (at.second - left) / 16;
                auto cell = cells.find({cy, cx});
                if (cell == cells.end()) {
                    std::array<uint8_t, 256> clear;
                    clear.fill(kClear);
                    cell = cells.emplace(std::pair{cy, cx}, clear).first;
                }
                cell->second[((at.first - top) % 16) * 16 + (at.second - left) % 16] = pixel.colour;
            }
            out.first = static_cast<uint32_t>(g_tiles.size());
            for (const auto &[place, pixels] : cells) {
                auto tile = made.find(pixels);
                if (tile == made.end()) {
                    if (next > kGiantsLastTile) {
                        g_tiles.resize(out.first);
                        return false;
                    }
                    uint8_t rows[16][16];
                    for (int r = 0; r < 16; r++) {
                        std::copy(pixels.begin() + r * 16, pixels.begin() + r * 16 + 16, rows[r]);
                    }
                    WriteTile(graphics, next, rows);
                    tile = made.emplace(pixels, static_cast<uint16_t>(next++)).first;
                }
                g_tiles.push_back({tile->second, static_cast<int16_t>(left + place.second * 16),
                                   static_cast<int16_t>(top + place.first * 16)});
            }
            out.count = static_cast<uint32_t>(g_tiles.size()) - out.first;
            return true;
        }
    };

    // The big pictures' pieces into the object list, after (in front of) the object's own
    void PutMade(M68K &c, uint32_t obj, const Made &made, uint16_t type, bool character) {
        if (Ram16(kObjNoBudget) == 0) {
            const uint16_t left = Ram16(kObjBudget);
            if (left < made.count) {
                return;
            }
            SetRam16(kObjBudget, static_cast<uint16_t>(left - made.count));
        }
        const int8_t own = static_cast<int8_t>(Ram8(obj + kObjOwnPalette));
        uint16_t attributes = made.palette;
        if (character) {
            if (attributes != 0x4 && attributes != 0x5 && attributes != 0xE) {
                attributes = static_cast<uint16_t>(attributes + Ram8(obj + kChrTeam) * 2);
            }
            if (own < 0) {
                attributes = static_cast<uint16_t>((attributes & 0xFFE0) | (own & 0x1F));
            }
        } else {
            if (own < 0) {
                attributes = static_cast<uint16_t>((attributes & 0xFFE0) | (own & 0x1F));
            }
            attributes = static_cast<uint16_t>(attributes + static_cast<int8_t>(Ram8(obj + kObjPaletteAdd)));
        }
        const bool mirrored = type == kFrameFour && Ram8(obj + kObjMirrored) != 0;
        if (mirrored) {
            attributes ^= 0x20;
        }
        const int8_t bankOwn = static_cast<int8_t>(Ram8(obj + kObjBankOwn));
        const uint16_t bank = bankOwn < 0 ? static_cast<uint16_t>((bankOwn & 7) << 13) : Ram16(kObjListBank);
        const int x0 = static_cast<int16_t>(Ram16(obj + kObjScreenX));
        int y0 = 0x100 - static_cast<int16_t>(Ram16(obj + kObjScreenY));
        if (type == kFrameTiles) {
            y0 += static_cast<int16_t>(Ram16(kObjListCameraY));
        }
        for (uint32_t n = made.first; n < made.first + made.count; n++) {
            const Tile &t = g_tiles[n];
            const int x = mirrored ? x0 - t.x - 16 : x0 + t.x;
            const uint32_t to = c.a[4] & 0xFFFFFF;
            c.Write(to, 1, static_cast<uint16_t>((x & 0x3FF) | bank));
            c.Write(to + 2, 1, static_cast<uint16_t>((y0 + t.y) & 0x3FF));
            c.Write(to + 4, 1, t.tile);
            c.Write(to + 6, 1, attributes);
            c.a[4] += 8;
        }
    }
} // namespace

void MakeGiants(uint8_t *graphics, size_t size) {
    if (size < 2 * kObjectBank * 128u) {
        return;
    }
    g_tiles.clear(); // (the graphics loaded again: made anew)
    g_heads.clear();
    g_balls.clear();
    Maker maker;
    maker.graphics = graphics;
    // (frame records are words apart; one is taken when its pieces' tiles are as many as it says)
    for (uint32_t frame = kCharacterFramesFrom; frame < kCharacterFramesTo; frame += 2) {
        if (ProgramWord(frame + 2) != kFrameFour) {
            continue;
        }
        const std::vector<Piece> pieces = Pieces(frame);
        if (pieces.empty()) {
            continue;
        }
        const Picture head = Head(Draw(graphics, pieces));
        Made made;
        if (!head.empty() && maker.Make(Scaled(head, kHeadScale), made)) {
            g_heads[frame] = made;
        }
    }
    for (uint32_t frame = kBallFramesFrom; frame < kBallFramesTo; frame += 2) {
        const uint16_t type = ProgramWord(frame + 2);
        if (type != kFrameFour && type != kFrameTiles) {
            continue;
        }
        const std::vector<Piece> pieces = Pieces(frame);
        if (pieces.empty()) {
            continue;
        }
        const Picture ball = Draw(graphics, pieces);
        Made made;
        if (!ball.empty() && maker.Make(Scaled(ball, kBallScale), made)) {
            g_balls[frame] = made;
        }
    }
}

void GiantsObject(M68K &c, uint32_t obj) {
    const bool heads = FeatureOn("big_heads"), ball = FeatureOn("giant_ball");
    if ((!heads && !ball) || !Ram8(obj + kObjShown)) {
        return;
    }
    // (a frame of the program's only: some objects' are in work RAM, 03194C)
    const uint32_t frame = Ram32(obj + kObjFrame) & 0xFFFFFF;
    if (!InProgram(frame) || !InProgram(frame + 3)) {
        return;
    }
    const uint16_t type = ProgramWord(frame + 2);
    if (heads && obj >= kTeam0 && obj < kBall) {
        const auto made = g_heads.find(frame);
        if (made != g_heads.end()) {
            PutMade(c, obj, made->second, type, true);
        }
    } else if (ball && obj == kBall) {
        const auto made = g_balls.find(frame);
        if (made != g_balls.end()) {
            PutMade(c, obj, made->second, type, false);
        }
    }
}

void RegisterGiants() {
    TheGame().features.push_back({"big_heads", "Cheats", "Big heads",
                                  "Kick Stars: every player's head twice as big (only drawn so: the game plays as it does)."});
    TheGame().features.push_back({"giant_ball", "Cheats", "Giant ball",
                                  "Kick Stars: the ball three times as big (only drawn so: it is caught, kicked and scored as "
                                  "its own size)."});
}

} // namespace cps2recomp::csclub
