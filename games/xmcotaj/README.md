# X-Men: Children of the Atom (Japan) Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about X-Men: Children of the Atom's release of January 1995; the
> [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *X-Men: Children of the Atom* (Capcom, 1994, CPS-2 board) as it was
last released in Japan, for macOS, Linux (Steam Deck included) and Windows, made by static recompilation.

This is the release of 1995-01-05, three months before the [last European one](../xmcota/README.md): the last one Japan,
the USA and Asia had, and the one the [restorations](#x-men-children-of-the-atom-in-english) are made for. Its program is the
European one's laid out a little differently, so it is a port of its own; the launcher has both in one tile, in its
**Version** list. It builds the same sources, so it has everything the European one has: the **training mode**, the
**alternative modes**, **widescreen**, **custom colours**, the **hidden characters** with no code (Juggernaut, Magneto and
Akuma), online play and the rest. The [European page](../xmcota/README.md) describes them.

> **Beta.** Its code is checked instruction by instruction, but nobody has played it by hand yet. Expect rough edges,
> and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `xmcotaj` (Japan, 950105) with its key
file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Marvel. *X-Men* and its characters are
trademarks of Marvel Characters, Inc.

![The title screen](../../docs/screenshots/xmcotaj/title.png)

![A fight](../../docs/screenshots/xmcotaj/fight.png)

## X-Men: Children of the Atom in English

[The restorations](https://arcadepatches.com/xmcota-restoration/) by Steve Gordon (strygo) are this release with its full win
quotes, story scenes, endings and Continue tips, in a new English translation (`xmcotare`) or in Japanese (`xmcotarej`). Both
play by the Japanese rules, and in both a defeated Akuma player can come back in without the game leaving out Magneto. The kit
makes the sets from your own `xmcotaj.zip`, as its readme says. Show the launcher the `xmcotare.zip` or `xmcotarej.zip` it makes
in `out/hbmame`; each is then in the Version list, with everything this port adds. Version rc1 is the one supported.

![A story scene in the English Restoration](../../docs/screenshots/xmcotaj/restoration.png)

## What you need

- The ROM set `xmcotaj` (*X-Men: Children of the Atom*, Japan 950105): `xmcotaj.zip` or a folder with its files,
  including `xmcotaj.key`. A merged zip with its clones in it works too: the launcher finds each file by checksum. The same
  release's other sets work too, each as the board plays in its region: `xmcotau` (USA 950105), `xmcotaa` (Asia 950105),
  `xmcotar1` (Euro 950105) and `xmcotahr1` (Hispanic 950105). The European 950331 plays in [its own port](../xmcota/README.md);
  the older dates are refused.
- One of: macOS 13 or later; Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- A gamepad or stick with six buttons is recommended.
- **Online**, both players need this version, and the same restoration if it is one.

## Building from source

With your own ROM set in `rom/xmcotaj/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3, from the repository's top:

```sh
make GAME=xmcotaj            # twice the first time
make GAME=xmcotaj explore    # once: finds the game's code by made-up play and translates it
make GAME=xmcotaj run
make GAME=xmcotaj check FRAMES=40000 MOVIE=games/xmcotaj/movies/ladder.txt
```

[docs/BUILDING.md](../../docs/BUILDING.md) has every platform, the checks and the release builds, and
[PROGRESS.md](PROGRESS.md) what was found about the game and what is next.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data and nothing derived from it.
