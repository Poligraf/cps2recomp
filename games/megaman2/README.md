# Mega Man 2: The Power Fighters Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Mega Man 2: The Power Fighters; the [main page](../../README.md) says how to
> download and play.

An unofficial native PC port of the arcade game *Mega Man 2: The Power Fighters* (Capcom, 1996, CPS-2 board; *Rockman 2:
The Power Fighters* in Japan) for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: Mega Man,
Proto Man, Bass and Duo, one or two at once, against the robots of three stories, one boss after another, with hit boxes,
stage and model viewers, a score attack, free play, the board's own settings and cheats.

> **Early.** Made-up play has gone through the three stories to their endings and the code is checked frame by frame against
> the interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `megaman2` (USA 960708), from a
board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom. *Mega Man* is a trademark of Capcom.

![The title](../../docs/screenshots/megaman2/title.png)

![Two players at Wily Machine](../../docs/screenshots/megaman2/fight.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program. What the program expects of the board is code written for this project, not an emulator: the CPS-2's video,
its inputs, its settings memory and QSound.

- **One or two players at once**, each with a keyboard layout or a gamepad of their own, and **online** with another
  player (rollback, as the other games). The buttons are what the game has: **Shot** (held, it charges), **Jump** and
  **Weapon change**.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none),
  the cheats and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play (the board's own). Every other
  feature is a switch of its own.
- **Start at boss**: a new game begins with any of the 24 fights of the three stories (Search for Wily, Rescue Roll,
  Recover the new parts), and goes on from there. The seventh boss and Wily Machine are met with the weapons of the six
  robots before them.
- **Hit boxes**, on the Cheats page and in every mode but the viewers, the board's own game too: where the players, the
  bosses and what they send out can be hit (blue), and every attack (red), as the game tests them.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit from the first fight, no continue and no cheats; the best score is kept.
  - **Stage viewer**: the stage of any of the 24 fights with nobody on it: no players, boss or panel, only the stage with
    what moves in it, and its music; or every one in turn.
  - **Model viewer**: Mega Man, Proto Man, Bass or Duo alone, or any of the 22 bosses, on any of the stages or on white or
    black, at any size, going through any of the animations; the four are moved with your controls too.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story with the title, the
    demonstration fights or the high scores.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#mega-man-2-the-power-fighters)), a song for every boss among them.
- **The high scores and best times** of the three stories are kept from one play to the next, which the board does not do.
- **Cheats**: infinite energy, infinite time, bosses who fall in one hit, every weapon of the story from the first fight,
  and infinite weapon energy.
- **Slowdown** (the Game page): arcade perfect, the default: the processor waits for its memory and the video chip as
  on the board, so the game slows where and as much as the board does ([docs/TIMING.md](../../docs/TIMING.md)); or none:
  the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's start, its notices and the story run unseen.
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder,
  or beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The model viewer: Mad Grinder](../../docs/screenshots/megaman2/model-viewer.png)

## The board's settings

On the Board page, each "As the board is set" unless you choose. A new board has the settings in bold.

| Setting | Choices |
| --- | --- |
| Difficulty | Easy, **normal**, hard, very hard |
| Time | 99, **89**, 69, 59 |
| Continue | Off, **on** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `megaman2` (*Mega Man 2: The Power Fighters*, USA 960708): `megaman2.zip`, or a folder with the set's files,
  the key file `megaman2.key` among them. The launcher checks every file by checksum and tells you which is missing or
  different. The Asian set (`megaman2a`) and Japan's *Rockman 2* (`rockman2j`), of the same date, play too, each with its
  own title and language. The Hispanic set (`megaman2h`, 960712) is another revision, another program to the port, and
  will not do.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.
- For two players: two gamepads, or keys chosen for the second player on the Controllers page.

## Building from source

With your own ROM set in `rom/megaman2/` (ignored by Git), from the repository's top:

```sh
make GAME=megaman2            # twice the first time
make GAME=megaman2 explore    # finds more of the game's code by made-up play, if you want it
make GAME=megaman2 run
make GAME=megaman2 check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and no key: the names header's addresses are numbers.
