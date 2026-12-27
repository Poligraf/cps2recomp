// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Cyberbonzo
#include "punisher.h"
#include "state.h"

#include <algorithm>
#include <cstdlib>
#include <initializer_list>
#include <vector>

namespace cps2recomp {
namespace {
using namespace punisher;
constexpr int kSide = Video::kWideSide;
constexpr uint32_t kCameraX = kVars - 0xC8A;

// How far the view is moved towards one side (+: left), so as not to show a room's empty columns:
// eased towards the one wanted a few columns a frame (at once when the camera jumps, a new room),
// so a room whose map is put in while it is seen slides into place. In the save state
// (PunisherWideState), with what the easing goes by.
int cameraShift = 0;
int lastCamera = 0;
bool lastWide = false;
int sectionStart = -0x8000; // (Section: the camera's left bound as the stage's script last set it)
int shownCamera = 0;     // (the camera the scroll registers have this frame: set before every frame)
int sceneryShift = 0;    // (the scenery's: the view's, held from a shake at a bound; set before every frame)
int lastShake = 0;       // (last frame's shake's size)
int olderCamera = 0;     // (the camera two frames before, which the scroll registers have as a frame starts)

int Eased(int wanted) {
    constexpr int kStep = 4;
    const int camera = static_cast<int16_t>(Ram16(kCameraX));
    const bool cut = !lastWide || std::abs(camera - lastCamera) > 16;
    lastCamera = camera;
    lastWide = true;
    return cut ? wanted : cameraShift + std::clamp(wanted - cameraShift, -kStep, kStep);
}

bool WideStage() {
    const uint16_t step = Ram16(kStep);
    // (and a stage's end, step 10: a player in an added strip as the boss falls was put back
    // inside the board's bounds, and left out of the picture)
    return FeatureOn("widescreen") && (step == kStepPlay || step == 0x0c || step == kStepEnd);
}

// The sprite writer rejects objects before they reach the board's object list. Only
// override a taken branch when the rejected object falls within the added columns.
bool Admit(M68K &cpu, bool extra) {
    if (!extra || !WideStage()) return false;
    cpu.pc += Program(cpu.pc)[1] ? 2 : 4; // fall through the short or word branch
    return true;
}

// The object queue first tests the actor as a whole. Some actors use a table of
// bounding boxes; keep its margins and vertical test when opening the wide view.
template<int Reg>
bool ActorEdge(M68K &cpu) {
    const int x = static_cast<int16_t>(cpu.d[Reg]);
    const int right = Reg == 0 ? 512 : static_cast<int>((Program(cpu.a[1] - 2)[0] << 8) | Program(cpu.a[1] - 2)[1]);
    return Admit(cpu, (x < 0 && x >= -kSide - cameraShift) ||
                      (x > right && x <= right + kSide - cameraShift));
}

template<int Reg, int Right>
bool UnsignedEdge(M68K &cpu) {
    const auto x = static_cast<int16_t>(cpu.d[Reg]);
    return Admit(cpu, (x < 0 && x > -16 - cameraShift) || (x > Right && x <= Right + kSide - cameraShift));
}

template<int First>
bool LeftEdge(M68K &cpu) {
    const auto x = static_cast<int16_t>(cpu.d[3]);
    return Admit(cpu, x < First && x >= First - kSide - cameraShift);
}

bool RightEdge(M68K &cpu) {
    const auto x = static_cast<int16_t>(cpu.d[3]);
    return Admit(cpu, x >= 448 && x < 448 + kSide - cameraShift);
}

bool FlippedRightEdge(M68K &cpu) {
    const auto x = static_cast<int16_t>(cpu.d[3]);
    const int limit = static_cast<int16_t>(cpu.d[5]);
    const bool inclusive = Program(cpu.pc)[0] == 0x62; // BHI rather than BGE
    const int firstOutside = limit + inclusive;
    return Admit(cpu, x >= firstOutside && x < firstOutside + kSide - cameraShift);
}

void ObjectEdges(HookFn fn, std::initializer_list<uint32_t> addresses) {
    for (auto address : addresses) AddHook(address, "WideObjectEdge", fn);
}

// Retain the board's character margin, reaction to collisions, depth limits
// and special moves. Only change the two horizontal bounds.
// (In step 0x0C too: the board runs this clamp there, and a player standing in an added strip
// when that step begins would be pulled back inside the 4:3 bounds.)
bool PlayerBounds(M68K &cpu) {
    if (!WideStage()) return false;
    const uint32_t player = cpu.a[6] & 0xffffff;
    const int x = static_cast<int16_t>(Ram16(player + 0x20) - Ram16(kCameraX));
    const int bound = std::clamp(x, 32 - kSide - cameraShift, Video::kWidth - 32 + kSide - cameraShift);
    if (bound == x) {
        cpu.pc = At(0x0207A0);
    } else {
        cpu.d[1] = (cpu.d[1] & 0xffff0000) | static_cast<uint16_t>(bound);
        cpu.pc = At(0x02077A);
    }
    return true;
}
// The barrel round uses a sight actor with its own clamp (world X 0150-02B0, which keeps
// the sight a little inside the 4:3 view). Its world position also drives hit detection,
// so widen that clamp by the added strips and keep its margin.
bool BonusSightBounds(M68K &cpu) {
    if (!WideStage() || Ram8(kStage) != 7) return false;
    const uint32_t position = (cpu.a[6] + 0x20) & 0xffffff;
    const int x = static_cast<int16_t>(Ram16(position));
    const int bound = std::clamp(x, 0x150 - kSide - cameraShift, 0x2B0 + kSide - cameraShift);
    if (bound != x) SetRam16(position, static_cast<uint16_t>(bound));
    cpu.pc = At(0x02654E); // retain the original vertical clamp
    return true;
}

// The world ends with empty columns in some rooms (the bar and the laboratory).
// Inspect the two scenery planes, ignoring the fixed text and life bars on scroll 1.
// If the other side has scenery, shift the view by just the missing width.
// A scenery plane's scroll as the camera has it: the game keeps both planes at the camera's X less
// 64 in play (a frame late: shownCamera), and shakes the screen (an explosion, a heavy fall) by a
// few pixels on the registers only. The empty columns are found without the shake, or the view would
// shake the other way.
int Scroll(const Machine &m, int plane) {
    const int scroll = static_cast<int16_t>(m.cpsA[6 + 2 * plane]);
    const int shake = static_cast<int16_t>(scroll - (shownCamera - 64));
    return std::abs(shake) <= 16 ? scroll - shake : scroll;
}

bool EmptyColumn(const Machine &m, int plane, int x, uint16_t blank) {
    const int size = 8 << plane;
    const unsigned base = (m.cpsA[1 + plane] << 8) & 0x3c000;
    if (base + 0x4000 > m.videoRam.size()) return false;
    const int col = ((static_cast<uint16_t>(x + Scroll(m, plane))) / size) & 63;
    const int group = 32 >> plane;
    const int top = Video::kFirstLine + m.cpsA[7 + 2 * plane];
    for (int y = top / size; y <= (top + Video::kHeight - 1) / size; ++y) {
        const int row = y & 63;
        const int tile = (row % group) + col * group + (row / group) * 64 * group;
        const uint8_t *at = &m.videoRam[base + 4 * tile];
        const int code = (at[0] << 8) | at[1];
        if (code != blank && (code || at[2] || at[3])) return false;
    }
    return true;
}

int EmptySide(const Machine &m, bool right) {
    int n = 0;
    while (n < kSide) {
        const int x = right ? Video::kFirstColumn + Video::kWidth + kSide - 1 - n : n;
        if (!EmptyColumn(m, 1, x, 0x5400) || !EmptyColumn(m, 2, x, 0x1b80)) break;
        // Advance to the nearest tile boundary on either plane.
        const int x2 = (x + Scroll(m, 1)) & 15, x3 = (x + Scroll(m, 2)) & 31;
        n += right ? std::min(x2 + 1, x3 + 1) : std::min(16 - x2, 32 - x3);
    }
    return std::min(n, kSide);
}

// Interludes draw some pieces on scroll 3 only as far as the 4:3 view reaches: the school
// bus at the end of the first street stops with its back at the right edge, and the map
// holds blank tiles past it. Where scroll 3 ends in the right strip with art beside it,
// shift the view so the art reaches the picture's edge.
// (The first stage's alone: other interludes, Kingpin's before the fifth, have a backdrop of dark
// tiles that are not the blank, and would be shifted off centre.)
int CutArtRight(const Machine &m) {
    if (Ram16(kStep) != 0x0c || Ram8(kStage) != 0) return 0;
    int n = 0;
    while (n < kSide) {
        const int x = Video::kFirstColumn + Video::kWidth + kSide - 1 - n;
        if (!EmptyColumn(m, 2, x, 0x1b80)) return n;
        n += ((x + Scroll(m, 2)) & 31) + 1;
    }
    return EmptyColumn(m, 2, Video::kFirstColumn + Video::kWidth - 1, 0x1b80) ? 0 : kSide;
}

// The first stage's chase (the truck after the bus, step 0C): scroll 2 holds the bus, as long as
// its map is wide, and the camera pans left to 404 over it; the left strip, past the farthest the
// board shows, has the bus's other end, come round the map. The view keeps off that side.
// (Told by its camera, and by the street, scroll 3, going by on its own.)
bool BusChase(const Machine &m) {
    const int camera = static_cast<int16_t>(Ram16(kCameraX));
    const int street = static_cast<int16_t>(m.cpsA[10] - (camera - 64));
    return Ram8(kStage) == 0 && Ram16(kStep) == 0x0c && camera >= 0x400 && camera < 0x500 &&
           std::abs(street) > 16;
}

// On the continue screen the two scenery planes share a fixed map. The game
// never writes its outer columns; tile zero is lettering on this graphics set.
bool FixedScreenSide(int which, int, int, int, uint16_t &code, uint16_t &attr) {
    constexpr uint16_t blanks[] = {0x0020, 0x5400, 0x1b80};
    code = blanks[which];
    attr = 0;
    return true;
}

int ObjectShift(uint32_t, uint16_t, int) {
    return -cameraShift;
}

// The barrel arena repeats one tile across the roof above its scoreboard,
// but the map stops at the original screen edges in that row.
// Its belts end in raised housings beyond the board's picture (the upper belt's on the left, the
// lower belt's on the right), which the barrels rolling off the belts were never seen to reach:
// drawn in front of the objects (group 1, whose priority mask here has every pen), so that the
// barrels go in behind them.
const Machine *arenaMachine = nullptr; // (only for drawing: set before every frame)

bool BarrelArena(int plane, int col, int row, int, uint16_t &code, uint16_t &attr) {
    if (plane == 2) {
        if (row != 39 || (col != 8 && col != 9 && col != 22 && col != 23)) return false;
        code = 0x1e40;
        attr = 0x0002;
        return true;
    }
    if (plane != 1) return false;
    const Machine &m = *arenaMachine;
    const unsigned at = ((m.cpsA[2] << 8) & 0x3c000) + 4 * ((row & 0x0f) + (col << 4) + ((row & 0x30) << 6));
    if (at + 4 > m.videoRam.size()) return false;
    code = static_cast<uint16_t>((m.videoRam[at] << 8) | m.videoRam[at + 1]);
    attr = static_cast<uint16_t>((m.videoRam[at + 2] << 8) | m.videoRam[at + 3]);
    // (not the belts', nor the blank)
    if (code == 0x5400 || code == 0x673f || code == 0x5da4 || code == 0x5dac) return false;
    attr = static_cast<uint16_t>((attr & ~0x0180) | 0x0080);
    return true;
}

// A grenade, or a player coming back, flashes the screen red: the game fills scroll 1's map with
// one tile, but only the 48 columns of its own picture. Where the board's edge column of a row
// has that tile, the added columns of the row have it too.
const Machine *flashMachine = nullptr; // (only for drawing: set before every frame)
constexpr uint16_t kFlashTile = 0x001c;

bool FlashTile(int col, int row, int x) {
    const Machine &m = *flashMachine;
    const unsigned base = (m.cpsA[1] << 8) & 0x3c000;
    const int k = x < kSide ? (kSide - x + 7) / 8 : -((x + 8 - (kSide + Video::kWidth) + 7) / 8);
    const int edge = (col + k) & 63;
    const unsigned at = base + 4 * ((row & 0x1f) + (edge << 5) + ((row & 0x20) << 6));
    if (at + 4 > m.videoRam.size()) return false;
    const uint8_t *tile = &m.videoRam[at];
    return ((tile[0] << 8) | tile[1]) == kFlashTile && !tile[2] && !tile[3];
}

bool (*sideTile)(int, int, int, int, uint16_t &, uint16_t &) = nullptr; // (as flashMachine)

// Past the board's picture the maps have the stage's layout as far as the room goes, and further
// some leftovers: blocks of a dark fill tile (540F) among blanks, which drew grey and black patches
// in doorways and windows at the rooms' ends (the first street's, stage 2's boss room's). Drawn as
// the blank there, but only over an empty scroll 3: the same tile is also the real fill of the
// first street's front door, whose hole would otherwise show what the game keeps on scroll 3
// behind the wall once the board's picture has left the door (the van of the chase after it).
bool Scroll3EmptyBehind(int row, int x) {
    const Machine &m = *flashMachine;
    const unsigned base = (m.cpsA[3] << 8) & 0x3c000;
    int line = (row * 16 - m.cpsA[9]) & 0x3ff; // (the tile's first line on the screen)
    if (line >= 0x200) line -= 0x400;
    const int x3 = x - (kSide + cameraShift) + Video::kFirstColumn + m.cpsA[10];
    const int y3 = line + m.cpsA[11];
    for (int y : {y3, y3 + 15}) {
        for (int xx : {x3, x3 + 15}) {
            const int c = (xx >> 5) & 63, r = (y >> 5) & 63;
            const unsigned at = base + 4 * ((r & 0x07) + (c << 3) + ((r & 0x38) << 6));
            if (at + 4 > m.videoRam.size()) return false;
            const uint8_t *t = &m.videoRam[at];
            const int code = (t[0] << 8) | t[1];
            if (code != 0x1b80 && (code || t[2] || t[3])) return false;
        }
    }
    return true;
}

bool StrayFill(int col, int row, int x) {
    // (those two stages' alone: the last stage has the tile for real round its chandeliers, where
    // scroll 3 is empty above the windows)
    if (Ram8(kStage) > 1) return false;
    const Machine &m = *flashMachine;
    const unsigned at = ((m.cpsA[2] << 8) & 0x3c000) + 4 * ((row & 0x0f) + (col << 4) + ((row & 0x30) << 6));
    return at + 4 <= m.videoRam.size() && ((m.videoRam[at] << 8) | m.videoRam[at + 1]) == 0x540f &&
           Scroll3EmptyBehind(row, x);
}

bool StageTile(int plane, int col, int row, int x, uint16_t &code, uint16_t &attr) {
    if (plane == 0 && FlashTile(col, row, x)) {
        code = kFlashTile;
        attr = 0;
        return true;
    }
    const int left = kSide + cameraShift; // (the board's own columns on scroll 2)
    if (plane == 1 && (x + 16 <= left || x >= left + Video::kWidth) && StrayFill(col, row, x)) {
        code = 0x5400;
        attr = 0x0800;
        return true;
    }
    return sideTile && sideTile(plane, col, row, x, code, attr);
}

bool HasBarrelRoof(const Machine &m) {
    // (in the tally too, step 10: its roof stays)
    if (Ram8(kStage) != 7) return false;
    const unsigned base = (m.cpsA[3] << 8) & 0x3c000;
    constexpr int index = (39 % 8) + 10 * 8 + (39 / 8) * 512;
    if (base + index * 4 + 4 > m.videoRam.size()) return false;
    const uint8_t *tile = &m.videoRam[base + index * 4];
    return tile[0] == 0x1e && tile[1] == 0x40 && tile[2] == 0 && tile[3] == 2;
}

// The stage's script (096222 on) makes the stage's actors as the camera comes to them: entries of
// 0x12 bytes, a word the camera's X must reach (096378, moving right), what to make (a byte: its
// pool; bit 7 another kind of entry, a lock of the camera and the like), ..., and the actor's X, Y
// and Z. The ones meant to come in at the right were placed just past the board's picture, so in
// the wide one they were made in sight: the dog on the first street, crates, enemies. Such an
// entry is made as the wide picture's edge comes to it instead, if the camera may go as far as
// its own word (the camera's right bound, A5-C48), else it would come into the fight the camera
// is held at.
constexpr int kOut = 40; // (half an actor's width, past the picture's edge)
constexpr uint32_t kCameraMost = kVars - 0xC48;

bool EntryEarly(M68K &cpu) { // 096378 (move.w (a2)+,d0; cmp.w -0xC8A(a5),d0; bgt: not yet)
    if (!WideStage()) return false;
    const uint8_t *entry = Program(cpu.a[2] & 0xffffff);
    const auto word = [entry](int at) { return static_cast<int16_t>((entry[at] << 8) | entry[at + 1]); };
    const int due = word(0), x = word(12);
    const int camera = static_cast<int16_t>(Ram16(kCameraX));
    if (entry[2] & 0x80 || camera >= due || x - due < Video::kWidth - 16) return false;
    if (static_cast<int16_t>(Ram16(kCameraMost)) < due) return false;
    if (x - camera > Video::kWidth + kSide - cameraShift + kOut) return false;
    cpu.a[2] += 2;
    cpu.pc = At(0x096382);
    return true;
}

// An enemy the script makes (pool 4) where the board's picture ends, or a little past it, walks
// in from there: from past the wide picture instead. (Made at 0963B0, its place put by 0963FC.)
uint32_t made = 0; // (from 0963B0 to 0963FC of the same entry: nothing between frames)

bool EntryMade(M68K &cpu) { // 0963B0 (beq: none made)
    made = (!cpu.flagZ && (cpu.d[1] & 0x7f) == 4) ? (cpu.a[0] & 0xffffff) : 0;
    return false;
}

// Where an actor made at a place relative to the camera goes: one just past the board's picture is
// put as far past the wide one
int PlaceOut(int from) {
    const int left = -kSide - cameraShift, right = Video::kWidth + kSide - cameraShift;
    if (from < 16 && from > left - kOut) return left - kOut;
    if (from > Video::kWidth - 16 && from < right + kOut) return right + kOut;
    return from;
}

// The waves' script (09669C on: 0x10 bytes an entry) makes its enemies at places relative to the
// camera (A5-77A2 the X, put by 0967C8...09685A): just past the board's picture, so in the wide
// one in sight. As far past the wide picture.
bool WavePlace(M68K &) { // 096868
    if (!WideStage()) return false;
    constexpr uint32_t kWaveX = kVars - 0x77A2;
    const int camera = static_cast<int16_t>(Ram16(kCameraX));
    const int from = static_cast<int16_t>(Ram16(kWaveX)) - camera;
    const int to = PlaceOut(from);
    if (to != from) SetRam16(kWaveX, static_cast<uint16_t>(camera + to));
    return false;
}

bool EntryPlaced(M68K &) { // 0963FC
    const uint32_t actor = made;
    made = 0;
    // (enemies alone, class 04: not the pieces the script puts in with them, as the last stage's
    // doors (class 0B), broken open for enemies to come through, nor its others (class 00), which
    // stay where the wall has them)
    if (!actor || !WideStage() || Ram8(actor + 2) != 0x04) return false;
    const int camera = static_cast<int16_t>(Ram16(kCameraX));
    const int from = static_cast<int16_t>(Ram16(actor + 0x20)) - camera;
    const int to = PlaceOut(from);
    if (to != from) SetRam16(actor + 0x20, static_cast<uint16_t>(camera + to));
    return false;
}
} // namespace

// The objects' list is built under a budget of 256 entries (A5-2482), the board's list's length: each
// actor takes its frame's whole count before its pieces are put out, the list's last actors (behind
// all) left out once it is spent. With the strips more is in the picture (Kingpin's room: the two
// couches, the room's farthest back, put in only now and then). The list may go on past the board's
// 256 entries, into the unused memory after it, with a budget half as big again; the picture's
// copy of the list, taken as the board takes its own, has them added (ListTaken).
constexpr int kWideEntries = 0x180;

bool ListBudget(M68K &cpu) { // 014C94 (sf -2055(a5); move.w #$100,-2482(a5); lea $900000,a4)
    if (!FeatureOn("widescreen")) return false;
    SetRam8(kVars - 0x2055, 0);
    SetRam16(kVars - 0x2482, kWideEntries);
    cpu.pc = At(0x014C9E);
    return true;
}

// (the entries past the board's 256, from the list the board takes: in both pictures' copies, as they are
// taken at the vertical blank)
const Machine *listMachine = nullptr; // (only for drawing: set before every frame)

void ListTaken(uint16_t *list, int &last) {
    if (!listMachine || last < 0x400 - 4) return; // (the list ended within the board's)
    const Machine &m = *listMachine;
    const uint32_t base = (static_cast<uint32_t>(m.cpsA[0]) * 256) & ~0x7FFu & 0x3FFFF;
    for (int n = 0x400; n < kWideEntries * 4; n += 4) {
        const uint32_t at = base + n * 2;
        if (at + 8 > m.videoRam.size()) break;
        const uint8_t *e = &m.videoRam[at];
        if (e[6] == 0xFF) break;
        for (int k = 0; k < 4; k++) list[n + k] = static_cast<uint16_t>((e[2 * k] << 8) | e[2 * k + 1]);
        last = n;
    }
}

constexpr uint32_t kCameraLeast = kVars - 0xC46;
constexpr uint32_t kCameraBehind = kVars - 0xC12;

// The camera's bounds hold the view in play; and in an interlude with the camera inside them, as the
// elevator's car arriving at the shaft: else the view would move over as play starts.
bool Bounded(int camera) {
    const uint16_t step = Ram16(kStep);
    return step == kStepPlay ||
           (step == 0x0c && camera >= static_cast<int16_t>(Ram16(kCameraLeast)) &&
            camera <= static_cast<int16_t>(Ram16(kCameraMost)));
}

// The camera never goes past its right bound (A5-C48: a section's end, as the train's last car, or
// the last stage's elevator shaft), so the board never shows the map more than 384 pixels past
// it: what lies there (the next car beyond a gap, an unfinished shaft) is not for showing. Coming
// to the bound the view slides left, a pixel for each of the camera's, and the players' right
// bound, which follows the view, is the board's at the end. The least the view may be moved left.
int Held(int camera) {
    if (!Bounded(camera)) return -kSide;
    return std::clamp(camera + kSide - static_cast<int16_t>(Ram16(kCameraMost)), -kSide, kSide);
}

// So on the left, for the start of a section (a room entered by its door, a fight the camera is
// held for): the camera's left bound (A5-C46) is set there by the stage's script, and then
// raised behind the camera as it goes (to its farthest less 20, A5-C12), so the section's start is
// the bound whenever it is above that, and stays until the script sets a lower one. The most the
// view may be moved left.
int Section(int camera) {
    if (!Bounded(camera)) {
        sectionStart = -0x8000;
        return kSide;
    }
    const int least = static_cast<int16_t>(Ram16(kCameraLeast));
    if (least > static_cast<int16_t>(Ram16(kCameraBehind)) || least < sectionStart) {
        // (the camera held for a fight in play, the bound set where it stands: what the view shows
        // already stays, or the view would jump over; a room entered in an interlude starts at its bound)
        const bool held = Ram16(kStep) == kStepPlay && lastWide && least > sectionStart;
        sectionStart = held ? std::max(sectionStart, std::min(least, camera - kSide - cameraShift)) : least;
    }
    return std::clamp(camera - kSide - sectionStart, -kSide, kSide);
}

// The ending's street (behind the van, after the King building falls: stage 6's end, step 10): the
// camera stands still and scroll 2 runs on by itself, the street going left; the game puts in each
// column just ahead of the board's right edge and its map, coming round, has the street far ahead
// where the left strip would show what went by. The view keeps to the right.
bool EndingStreet(const Machine &m) {
    if (Ram8(kStage) != 5 || Ram16(kStep) != kStepEnd) return false;
    const int camera = static_cast<int16_t>(Ram16(kCameraX));
    return std::abs(static_cast<int16_t>(m.cpsA[8] - (camera - 64))) > 16;
}

// The King building's fall (stage 6's end, step 10): a picture 320 wide, its skyline on scroll 3 (two tiles
// over and over) and under it a dark block on scroll 1 (one tile), black beside them, in the board's
// own columns too. Widened in the maps themselves, all round: the block's rows (its tile at the
// picture's middle) are the block's tile where they are blank, the skyline's rows (a run of two tiles
// over and over through the middle) have its two tiles where they are blank as far as the picture
// goes. The game puts the block's own columns back as the next scene starts, and later clears the maps
// whole: until then what was added is taken out here (the skyline's tiles and the block's tile
// beyond the board's 384 columns, where the game never has them). A state has them.
constexpr uint16_t kFallBlock = 0x0016, kTextBlank = 0x0020, kSkyBlank = 0x1b80;
constexpr uint16_t kSkyline[] = {0x1f2d, 0x1f62, 0x1f63, 0x1bba, 0x1bbb, 0x1bbe, 0x1bbf};

void WidenFall(Machine &m) {
    if (Ram8(kStage) != 5 || Ram16(kStep) != kStepEnd) return;
    const auto word = [&m](unsigned at) {
        return static_cast<uint16_t>((m.videoRam[at] << 8) | m.videoRam[at + 1]);
    };
    const auto put = [&m](unsigned at, uint16_t code, uint16_t attr) {
        m.videoRam[at] = static_cast<uint8_t>(code >> 8);
        m.videoRam[at + 1] = static_cast<uint8_t>(code);
        m.videoRam[at + 2] = static_cast<uint8_t>(attr >> 8);
        m.videoRam[at + 3] = static_cast<uint8_t>(attr);
    };
    const unsigned text = (m.cpsA[1] << 8) & 0x3c000, sky = (m.cpsA[3] << 8) & 0x3c000;
    if (text + 0x4000 > m.videoRam.size() || sky + 0x4000 > m.videoRam.size()) return;
    const auto textAt = [text](int col, int row) {
        col &= 63, row &= 63;
        return text + 4 * ((row & 0x1f) + (col << 5) + ((row & 0x20) << 6));
    };
    const auto skyAt = [sky](int col, int row) {
        col &= 63, row &= 63;
        return sky + 4 * ((row & 0x07) + (col << 3) + ((row & 0x38) << 6));
    };
    // (the map's column at the middle of the board's picture, and the first of its 384 columns)
    const int textLeft = (m.cpsA[6] + Video::kFirstColumn) & 0x1ff;
    const int skyLeft = (m.cpsA[10] + Video::kFirstColumn) & 0x7ff;
    const int textMiddle = (textLeft + Video::kWidth / 2) >> 3;
    const int skyMiddle = (skyLeft + Video::kWidth / 2) >> 5;
    bool fall = false;
    for (int row = 0; row < 64 && !fall; row++) {
        fall = word(textAt(textMiddle, row)) == kFallBlock && word(textAt(textMiddle, row) + 2) == 0;
    }
    if (!fall) {
        for (int row = 0; row < 64; row++) {
            for (int col = 0; col < 64; col++) {
                const int x = ((col << 3) - textLeft) & 0x1ff;
                if (x >= Video::kWidth && word(textAt(col, row)) == kFallBlock) {
                    put(textAt(col, row), kTextBlank, 0);
                }
                const int skyX = ((col << 5) - skyLeft) & 0x7ff;
                for (uint16_t code : kSkyline) {
                    if (skyX >= Video::kWidth && word(skyAt(col, row)) == code) {
                        put(skyAt(col, row), kSkyBlank, 0);
                    }
                }
            }
        }
        return;
    }
    for (int row = 0; row < 64; row++) {
        if (word(textAt(textMiddle, row)) != kFallBlock) continue;
        for (int col = 0; col < 64; col++) {
            if (word(textAt(col, row)) == kTextBlank) put(textAt(col, row), kFallBlock, 0);
        }
    }
    constexpr int kReach = 9; // (the picture's half, 256 columns, in scroll 3's tiles, and one more)
    for (int row = 0; row < 64; row++) {
        if (word(skyAt(skyMiddle, row)) == kSkyBlank) continue;
        int first = skyMiddle, last = skyMiddle;
        while (first > skyMiddle - kReach && word(skyAt(first - 1, row)) != kSkyBlank) first--;
        while (last < skyMiddle + kReach && word(skyAt(last + 1, row)) != kSkyBlank) last++;
        bool twoByTwo = last - first >= 3;
        for (int col = first; twoByTwo && col + 2 <= last; col++) {
            twoByTwo = word(skyAt(col, row)) == word(skyAt(col + 2, row));
        }
        if (!twoByTwo) continue;
        for (int col = last + 1; col <= skyMiddle + kReach && word(skyAt(col, row)) == kSkyBlank; col++) {
            const unsigned from = skyAt(col - 2, row);
            put(skyAt(col, row), word(from), word(from + 2));
        }
        for (int col = first - 1; col >= skyMiddle - kReach && word(skyAt(col, row)) == kSkyBlank; col--) {
            const unsigned from = skyAt(col + 2, row);
            put(skyAt(col, row), word(from), word(from + 2));
        }
    }
}

void PunisherWideFrame(Machine &machine) {
    auto &wide = machine.video.wide;
    wide.side = FeatureOn("widescreen") ? kSide : 0;
    const bool fixedMap = machine.cpsA[2] == machine.cpsA[3];
    wide.tile = (wide.side && fixedMap) ? FixedScreenSide : nullptr;
    if (wide.side && !fixedMap) {
        flashMachine = &machine;
        arenaMachine = &machine;
        sideTile = HasBarrelRoof(machine) ? BarrelArena : nullptr;
        wide.tile = StageTile;
        // (all by the camera the picture is drawn with: the scroll registers drawn have last frame's,
        // and going by this frame's, a camera on the move uncovered a strip beyond the room's end)
        const int camera = static_cast<int16_t>(Ram16(kCameraX));
        const bool steady = lastWide && std::abs(camera - lastCamera) <= 16;
        shownCamera = steady ? lastCamera : camera;
        const int latched = steady ? olderCamera : camera; // (the registers' as they are now)
        olderCamera = shownCamera;
        const int left = BusChase(machine) ? kSide : EmptySide(machine, false);
        const int cut = CutArtRight(machine);
        // (at once: the bus's front is cut at the board's edge)
        if (cut && cut > cameraShift) lastWide = false;
        int wanted = std::max(EmptySide(machine, true), cut) - left;
        const int most = Section(shownCamera), least = Held(shownCamera);
        // (an interlude's scenes are cut, not panned: the view is in its place from the first)
        if (Ram16(kStep) == 0x0c && (most < kSide || least > -kSide)) lastWide = false;
        // (a section narrower than the picture: as much hidden on either side)
        wanted = least > most ? (least + most) / 2 : std::clamp(wanted, least, most);
        if (EndingStreet(machine)) {
            if (cameraShift != -kSide) lastWide = false; // (at once)
            wanted = -kSide;
        }
        cameraShift = Eased(wanted);
        // (a shake, on the scroll registers alone, would show the strip beyond the bound: the scenery
        // keeps off the bound by the shake's size, this frame's or last frame's, the registers being
        // changed again before they are drawn)
        int shake = std::abs(static_cast<int16_t>(machine.cpsA[8] - (latched - 64)));
        if (shake > 16) shake = 0;
        const int reach = std::max(shake, lastShake);
        lastShake = shake;
        sceneryShift = cameraShift;
        if (least <= most) sceneryShift = std::max(std::min(cameraShift, most - reach), least + reach);
    } else {
        cameraShift = sceneryShift = 0;
        lastWide = false;
    }
    wide.scroll[1] = wide.scroll[2] = sceneryShift;
    wide.object = wide.side ? ObjectShift : nullptr;
    wide.signedCps1X = wide.side != 0;
    listMachine = &machine;
    machine.video.objectsTaken = wide.side ? ListTaken : nullptr;
    if (wide.side) WidenFall(machine);
}

// The view's shift as it is, what its easing goes by, the section's start, the camera of two frames
// before and the last shake's size (a state saved before they were kept has none; one saved before the
// section's start, no start; one before the last two, last frame's camera and no shake)
void PunisherWideState(Archive &ar) {
    std::vector<int32_t> kept = {cameraShift, lastCamera, lastWide, sectionStart, olderCamera, lastShake};
    if (ar.Saving() || !ar.AtEnd()) ar.Vec(kept);
    if (!ar.Saving() && kept.size() >= 3) {
        cameraShift = kept[0];
        lastCamera = kept[1];
        lastWide = kept[2] != 0;
        sectionStart = kept.size() >= 4 ? kept[3] : -0x8000;
        olderCamera = kept.size() >= 6 ? kept[4] : lastCamera;
        lastShake = kept.size() >= 6 ? kept[5] : 0;
    }
}

void RegisterPunisherWide() {
    AddHook(HookAt(At(0x014C94)), "WideListBudget", ListBudget);
    Game &game = TheGame();
    game.features.push_back({"widescreen", "Display", "Widescreen",
        "Draw the stage in 16:9 and extend the horizontal playing area.", kFeatureFirstPage});
    game.widestPicture = [] { return Video::kWidth + (FeatureOn("widescreen") ? 2 * kSide : 0); };
    AddHook(HookAt(At(0x02075E)), "WidePlayerBounds", PlayerBounds);
    AddHook(HookAt(At(0x096378)), "WideEntryEarly", EntryEarly);
    AddHook(HookAt(At(0x0963B0)), "WideEntryMade", EntryMade);
    AddHook(HookAt(At(0x0963FC)), "WideEntryPlaced", EntryPlaced);
    AddHook(HookAt(At(0x096868)), "WideWavePlace", WavePlace);
    AddHook(HookAt(At(0x02652E)), "WideBonusSight", BonusSightBounds);
    AddHook(HookAt(At(0x000FA8)), "WideActorEdge", ActorEdge<0>);
    AddHook(HookAt(At(0x000FEC)), "WideActorBox", ActorEdge<1>);
    ObjectEdges(UnsignedEdge<3, 448>, {
        HookAt(At(0x0150D0)), HookAt(At(0x0151BE)), HookAt(At(0x015272)), HookAt(At(0x015588)), HookAt(At(0x01582C)),
        HookAt(At(0x015902)), HookAt(At(0x015920)), HookAt(At(0x01593A)), HookAt(At(0x016036)), HookAt(At(0x016144)),
        HookAt(At(0x0161BC)), HookAt(At(0x016274)), HookAt(At(0x0162F8)), HookAt(At(0x01684E)), HookAt(At(0x0168D8)),
        HookAt(At(0x016C3C)), HookAt(At(0x016C5E)), HookAt(At(0x016C78)), HookAt(At(0x016D12)), HookAt(At(0x016D34)),
        HookAt(At(0x016D4E))
    });
    ObjectEdges(UnsignedEdge<3, 464>, {
        HookAt(At(0x0151EC)), HookAt(At(0x0152A6)), HookAt(At(0x015600)), HookAt(At(0x01595C)), HookAt(At(0x01597A)),
        HookAt(At(0x015994)), HookAt(At(0x016172)), HookAt(At(0x0161EA)), HookAt(At(0x0162A8)), HookAt(At(0x01632C)),
        HookAt(At(0x016C9A)), HookAt(At(0x016CBC)), HookAt(At(0x016CD6)), HookAt(At(0x016D70)), HookAt(At(0x016D92)),
        HookAt(At(0x016DAC))
    });
    ObjectEdges(LeftEdge<-64>, {
        HookAt(At(0x015320)), HookAt(At(0x0153E0)), HookAt(At(0x015436)), HookAt(At(0x0154C2)), HookAt(At(0x0156AE)),
        HookAt(At(0x0163AA)), HookAt(At(0x016438)), HookAt(At(0x0164F8)), HookAt(At(0x01654E)), HookAt(At(0x0165AC)),
        HookAt(At(0x016616)), HookAt(At(0x0166A6)), HookAt(At(0x016776)), HookAt(At(0x01698E)),
        HookAt(At(0x016A6A))
    });
    ObjectEdges(RightEdge, {
        HookAt(At(0x015328)), HookAt(At(0x0153E8)), HookAt(At(0x01543E)), HookAt(At(0x0154CA)), HookAt(At(0x0156B6)),
        HookAt(At(0x0163B2)), HookAt(At(0x01643E)), HookAt(At(0x016500)), HookAt(At(0x016556)), HookAt(At(0x0165B4)),
        HookAt(At(0x01661E)), HookAt(At(0x0166AE)), HookAt(At(0x01677E)), HookAt(At(0x016996)),
        HookAt(At(0x016A72))
    });
    ObjectEdges(LeftEdge<49>, {
        HookAt(At(0x015354)), HookAt(At(0x015522)), HookAt(At(0x015706)), HookAt(At(0x0163DE)), HookAt(At(0x016468)),
        HookAt(At(0x016706)), HookAt(At(0x0167DA)), HookAt(At(0x0169E6)),
        HookAt(At(0x016AC2))
    });
    ObjectEdges(FlippedRightEdge, {
        HookAt(At(0x015362)), HookAt(At(0x015530)), HookAt(At(0x015714)), HookAt(At(0x015896)), HookAt(At(0x0163EA)),
        HookAt(At(0x016476)), HookAt(At(0x016714)), HookAt(At(0x0167E8)), HookAt(At(0x0169F4)),
        HookAt(At(0x016AD0))
    });
    ObjectEdges(UnsignedEdge<0, 448>, {
        HookAt(At(0x015A24)), HookAt(At(0x015A8E)), HookAt(At(0x015AF8)), HookAt(At(0x015B30))
    });
    ObjectEdges(UnsignedEdge<0, 464>, {
        HookAt(At(0x015A58)), HookAt(At(0x015AC2))
    });
}
} // namespace cps2recomp
