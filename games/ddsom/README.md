# Dungeons & Dragons: Shadow over Mystara Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Dungeons & Dragons: Shadow over Mystara; the [main page](../../README.md) says
> how to download and play.

An unofficial native PC port of the arcade game *Dungeons & Dragons: Shadow over Mystara* (Capcom, 1996, CPS-2 board)
for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: a fantasy beat-'em-up for up to four
players, with free play, cheats, a score attack, attract mode choices and the board's own settings.

> **Early.** The game plays from its start through its first stages, with one player and with four, and its code is
> checked frame by frame against the interpreter, but it has been played on few machines and controllers yet, and not
> to its ending. Expect rough edges, and please [report what you find](#feedback-and-contributing).

**No game files are included.** You need your own copy of the game: the arcade ROM set `ddsomu` (USA, 960619) with its
key file, from a board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Wizards of the Coast. *Dungeons & Dragons*
is a trademark of its owners.

![The title](../../docs/screenshots/ddsom/title.png)

![The Thief on the bridge before the Dark Warrior](../../docs/screenshots/ddsom/play.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program; what the program expects of the board is code written for this project, not an emulator.

- **Four players at once**, each with a keyboard layout or a gamepad of their own: the Fighter, the Cleric, the Elf,
  the Dwarf, the Thief and the Magic-User, who level up, buy from the shops, cast spells and choose their way. The board
  as it left the factory takes two; the Board page's **Players** setting lets four play (on in Enhanced), on one coin
  chute, two or four.
- Plays with a keyboard, a gamepad or an arcade stick; every key and button can be changed, for each player, in the
  launcher, where the buttons are called what the game calls them: **Attack**, **Jump**, **Select** (goes through the
  items and spells carried) and **Use** (uses the one chosen). The board's four-player cabinet has each player's fourth
  button where the toolkit reads it (`board = cps2 four_buttons`).
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x), pause and frame advance, the cheats, every feature, and a Reset all options row.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play and four players. Every other
  feature is a switch of its own.
- **Free play**: the board's own (its coin mode's last choice), kept in its settings memory, so that the menu's Free
  play and the test menu's are one.
- **Alternative modes**, at the head of the in-game menu:
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the story, or only the
    demonstration fights and the characters' files between them.
  - **Score attack**: one player and one credit from the start, no continue and no cheats, for the best experience,
    which is kept.
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md)); the
  game names its pieces in `songs.txt` (the stages heard so far, player select, the village, continue).
- **Rapid fire**: a button held down is pressed again and again, for the first button (Attack) or for all of them.
- **Cheats**: infinite health, infinite time (the stage's clock, which calls HURRY UP and counts down, stands still)
  and infinite silver, for every player.
- The board's operator settings on the Board page (players and coin chutes, difficulty 1-8, continue, demo sound), each
  as the board is set unless you choose; or the game's own test menu from the in-game menu.
- **The ranking kept**: the board forgets its ranking at power off; the port keeps it in your saves folder.
- **Straight to the title**: at a start or a reset, the board's start, the warning and the story run unseen.
- **Online**: two, three or four players on their own machines (or two at one), with rollback.
- The picture your way (Display page): sharp, whole pixels or smooth; 4:3, square pixels or the whole screen; and
  the window's size. Run-ahead takes a frame or two of input lag away.
- Your ROM set is only ever read. Settings, save states and the board's settings memory go in your own user folder, or
  beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Four players: two Fighters and two Thieves in the Broken Lands](../../docs/screenshots/ddsom/four-players.png)

## What you need

- The ROM set `ddsomu` (*Dungeons & Dragons: Shadow over Mystara*, USA 960619): `ddsomu.zip` (with `ddsom.zip`
  beside it, if your collection keeps the shared files there) or a folder with the set's files, including
  `ddsomu.key`. The launcher checks every file by checksum and tells you which is missing or different. The same
  release's other sets work too, each as the board plays in its region: `ddsomj` (Japan 960619) and `ddsoma` (Asia
  960619). The Europe set of that date (`ddsom`) has other program ROMs, and the earlier revisions are other programs:
  those will not do.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- For four players: four gamepads, or keys chosen for the other players on the Controllers page.

## Playing

Dungeons & Dragons: Shadow over Mystara comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher
and show it your ROM set (drop `ddsomu.zip` or its folder on the window, or choose the folder you keep your sets in),
then press **Play** beside it. From a terminal, `cps2recomp-launcher --play ddsom` starts it straight away; the game's
own program (`ddsom`, beside the launcher) runs by itself too: `ddsom --help` lists what it takes.

## Building from source

With your own ROM set in `rom/ddsom/` (ignored by Git), from the repository's top:

```sh
make GAME=ddsom            # twice the first time
make GAME=ddsom explore    # once: finds the game's code by made-up play and translates it
make GAME=ddsom run
make GAME=ddsom check FRAMES=40000 MOVIE=games/ddsom/movies/ladder.txt
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
