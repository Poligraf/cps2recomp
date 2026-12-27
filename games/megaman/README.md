# Mega Man: The Power Battle Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Mega Man: The Power Battle; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Mega Man: The Power Battle* (Capcom, 1995, CPS-1 board; *Rockman: The
Power Battle* in Japan) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: Mega Man, Proto
Man and Bass, one or two at once, against the robots of three courses, one boss after another, with hit boxes, stage and
model viewers, a score attack, free play, the board's own settings and cheats.

> **Early.** Made-up play has gone through the three courses to their endings and the code is checked frame by frame against
> the interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `megaman` (CPS-1, USA 951006), from
a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Mega Man* is a trademark of Capcom.

![The title](../../docs/screenshots/megaman/title.png)

![Two players at Dr. Wily's machine](../../docs/screenshots/megaman/two-players.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs and
switches, and its sound chips.

- **One or two players at once**, each with a keyboard layout or a gamepad of their own, and **online** with another
  player (rollback, as the other games). The buttons are what the game has: **Shot** (held, it charges), **Jump** and
  **Weapon change**.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none),
  the cheats and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play (the board's own). Every other
  feature is a switch of its own.
- **Start at boss**: a new game begins with any of the 24 fights of the three courses (Mega Man 1 to 2, 3 to 6, and 7), and
  goes on from there. The seventh boss and Dr. Wily are met with the weapons of the six robots before them.
- **Hit boxes**, on the Cheats page and in every mode but the viewers, the board's own game too: where the players, the
  bosses and what they send out can be hit (blue), and every attack (red), as the game tests them.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first fight, no continue and no cheats; the best score is kept.
  - **Stage viewer**: the stage of any of the 24 fights with nobody on it: no players, boss or panel, only the stage with
    what moves in it, and its music; or every one in turn.
  - **Model viewer**: Mega Man, Proto Man or Bass alone, or any of the 21 bosses, on any of the stages or on white or black,
    at any size, going through any of the animations; the three are moved with your controls too.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story with the title, the
    demonstration fights or the high scores.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#mega-man-the-power-battle)).
- **The high scores and best times** are kept from one play to the next, which the board does not do.
- **Cheats**: infinite energy, infinite time, bosses who fall in one hit, every weapon of the course from the first fight,
  and infinite weapon energy.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's start, its notices and the story run unseen.
- Your ROM set is only ever read. Settings, save states and the high scores go in your own user folder, or beside the
  launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Two players and Wood Man](../../docs/screenshots/megaman/wood-man.png)

![The model viewer: Napalm Man, large](../../docs/screenshots/megaman/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easy), **2 (normal)**, 3 (hard), 4 (hardest) |
| Time | **100**, 90, 70, 60 |
| Continue | No, **yes** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `megaman` (*Mega Man: The Power Battle*, CPS-1, USA 951006): `megaman.zip`, or a folder with the set's files.
  The launcher checks every file by checksum and tells you which is missing or different. The Asian set (`megamana`), of the
  same date, plays too, with the USA set's zip beside it (or both in one). The Japanese *Rockman* (`rockmanj`, 950922) is
  another revision, another program to the port: it will not do. The CPS-2 version (`mmancp2u`) is
  [a game of its own here](../mmancp2u/README.md).
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- For two players: two gamepads, or keys chosen for the second player on the Controllers page.

## Building from source

With your own ROM set in `rom/megaman/` (ignored by Git), from the repository's top:

```sh
make GAME=megaman            # twice the first time
make GAME=megaman explore    # finds more of the game's code by made-up play, if you want it
make GAME=megaman run
make GAME=megaman check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
