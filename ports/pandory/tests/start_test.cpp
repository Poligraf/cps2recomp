// The cabinet's Start keys: coin then Start, a tap made long enough, a 1+2 chord that does nothing in the game.
//   g++ -std=c++20 -I../src start_test.cpp -o start_test && ./start_test
#include "pandory_start.h"
#include <cstdio>
#include <string>
#include <vector>
#include <algorithm>
using pandory::StartFilter;
static int fails;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); fails++; } } while (0)

// Steps `f` with `downs` (one char a frame: '1' down, '0' up); returns what the game got: 'c' coin, 's' start, '.' nothing
static std::string Run(StartFilter &f, const std::string &downs) {
    std::string out;
    for (char d : downs) {
        const pandory::StartKey k = f.Step(d == '1');
        out += k.coin ? (k.start ? 'B' : 'c') : (k.start ? 's' : '.');
    }
    return out;
}

int main() {
    {   // a long press: held back, a coin, a gap, then Start for as long as it is held
        StartFilter f;
        const std::string got = Run(f, std::string(20, '1') + "0000");
        CHECK(got.substr(0, 6) == "......");
        CHECK(got.substr(6, 4) == "cccc");
        CHECK(got.substr(10, 2) == "..");
        CHECK(got.substr(12, 8) == "ssssssss");
        CHECK(got.substr(20) == "....");
        CHECK(!f.Busy());
    }
    {   // a one-frame tap: the coin and a Start of kPulse frames all the same
        StartFilter f;
        const std::string got = Run(f, "1" + std::string(23, '0'));
        CHECK(got.substr(6, 4) == "cccc");
        CHECK(got.substr(12, 5) == "sssss");
        CHECK(got.substr(17).find_first_not_of('.') == std::string::npos);
    }
    {   // never a coin and Start in the same frame, and the coin always before Start
        for (int len = 1; len < 30; len++) {
            StartFilter f;
            const std::string got = Run(f, std::string(len, '1') + std::string(30, '0'));
            CHECK(got.find('B') == std::string::npos);
            CHECK(got.find('c') < got.find('s'));
            CHECK(std::count(got.begin(), got.end(), 'c') == 4);
        }
    }
    {   // the chord: 1 down, 2 down three frames later (Cancel on both); neither gives anything, held or let go
        StartFilter one, two;
        bool latched = false;
        std::string a, b;
        for (int frame = 0; frame < 40; frame++) {
            const bool d1 = frame < 25, d2 = frame >= 3 && frame < 30;
            if (frame == 3) {
                CHECK(pandory::ChordDown(true, false, d1, latched));
                one.Cancel();
                two.Cancel();
            }
            if (frame == 4) {
                CHECK(!pandory::ChordDown(true, false, true, latched)); // (the same chord: once)
            }
            pandory::ChordRelease(d1, d2, latched);
            const pandory::StartKey k1 = one.Step(d1), k2 = two.Step(d2);
            a += k1.coin || k1.start ? 'x' : '.';
            b += k2.coin || k2.start ? 'x' : '.';
        }
        CHECK(a.find('x') == std::string::npos);
        CHECK(b.find('x') == std::string::npos);
        CHECK(!latched);
        // and afterwards a press works again
        const std::string got = Run(one, std::string(15, '1') + "000000");
        CHECK(got.substr(6, 4) == "cccc");
    }
    {   // a key held through Cancel stays dead until let go
        StartFilter f;
        Run(f, "111");
        f.Cancel();
        CHECK(Run(f, std::string(30, '1')).find_first_not_of('.') == std::string::npos);
        CHECK(Run(f, "0" + std::string(15, '1')).substr(7, 4) == "cccc");
    }
    std::printf(fails ? "FAILED %d\n" : "start keys ok\n", fails);
    return fails != 0;
}
