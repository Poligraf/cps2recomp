# Willow Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Willow; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Willow* (Capcom, 1989, CPS-1 board) for macOS, Linux (Steam Deck included) and Windows,
made by static recompilation: after the film, Willow with his magic and Madmartigan with his sword go by forest, wagon, island and snow to
Nockmaar Castle, to take a baby back from Queen Bavmorda, buying what they need on the way. With a start at any stage, hit boxes, stage and
model viewers, free play and cheats.

> **Early.** Made-up play has gone through every stage to the ending and the code is checked frame by frame against the
> interpreter, but nobody has played it from start to end by hand yet, and its sound has not been listened to. Please
> [report what you find](https://github.com/tmcleroy/cps2recomp/issues).

**No game files are included.** You need your own copy of the game: the arcade ROM set `willow` (CPS-1, World),
from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Lucasfilm. *Willow* is a trademark of its owner, Lucasfilm Ltd.

![The title](../../docs/screenshots/willow/title.png)

![The wagon ride](../../docs/screenshots/willow/wagon-ride.png)

![Bavmorda](../../docs/screenshots/willow/bavmorda.png)

## The controls

The stick and two buttons, as the arcade's: **Attack** (Willow throws his magic, Madmartigan swings his sword; held, the blow gathers
strength) and **Jump** (higher with Up held). Up goes in at a shop's door, or through the castle's. What the shops sell, for the gold the
enemies leave, makes the sword or the magic stronger, gives back or adds vitality, or keeps a blow off.

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound program. What
the program expects of the board is code written for this project, not an emulator: the CPS-1's video, its inputs, its switches and
its sound chips.

- **One player, or two in turn**, at one machine or **online** (rollback, as the other games).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states, speed
  (1/8 to 8x: slow motion), pause and frame advance, rapid fire, run-ahead, the slowdown (arcade perfect or none), the cheats
  and every feature.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play, the board's own. Every other feature is a switch
  of its own.
- **Start at stage**: a new game starts at any of the six.
- **Hit boxes**, on the Cheats page: what the game tests, as it tests it. Blue is where the heroes and what they fight can be hit, and red
  what hurts: magic, the sword, arrows, and whatever harms a hero by touching him.
- **Alternative modes**, at the head of the in-game menu:
  - **Score attack**: one player and one credit, no continue and no cheats; the best score is kept.
  - **Stage viewer**: any stage with nobody on it, and each of the last castle's rooms, going by at the speed you choose, or as the
    controls take it.
  - **Model viewer**: Willow or Madmartigan (moved with your controls, or going through any of their animations), or any of 22 of those
    they meet, on any stage or on white or black, at any size.
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title, the story, the demonstrations or the
    ranking.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md),
  [its songs' names](../../docs/SONGS.md#willow)).
- **The ranking** and the best score are kept from one play to the next, which the board does not do.
- **Cheats**: infinite lives, infinite vitality, infinite time, plenty of gold, full power (the strongest sword and magic) and one-hit
  knockouts.
- **Slowdown** (the Game page): arcade perfect, the default: the game slows where and as much as the board does
  ([docs/TIMING.md](../../docs/TIMING.md)); or none: the processor overclocked, and the game seldom slows.
- **Straight to the title**: at a start or a reset, the board's tests and the story before the title run unseen.
- Your ROM set is only ever read. Settings, save states and the ranking go in your own user folder, or beside the launcher in
  [portable mode](../../docs/LAUNCHER.md#portable-mode).

![The hit boxes](../../docs/screenshots/willow/hitboxes.png)

![The model viewer: the dragon of the cave](../../docs/screenshots/willow/model-viewer.png)

## The board's settings

The board's DIP switches, on the Board page, each "As the board is set" unless you choose. A new board has the settings in
bold.

| Setting | Choices |
| --- | --- |
| Difficulty | 1 (easiest) to 8 (hardest); **4** |
| Nando's speed (how fast the game gets harder) | Slow, **normal**, fast, very fast |
| Stage magic (the sword and magic a stage asks for are given) | **Off**, on |
| Vitality | 2, **3**, 4, 5 hits |
| Lives | 1, **2**, 3, 4 a credit |
| Continues | Off, **on** |
| Demo sound | Off, **on** |

## What you need

- The ROM set `willow` (*Willow*, CPS-1, World): `willow.zip`, or a folder with the set's files. The launcher checks every file by checksum
  and tells you which is missing or different. The other sets (USA and Japan) are other programs: they will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or arm64, or SteamOS; Windows 10 or 11, 64-bit.

## Building from source

With your own ROM set in `rom/willow/` (ignored by Git), from the repository's top:

```sh
make GAME=willow            # twice the first time
make GAME=willow explore    # finds more of the game's code by made-up play, if you want it
make GAME=willow run
make GAME=willow check
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every platform.

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
