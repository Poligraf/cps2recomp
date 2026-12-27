# Mercs Recomp

> Part of **[CPS-2 Recomp](../../README.md)**: one download and one launcher for every Capcom arcade game this
> project has ported. This page is about Mercs; the [main page](../../README.md) says how to download and play.

An unofficial native PC port of the arcade game *Mercs* (Capcom, 1990, CPS-1 board; *Senjou no Ookami II* in Japan)
for macOS, Linux (Steam Deck included) and Windows, made by static recompilation: a vertical run-and-gun for up to
three players, or four with the port's own fourth, with free play, cheats, a mission to start at, a score attack,
attract mode choices and viewers for its missions and its three Mercs, on its upright screen.

**No game files are included.** You need your own copy of the game: the arcade ROM set `mercs` (World, 900302), from a
board you own. This project cannot help you get one.

This project is not affiliated with, endorsed by, or sponsored by Capcom.

![The title](../../docs/screenshots/mercs/title.png)

![Mission 1: the jungle](../../docs/screenshots/mercs/play.png)

## What it is

The game's 68000 program is translated ahead of time into C++ and compiled into the port, and so is its sound
program; what the program expects of the board is code written for this project, not an emulator.

- **Three players at once**, as the board has them, each with a keyboard layout or a gamepad of their own: three
  Mercs sent to free the former President, through seven missions on foot and in the vehicles they find. Or
  **four**, with a fourth Merc of the port's own ([below](#four-players)).
- **The upright screen**: the board's monitor stood on end, and the port shows its picture standing up.
- Plays with a keyboard, a gamepad or an arcade stick; every key and button can be changed, for each player, in the
  launcher, where the buttons are called what the game calls them: **Shoot** and **Mega Crash**.
- An in-game menu (Esc or `F1`; on a gamepad, the left stick's click or Start and Select together) with save states,
  speed (1/8 to 8x), pause and frame advance, the cheats, every feature, and a Reset all options row.
- **Pure** plays exactly as the board does. **Enhanced** (the default) adds free play. Every other feature is a switch
  of its own.
- **Free play**: the board has none of its own; Start gives a credit, which the game takes as it takes a coin's.
- **Start at mission**: a new game begins at the start of the mission chosen (1 to 7).
- **Alternative modes**, at the head of the in-game menu:
  - **Attract mode**: the game's own show on a loop, with its sound on: all of it, or only the title, only the
    demonstrations, only the story and the three Mercs, or only the ranking.
  - **Score attack**: one player and one credit from the start, no continue and no cheats, for the best score, which
    is kept.
  - **Stage viewer**: a mission with nobody in it, from its start up to its boss, by itself at the speed you choose
    or with the stick (up goes on). The game only ever scrolls on, so the viewer does too, and begins the mission again
    at the boss.
  - **Model viewer**: Joseph Gibson, Thomas Clarke or Howard Powell by himself, at any size, on the mission chosen or
    on white or black, moved with player 1's controls or going through his animations (walking, aiming and more).
- **Custom soundtrack**: your own music files in place of the board's music ([how](../../docs/SOUNDTRACK.md)); the
  game names its pieces in `songs.txt`.
- **Rapid fire**: a button held down is pressed again and again, for the first button (Shoot) or for both.
- **Cheats**: infinite health, infinite Mega Crash and infinite time (the mission's clock stands still), for every
  player.
- The board's operator settings on the Board page (players and coin slots, difficulty, continue, demo sound, two
  coins to start), each as the board is set unless you choose; or the game's own test menu from the in-game menu.
- **The ranking kept**: the board forgets its ranking at power off; the port keeps it in your saves folder.
- **Straight to the title**: at a start or a reset, the board's start, the warning and the story run unseen.
- **Online**: two, three or four players on their own machines (or two at one), with rollback.
- The picture your way (Display page): sharp, whole pixels or smooth; 4:3, square pixels or the whole screen; and
  the window's size. Run-ahead takes a frame or two of input lag away.
- Your ROM set is only ever read. Settings, save states and the board's settings go in your own user folder, or
  beside the launcher in [portable mode](../../docs/LAUNCHER.md#portable-mode).

![Three players in mission 1](../../docs/screenshots/mercs/three-players.png)

![The model viewer: Joseph Gibson walking, large](../../docs/screenshots/mercs/model-viewer.png)

## Four players

Mercs is a three-player game. The port adds a fourth player of its own, which the board's program does not have.

- The Board page's **Players** setting has "Four, a slot each" and "Four, one slot".
- The fourth is Charlie Nash: Joseph Gibson, player 1's Merc, in green. It joins with Start at the screen before a game
  (where the credits show four, and "1P,2P,3P OR 4P PUSH START") or at any time in a mission, and can start a game
  alone.
- Four equal panels: the score over the portrait at the top, the Mega Crashes and health at the bottom, the fourth's
  at the right with its portrait turned to face the others. The words (PUSH START, INSERT COIN, CONTINUE, GAME OVER,
  NAME) are the game's own letters, a word a line, to fit a quarter of the upright screen.
- Its own coin slot, credits, continue countdown and game over; the game ends when the last of the four is out, and
  the fourth's name goes in the ranking as the others' do.
- Enemies go for the fourth as for the others, its shots and its Mega Crash score for it, and the four keep each
  other from walking through one another.
- At a mission's end: its column in the tally, with the time's bonus, its Mega Crash bonus and its vitality; its place
  beside the others at the next mission; and, when it has the most health left, the picture after the boss is its own
  (player 1's Merc turned, in green). In the ending it walks to the plane with the other three.
- The story's fourth Merc: after Thomas Clarke's card, Charlie Nash's: Joseph Gibson's card turned left to right,
  portrait and background, the portrait in green, his name in the cards' red letters.
- Vehicles: the jeep keeps its three seats (the fourth walks alongside); the tank has a fourth, at the back between
  its two side riders, with its own ENTER mark: with three aboard, the fourth boards it as they did. The one-seat ones
  go to whoever gets there first.
- Online too: with Players in the match at 4 on the host's Online page, a match is for four people, one or two at each
  machine ([how](../../docs/ONLINE.md)).

![Four players in mission 1](../../docs/screenshots/mercs/four-players.png)

## What you need

- The ROM set `mercs` (*Mercs*, World 900302): `mercs.zip` or a folder with the set's files. The launcher checks every
  file by checksum and tells you which is missing or different. The USA set of the same date (`mercsur1`) and the
  Japanese one (`mercsj`, *Senjou no Ookami II*) play too: their program is this one's but for the region. The later
  USA revision (`mercsu`, 900608) is another program to the port, and will not do yet.
- One of: macOS 13 or later (Apple silicon or Intel); Linux x86_64 or SteamOS; Windows 10 or 11, 64-bit.
- For three or four players: a gamepad each, or keys chosen for the other players on the Controllers page.

## Playing

Mercs comes with [CPS-2 Recomp](../../README.md#getting-started): open its launcher and show it your ROM set (drop
`mercs.zip` or its folder on the window, or choose the folder you keep your sets in), then press **Play** beside it.
From a terminal, `cps2recomp-launcher --play mercs` starts it straight away; the game's own program (`mercs`, beside the
launcher) runs by itself too: `mercs --help` lists what it takes.

## Building from source

With your own ROM set in `rom/mercs/` (ignored by Git), from the repository's top:

```sh
make GAME=mercs            # twice the first time
make GAME=mercs explore    # once: finds the game's code by made-up play and translates it
make GAME=mercs run
make GAME=mercs check FRAMES=40000 MOVIE=games/mercs/movies/ladder.txt ARGS="--features free_play,infinite_health,infinite_time"
```

[PROGRESS.md](PROGRESS.md) has what was found of the game; [docs/BUILDING.md](../../docs/BUILDING.md) has every
platform.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](../../CONTRIBUTING.md) for the rules (above all:
nothing from the game, ever).

## License and credits

GPL-3.0-only (see [LICENSE](../../LICENSE)); [THIRD_PARTY_NOTICES.md](../../THIRD_PARTY_NOTICES.md) lists what comes
from other projects. The repository holds no game data: the names header's addresses are numbers.
