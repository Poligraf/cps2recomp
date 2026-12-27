# CPS-2 Recomp

**[Join me on Discord](https://discord.gg/cyVJBEgvbE)**

[![CI](https://github.com/tmcleroy/cps2recomp/actions/workflows/ci.yml/badge.svg)](https://github.com/tmcleroy/cps2recomp/actions/workflows/ci.yml)
[![Release](https://img.shields.io/github/v/release/tmcleroy/cps2recomp?include_prereleases)](https://github.com/tmcleroy/cps2recomp/releases)
[![License: GPL-3.0](https://img.shields.io/badge/license-GPL--3.0-blue)](LICENSE)

**Unofficial native PC ports of Capcom's CPS-1 and CPS-2 arcade games, for macOS, Linux (Steam Deck and
ARM64 included), Windows and Android, in one download with one launcher.** Each game's program is translated ahead of time
into C++ and runs on a machine written for this project, not an emulator. The fighting games add a full training
mode, online play with rollback, widescreen and new modes.

**[Get started →](#getting-started)** · **[The games](#the-games)** · **[Pictures](#pictures)**

**No game files are included.** You need your own copy of each game: its arcade ROM set (a CPS-2 game's with its key
file). Only the versions named below work for each game, and this project cannot help you get one.
[`dat/cps2recomp.dat`](dat/cps2recomp.dat) (also included in every release download) lists every set and the files each
game reads, with their sizes and checksums: use a ROM manager (**clrmamepro**, **ROMVault**) to check your sets or
rebuild them from what you have. See [MAME's guide to ROM sets](https://docs.mamedev.org/usingmame/aboutromsets.html)
for how split, merged and non-merged sets work and why files may be missing.

## The games

In alphabetical order, by the board each was made for: [CPS-1](#cps-1-games) and [CPS-2](#cps-2-games). Each game's page
has all it does, with pictures.

### CPS-1 games

| &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Title&nbsp;screen&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp; | Game | ROM set | Notes |
| :---: | --- | --- | --- |
| <a href="games/1941/README.md"><img src="docs/screenshots/1941/title.png" height="120" alt="The title screen: 1941: Counter Attack"></a> | [**1941: Counter Attack**](games/1941/README.md) (1990) | `1941u` (USA 900227) | Capcom's vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| <a href="games/dino/README.md"><img src="docs/screenshots/dino/title.png" width="160" alt="The title screen: Cadillacs and Dinosaurs"></a> | [**Cadillacs and Dinosaurs**](games/dino/README.md) (1993) | `dino` (World 930201), [`dinoj`](games/dinoj/README.md) (Japan 930201) | Beat-'em-up: three players, or four with the port's own in `dino`, a stage to start at, score attack |
| <a href="games/cworld2j/README.md"><img src="docs/screenshots/cworld2j/title.png" width="160" alt="The title screen: Capcom World 2"></a> | [**Capcom World 2**](games/cworld2j/README.md) (1992, early) | `cworld2j` (Japan 920611) | A quiz over three courses, in Japanese, for one or two players: any of sixteen stages to start at, stage viewer, score attack, cheats |
| <a href="games/captcomm/README.md"><img src="docs/screenshots/captcomm/title.png" width="160" alt="The title screen: Captain Commando"></a> | [**Captain Commando**](games/captcomm/README.md) (1991) | `captcomm` (World 911202) | Beat-'em-up: four players, widescreen, a stage to start at, score attack, stage viewer |
| <a href="games/cawing/README.md"><img src="docs/screenshots/cawing/title.png" width="160" alt="The title screen: Carrier Air Wing"></a> | [**Carrier Air Wing**](games/cawing/README.md) (1990, early) | `cawing` (World 901012) | Horizontal shoot-'em-up with a hangar of weapons between its missions: training mode, hit boxes, score attack, caravan, boss rush, model viewer |
| <a href="games/dynwar/README.md"><img src="docs/screenshots/dynwar/title.png" width="160" alt="The title screen: Dynasty Wars"></a> | [**Dynasty Wars**](games/dynwar/README.md) (1989, early) | `dynwar` (USA, B-Board 89624B-?) | Four heroes on horseback against an army, for one or two players: any stage to start at, hit boxes, stage viewer, model viewer, score attack |
| <a href="games/ffight/README.md"><img src="docs/screenshots/ffight/title.png" width="160" alt="The title screen: Final Fight"></a> | [**Final Fight**](games/ffight/README.md) (1989) | `ffight` (World, set 1) | Beat-'em-up: two players, a stage to start at, score attack, stage viewer |
| <a href="games/forgottn/README.md"><img src="docs/screenshots/forgottn/title.png" width="160" alt="The title screen: Forgotten Worlds"></a> | [**Forgotten Worlds**](games/forgottn/README.md) (1988, early) | `forgottn` (World), `forgottna` (World), `forgottnuaa` (USA) | Shoot-'em-up all around for two: nine stages, aim with a stick or buttons, training mode, boss rush, stage and model viewers, free play, cheats |
| <a href="games/ghouls/README.md"><img src="docs/screenshots/ghouls/title-screen.png" width="160" alt="The title screen: Ghouls'n Ghosts"></a> | [**Ghouls'n Ghosts**](games/ghouls/README.md) (1988) | `ghouls` (World), [`daimakair`](games/daimakair/README.md) (Japan, resale) | Platform game; classic CPS-1 with YM2151 and OKI sound |
| <a href="games/gulunpa/README.md"><img src="docs/screenshots/gulunpa/title.png" width="160" alt="The title screen: Gulun.Pa!"></a> | [**Gulun.Pa!**](games/gulunpa/README.md) (1993, early) | `gulunpa` (Japan 931220 L, prototype) | Critters to line up by fours with a ring that turns them, never sold: one player or two against each other or side by side, a start at any level, picture viewer, score attack, cheats |
| <a href="games/kod/README.md"><img src="docs/screenshots/kod/title.png" width="160" alt="The title screen: The King of Dragons"></a> | [**The King of Dragons**](games/kod/README.md) (1991, early) | `kod` (World 910805) | Fantasy beat-'em-up: three players, or four with the port's own, five characters who level up, a stage to start at, score attack, stage viewer |
| <a href="games/knights/README.md"><img src="docs/screenshots/knights/title.png" width="160" alt="The title screen: Knights of the Round"></a> | [**Knights of the Round**](games/knights/README.md) (1991, early) | `knights` (World 911127) | Beat-'em-up: three players, or four with the port's own, three knights who level up, a stage to start at, score attack, stage and model viewers |
| <a href="games/msword/README.md"><img src="docs/screenshots/msword/title.png" width="160" alt="The title screen: Magic Sword"></a> | [**Magic Sword**](games/msword/README.md) (1990, early) | `msword` (World 900725) | Platform action, two players together: a start at any of the fifty floors, floor and model viewers, hit boxes, score attack, free play, cheats |
| <a href="games/megaman/README.md"><img src="docs/screenshots/megaman/title.png" width="160" alt="The title screen: Mega Man: The Power Battle"></a> | [**Mega Man: The Power Battle**](games/megaman/README.md) (1995, early) | `megaman` (USA 951006), `megamana` (Asia), [`mmancp2u`](games/mmancp2u/README.md) (CPS-2, USA 951006) | Boss fights for two: three courses, a boss to start at, hit boxes, score attack, stage and model viewers, free play, cheats |
| <a href="games/mtwins/README.md"><img src="docs/screenshots/mtwins/title.png" width="160" alt="The title screen: Mega Twins"></a> | [**Mega Twins**](games/mtwins/README.md) (1990, early) | `mtwins` (World 900619) | A platform game for one or two players: any round to start at, hit boxes, stage viewer, model viewer, score attack |
| <a href="games/mercs/README.md"><img src="docs/screenshots/mercs/title.png" height="120" alt="The title screen: Mercs"></a> | [**Mercs**](games/mercs/README.md) (1990) | `mercs` (World 900302), `mercsur1` (USA 900302), `mercsj` (Japan 900302) | Run-and-gun on an upright screen: three players, or four with the port's own, a mission to start at, score attack, stage and model viewers, free play, cheats |
| <a href="games/mbombrd/README.md"><img src="docs/screenshots/mbombrd/title.png" width="160" alt="The title screen: Muscle Bomber Duo"></a> | [**Muscle Bomber Duo**](games/mbombrd/README.md) (1993, early) | `mbombrd` (World 931206) | Wrestling, two against two: up to four players, widescreen, free play, cheats |
| <a href="games/nemo/README.md"><img src="docs/screenshots/nemo/title.png" width="160" alt="The title screen: Nemo"></a> | [**Nemo**](games/nemo/README.md) (1990, early) | `nemo` (World 901130) | A boy and his dreams, for one or two players: any stage to start at, hit boxes, stage viewer, model viewer, score attack |
| <a href="games/pang3/README.md"><img src="docs/screenshots/pang3/title.png" width="160" alt="The title screen: Pang! 3"></a> | [**Pang! 3**](games/pang3/README.md) (1995, early) | `pang3` (Europe 950601) | Mitchell's balloons to split in front of the world's masterpieces, for one or two players: a start at any of the fifty stages, stage and model viewers, hit boxes, cheats |
| <a href="games/pnickies/README.md"><img src="docs/screenshots/pnickies/title.png" width="160" alt="The title screen: Pnickies"></a> | [**Pnickies**](games/pnickies/README.md) (1994, early) | `pnickj` (Japan 940608) | Jelly to join and burst by its stars, for one player or two against each other or side by side: words in English, a start at any level, picture and model viewers, cheats |
| <a href="games/punisher/README.md"><img src="docs/screenshots/punisher/title.png" width="160" alt="The title screen: The Punisher"></a> | [**The Punisher**](games/punisher/README.md) (1993) | `punisheru` (USA 930422), [`punisherj`](games/punisherj/README.md) (Japan 930422) | Beat-'em-up: two players, a stage to start at, score attack |
| <a href="games/qad/README.md"><img src="docs/screenshots/qad/title.png" width="160" alt="The title screen: Quiz & Dragons"></a> | [**Quiz & Dragons**](games/qad/README.md) (1992, early) | `qad` (USA 920701) | A quiz over nine boards, for one or two players: any stage to start at, questions about one category, board viewer, model viewer, score attack |
| <a href="games/slammast/README.md"><img src="docs/screenshots/slammast/title.png" width="160" alt="The title screen: Saturday Night Slam Masters"></a> | [**Saturday Night Slam Masters**](games/slammast/README.md) (1993, early) | `slammastu` (USA 930713) | Wrestling: up to four players, free play, cheats |
| <a href="games/sf2ce/README.md"><img src="docs/screenshots/sf2ce/title.png" width="160" alt="The title screen: Street Fighter II: Champion Edition"></a> | [**Street Fighter II: Champion Edition**](games/sf2ce/README.md) (1992) | `sf2ce` (World 920513) | The bosses playable, mirror matches; on the classic CPS-1 |
| <a href="games/sf2cej/README.md"><img src="docs/screenshots/sf2cej/title.png" width="160" alt="The title screen: Street Fighter II: Champion Edition (Japan)"></a> | [**Street Fighter II: Champion Edition (Japan)**](games/sf2cej/README.md) (1992) | `sf2cejb` (Japan 920513), [`sf2cejc`](games/sf2cejc/README.md) (Japan 920803) | The Japanese board's own program: Japanese names and quotes, versus on 1 credit |
| <a href="games/sf2hf/README.md"><img src="docs/screenshots/sf2hf/title.png" width="160" alt="The title screen: Street Fighter II: Hyper Fighting"></a> | [**Street Fighter II: Hyper Fighting**](games/sf2hf/README.md) (1992) | `sf2hf` (World 921209) | Faster, new moves and colours; on the classic CPS-1 |
| <a href="games/sf2hf_csl/README.md"><img src="docs/screenshots/sf2hf_csl/title.png" width="160" alt="The title screen: Street Fighter II: Hyper Fighting CSL Edition"></a> | [**Street Fighter II: Hyper Fighting CSL Edition**](games/sf2hf_csl/README.md) (CPS-1 mod) | `sf2hf_csl` (Corner Store Legends Edition) | Hyper Fighting mod: ~20 colours per fighter, 2P stage select, stun/reversal callouts, cleaned-up stages |
| <a href="games/sf2hf_cslr/README.md"><img src="docs/screenshots/sf2hf_cslr/title.png" width="160" alt="The title screen: Street Fighter II: Hyper Fighting CSL Remix Edition"></a> | [**Street Fighter II: Hyper Fighting CSL Remix Edition**](games/sf2hf_cslr/README.md) (CPS-1 mod) | `sf2hf_cslr` (CSL Remix Edition) | Hyper Fighting balance mod, the first CSL mod: more even characters, Super Turbo dizzy, the CSL extras |
| <a href="games/sf2/README.md"><img src="docs/screenshots/sf2/title.png" width="160" alt="The title screen: Street Fighter II: The World Warrior"></a> | [**Street Fighter II: The World Warrior**](games/sf2/README.md) (1991) | `sf2` (World 910522) | The first, eight characters to choose; on the classic CPS-1 |
| <a href="games/strider/README.md"><img src="docs/screenshots/strider/title.png" width="160" alt="The title screen: Strider"></a> | [**Strider**](games/strider/README.md) (1989, early) | `strider` (USA, B-Board 89624B-2) | Platform action: a start at any of 35 places in the five stages, stage and model viewers, hit boxes, score attack, free play, cheats |
| <a href="games/3wonders/README.md"><img src="docs/screenshots/3wonders/title.png" width="160" alt="The title screen: Three Wonders"></a> | [**Three Wonders**](games/3wonders/README.md) (1991, early) | `3wonders` (World 910520) | Three games on one board for one or two players, Midnight Wanderers, Chariot and Don't Pull: a start at any stage of each, stage and model viewers, hit boxes, cheats |
| <a href="games/unsquad/README.md"><img src="docs/screenshots/unsquad/title.png" width="160" alt="The title screen: U.N. Squadron"></a> | [**U.N. Squadron**](games/unsquad/README.md) (1989, early) | `unsquad` (USA) | Horizontal shoot-'em-up, two players together: training mode, hit boxes, a start at any mission, score attack, caravan, boss rush, stage and model viewers, cheats |
| <a href="games/ffightsf2/README.md"><img src="docs/screenshots/ffight/title.png" width="160" alt="The title screen: Final Fight's, which Ultra Final Fighter shows too"></a> | [**Ultra Final Fighter**](games/ffightsf2/README.md) (CPS-1 mod) | `ffightsf2`, made from your `ffight` and `usf2u` by the [Super Final Fighter](https://github.com/TimeLincoln/super-final-fighter) ROM builder | Final Fight with the cast of Ultra Street Fighter II's backport: their moves, supers and endings, a block, a character select. Two more versions, from your `ssf2t` or `ssf2`: **Super Final Fighter Turbo** (`ffightst`) and **Super Final Fighter** (`ffights2`) |
| <a href="games/varth/README.md"><img src="docs/screenshots/varth/title.png" height="120" alt="The title screen: Varth"></a> | [**Varth**](games/varth/README.md) (1992, early) | `varth` (World 920714) | Vertical shoot-'em-up, two planes together with their pods: training mode, hit boxes, a start at any of thirty areas, score attack, caravan, boss rush, stage and model viewers, cheats |
| <a href="games/wof/README.md"><img src="docs/screenshots/wof/title.png" width="160" alt="The title screen: Warriors of Fate"></a> | [**Warriors of Fate**](games/wof/README.md) (1992) | `wof` (World 921031) | Beat-'em-up: three players, or four with the port's own, widescreen, a round to start at, score attack, stage viewer |
| <a href="games/willow/README.md"><img src="docs/screenshots/willow/title.png" width="160" alt="The title screen: Willow"></a> | [**Willow**](games/willow/README.md) (1989, early) | `willow` (World) | Willow's magic and Madmartigan's sword against Bavmorda, for one player or two in turn: any stage to start at, hit boxes, stage viewer, model viewer, score attack |

### CPS-2 games

| &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Title&nbsp;screen&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp; | Game | ROM set | Notes |
| :---: | --- | --- | --- |
| <a href="games/1944/README.md"><img src="docs/screenshots/1944/title-screen.png" width="160" alt="The title screen: 1944: The Loop Master"></a> | [**1944: The Loop Master**](games/1944/README.md) (2000) | `1944u` (USA 000620) | Raizing's vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush, all sixteen stages |
| <a href="games/x19xx/README.md"><img src="docs/screenshots/x19xx/title-screen.png" height="120" alt="The title screen: 19XX: The War Against Destiny"></a> | [**19XX: The War Against Destiny**](games/x19xx/README.md) (1995) | `19xxu` (USA 951207) | Vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| <a href="games/avsp/README.md"><img src="docs/screenshots/avsp/title.png" width="160" alt="The title screen: Alien vs. Predator"></a> | [**Alien vs. Predator**](games/avsp/README.md) (1994) | `avspu` (USA 940520) | Beat-'em-up: three players, or four with the port's own, a stage to start at, score attack |
| <a href="games/armwar/README.md"><img src="docs/screenshots/armwar/title.png" width="160" height="120" alt="The title screen: Armored Warriors"></a> | [**Armored Warriors**](games/armwar/README.md) (1994) | `armwar` (Europe 941024) | Mech beat-'em-up: three players, or four with the port's own, a stage to start at, score attack, stage and model viewers, free play, cheats |
| <a href="games/batcir/README.md"><img src="docs/screenshots/batcir/title.png" width="160" alt="The title screen: Battle Circuit"></a> | [**Battle Circuit**](games/batcir/README.md) (1997, early) | `batcir` (Europe 970319) | Beat-'em-up: four players, five bounty hunters and the shop's upgrades, score attack, free play, cheats |
| <a href="games/csclub/README.md"><img src="docs/screenshots/csclub/title-all.png" width="160" alt="The title screen: Capcom Sports Club"></a> | [**Capcom Sports Club**](games/csclub/README.md) (1997) | `csclub` (Europe 971017) | Soccer, basketball and tennis, or one alone (Kick Stars, Smash Stars, Dunk Stars); soccer co-op and golden goal, extra and secret teams; widescreen, cheats |
| <a href="games/cybotsj/README.md"><img src="docs/screenshots/cybotsj/title.png" width="160" alt="The title screen: Cyberbots (Japan)"></a> | [**Cyberbots (Japan)**](games/cybotsj/README.md) (1995) | `cybotsj` (Japan 950420) | Cyberbots' Japanese version; its story in English with the [English Restoration](games/cybotsj/README.md#in-english) patch, and the [EX](games/cybotsj/README.md#cyberbots-ex) patch: four more pilots, a console mode |
| <a href="games/cybots/README.md"><img src="docs/screenshots/cybots/title.png" width="160" alt="The title screen: Cyberbots: Fullmetal Madness"></a> | [**Cyberbots: Fullmetal Madness**](games/cybots/README.md) (1995) | `cybots` (Europe 950424) | Giant robots on four buttons; Super-8, Gaits, Warlock and Killer Bee at a switch |
| <a href="games/dstlk/README.md"><img src="docs/screenshots/dstlk/title.png" width="160" alt="The title screen: Darkstalkers: The Night Warriors"></a> | [**Darkstalkers: The Night Warriors**](games/dstlk/README.md) (1994) | `dstlk` (Europe 940705) | Huitzil and Pyron at a switch |
| <a href="games/dimahoo/README.md"><img src="docs/screenshots/dimahoo/title.png" height="120" alt="The title screen: Dimahoo"></a> | [**Dimahoo**](games/dimahoo/README.md) (2000) | `dimahoou` (USA 000121) | Raizing's vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| <a href="games/ddsom/README.md"><img src="docs/screenshots/ddsom/title.png" width="160" alt="The title screen: Dungeons & Dragons: Shadow over Mystara"></a> | [**Dungeons & Dragons: Shadow over Mystara**](games/ddsom/README.md) (1996, early) | `ddsomu` (USA 960619) | Fantasy beat-'em-up: four players with four buttons each, six characters who level up and cast spells, score attack, free play, cheats |
| <a href="games/ddtod/README.md"><img src="docs/screenshots/ddtod/title.png" width="160" alt="The title screen: Dungeons & Dragons: Tower of Doom"></a> | [**Dungeons & Dragons: Tower of Doom**](games/ddtod/README.md) (1993, early) | `ddtod` (Europe 940412) | Fantasy beat-'em-up: four players with four buttons each, four characters who level up, the shops and the map's choices, five languages, score attack, free play, cheats |
| <a href="games/ecofghtr/README.md"><img src="docs/screenshots/ecofghtr/title.png" width="160" alt="The title screen: Eco Fighters"></a> | [**Eco Fighters**](games/ecofghtr/README.md) (1994, early) | `ecofghtru` (USA 940215) | Capcom's horizontal shoot-'em-up with a weapon on a turning arm: two players, training mode, hit boxes, score attack, caravan, boss rush, stage viewer |
| <a href="games/ffightae/README.md"><img src="docs/screenshots/ffightae/title.png" width="160" alt="The title screen: Final Fight Anniversary Edition"></a> | [**Final Fight Anniversary Edition**](games/ffightae/README.md) (2022, by [Arcade Atavism](https://www.patreon.com/arcade_atavism)) | `ffightae_cps2`, made from your `ffight` and `sfa3` by [its installer](https://github.com/originalgrego/FinalFightAE-CPS2-Installer) | Arcade Atavism's CPS-2 remake of Final Fight: three players, QSound, a stage to start at, score attack, stage viewer |
| <a href="games/gigawing/README.md"><img src="docs/screenshots/gigawing/title.png" width="160" alt="The title screen: Giga Wing"></a> | [**Giga Wing**](games/gigawing/README.md) (1999) | `gigawing` (USA 990222) | Shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| <a href="games/hsf2/README.md"><img src="docs/screenshots/hsf2/title.png" width="160" alt="The title screen: Hyper Street Fighter II"></a> | [**Hyper Street Fighter II**](games/hsf2/README.md) (2004) | `hsf2` (USA 040202) | Every character in each game of the series' version, against each other; Akuma without a code |
| <a href="games/mmatrix/README.md"><img src="docs/screenshots/mmatrix/title.png" width="160" alt="The title screen: Mars Matrix"></a> | [**Mars Matrix**](games/mmatrix/README.md) (2000) | `mmatrix` (USA 000412) | Takumi's vertical shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| <a href="games/msh/README.md"><img src="docs/screenshots/msh/title.png" width="160" alt="The title screen: Marvel Super Heroes"></a> | [**Marvel Super Heroes**](games/msh/README.md) (1995) | `msh` (Europe 951024) | Dr. Doom and Thanos without codes |
| <a href="games/mshj/README.md"><img src="docs/screenshots/mshj/title.png" width="160" alt="The title screen: Marvel Super Heroes (Japan)"></a> | [**Marvel Super Heroes (Japan)**](games/mshj/README.md) (1995) | `mshj` (Japan 951117) | The last release, and the [EX](games/mshj/README.md#marvel-super-heroes-ex) patch: Anita to play, a console mode, four colours a fighter |
| <a href="games/mshvsf/README.md"><img src="docs/screenshots/mshvsf/title.png" width="160" alt="The title screen: Marvel Super Heroes vs. Street Fighter"></a> | [**Marvel Super Heroes vs. Street Fighter**](games/mshvsf/README.md) (1997) | `mshvsf` (Europe 970625) | Tag-team co-op, and 2 vs 2 for four players |
| <a href="games/mshvsfj/README.md"><img src="docs/screenshots/mshvsfj/title.png" width="160" alt="The title screen: Marvel Super Heroes vs. Street Fighter (Japan)"></a> | [**Marvel Super Heroes vs. Street Fighter (Japan)**](games/mshvsfj/README.md) (1997) | `mshvsfj` (Japan 970707) | Norimaro, and the [EX](games/mshvsfj/README.md#marvel-super-heroes-vs-street-fighter-ex) patch: Cyber-Akuma and Apocalypse to play, a console mode, four colours a fighter |
| <a href="games/mvsc/README.md"><img src="docs/screenshots/mvsc/title.png" width="160" alt="The title screen: Marvel vs. Capcom"></a> | [**Marvel vs. Capcom**](games/mvsc/README.md) (1998) | `mvsc` (Europe 980123) | Tag-team co-op, and 2 vs 2 for four players |
| <a href="games/megaman2/README.md"><img src="docs/screenshots/megaman2/title.png" width="160" alt="The title screen: Mega Man 2: The Power Fighters"></a> | [**Mega Man 2: The Power Fighters**](games/megaman2/README.md) (1996, early) | `megaman2` (USA 960708), `megaman2a` (Asia), `rockman2j` (Japan) | Boss fights for two: three stories, a boss to start at, hit boxes, score attack, stage and model viewers, free play, cheats |
| <a href="games/mpang/README.md"><img src="docs/screenshots/mpang/title.png" width="160" alt="The title screen: Mighty! Pang"></a> | [**Mighty! Pang**](games/mpang/README.md) (2000, early) | `mpang` (Europe 001010) | Mitchell's ball splitting, one or two hunters, in all three of its modes: a start at any stage of the Tour, hit boxes, score attack, stage and model viewers, cheats |
| <a href="games/nwarr/README.md"><img src="docs/screenshots/nwarr/title.png" width="160" alt="The title screen: Night Warriors: Darkstalkers' Revenge"></a> | [**Night Warriors: Darkstalkers' Revenge**](games/nwarr/README.md) (1995) | `nwarr` (Europe 950316) | Huitzil and Pyron at a switch |
| <a href="games/progear/README.md"><img src="docs/screenshots/progear/title.png" width="160" alt="The title screen: Progear"></a> | [**Progear**](games/progear/README.md) (2001) | `progearu` (USA 010117) | Cave's horizontal shoot-'em-up: training mode, true hit boxes, score attack, caravan, boss rush |
| <a href="games/progearj/README.md"><img src="docs/screenshots/progearj/title.png" width="160" alt="The title screen: Progear (Japan)"></a> | [**Progear (Japan)**](games/progearj/README.md) (2001) | `progearj` (Japan 010117) | *Progear no Arashi*: the Japanese board's own program, with everything Progear has |
| <a href="games/pzloop2/README.md"><img src="docs/screenshots/pzloop2/title.png" width="160" alt="The title screen: Puzz Loop 2"></a> | [**Puzz Loop 2**](games/pzloop2/README.md) (2001, early) | `pzloop2` (Europe 010302) | Mitchell's marble shooter, for one or two, in all four of its modes: a start at any stage of its map, score attack, stage and model viewers, cheats |
| <a href="games/qndream/README.md"><img src="docs/screenshots/qndream/title.png" width="160" alt="The title screen: Quiz Nanairo Dreams"></a> | [**Quiz Nanairo Dreams**](games/qndream/README.md) (1996, early) | `qndream` (Japan 960826) | A quiz and half a year in a small town, in Japanese, for one or two players: any month to start in, board viewer, score attack, cheats |
| <a href="games/ringdest/README.md"><img src="docs/screenshots/ringdest/title.png" width="160" alt="The title screen: Ring of Destruction"></a> | [**Ring of Destruction**](games/ringdest/README.md) (1994, early) | `ringdest` (Europe 940902) | Fighting: free play, cheats |
| <a href="games/sfa/README.md"><img src="docs/screenshots/sfa/title.png" width="160" alt="The title screen: Street Fighter Alpha"></a> | [**Street Fighter Alpha**](games/sfa/README.md) (1995) | `sfa` (Europe 950727) | [Alpha EX](games/sfa/README.md#street-fighter-alpha-ex) too, with its console mode and Akuma, Dan and M. Bison to choose |
| <a href="games/sfa2/README.md"><img src="docs/screenshots/sfa2/title.png" width="160" alt="The title screen: Street Fighter Alpha 2"></a> | [**Street Fighter Alpha 2**](games/sfa2/README.md) (1996) | `sfa2u` (USA 960430) | Team battle and Marvel-style tag (2 vs 2 for four players) |
| <a href="games/sfa3/README.md"><img src="docs/screenshots/sfa3/title.png" width="160" alt="The title screen: Street Fighter Alpha 3"></a> | [**Street Fighter Alpha 3**](games/sfa3/README.md) (1998) | `sfa3u` (USA 980904), [`sfz3jr1`](games/sfz3jr1/README.md) (Japan 980727) | Team battle and tag; Balrog, Juni and Juli without codes; [Alpha 3 MAX](games/sfa3/README.md#street-fighter-alpha-3-max)'s ten more fighters, and Upper's six |
| <a href="games/sfz2j/README.md"><img src="docs/screenshots/sfz2j/title.png" width="160" alt="The title screen: Street Fighter Zero 2"></a> | [**Street Fighter Zero 2**](games/sfz2j/README.md) (1996) | `sfz2j` (Japan 960430) | Alpha 2's Japanese version; in English too, with Evil Ryu, with the [English Restoration](games/sfz2j/README.md#in-english) patch |
| <a href="games/sfz2al/README.md"><img src="docs/screenshots/sfz2al/title.png" width="160" alt="The title screen: Street Fighter Zero 2 Alpha"></a> | [**Street Fighter Zero 2 Alpha**](games/sfz2al/README.md) (1996) | `sfz2al` (Asia 960826), [`sfz2alj`](games/sfz2alj/README.md) (Japan 960805) | Alpha 2's later revision, with the EX characters; the Japanese script in English too, with the [English Restoration](games/sfz2al/README.md#in-english) patch; and [Alpha 2 Gold](games/sfz2al/README.md#street-fighter-alpha-2-gold) and [Alpha 2 EX](games/sfz2al/README.md#street-fighter-alpha-2-ex), with Cammy |
| <a href="games/pocket_fighter/README.md"><img src="docs/screenshots/pocket_fighter/title.png" width="160" alt="The title screen: Super Gem Fighter Mini Mix"></a> | [**Super Gem Fighter Mini Mix**](games/pocket_fighter/README.md) (1997) | `sgemf` (USA 970904) | |
| <a href="games/puzzle_fighter/README.md"><img src="docs/screenshots/puzzle_fighter/title.png" width="160" alt="The title screen: Super Puzzle Fighter II Turbo"></a> | [**Super Puzzle Fighter II Turbo**](games/puzzle_fighter/README.md) (1996) | `spf2t` (Europe 960529), [`spf2tu`](games/spf2tu/README.md) (USA 960620) | A puzzle training mode and CPU battle, and the [X'](games/puzzle_fighter/README.md#x-x-prime) patch: the X' balance of HD Remix |
| <a href="games/ssf2/README.md"><img src="docs/screenshots/ssf2/title.png" width="160" alt="The title screen: Super Street Fighter II"></a> | [**Super Street Fighter II**](games/ssf2/README.md) (1993) | `ssf2` (World 931005) | The New Challengers: the first on the CPS-2, with bonus stages |
| <a href="games/ssf2t/README.md"><img src="docs/screenshots/ssf2t/title.png" width="160" alt="The title screen: Super Street Fighter II Turbo"></a> | [**Super Street Fighter II Turbo**](games/ssf2t/README.md) (1994) | `ssf2xjr1` (Japan 940223), [`ssf2tur1`](games/ssf2tur1/README.md) (USA 940223) | The tournament revision; Akuma and the old characters without codes; and [Super Street Fighter II EX](games/ssf2t/README.md#super-street-fighter-ii-ex), with the bonus stages, and [Ultra Street Fighter II](games/ssf2t/README.md#ultra-street-fighter-ii), with Evil Ryu and Violent Ken |
| <a href="games/vhunt2/README.md"><img src="docs/screenshots/vhunt2/title.png" width="160" alt="The title screen: Vampire Hunter 2"></a> | [**Vampire Hunter 2**](games/vhunt2/README.md) (1997) | `vhunt2` (Japan 970929) | Night Warriors' cast on Vampire Savior's engine; in English too, with the [English Translation](games/vhunt2/README.md#in-english) patch, and with Jedah, Lilith, Q-Bee, B.B. Hood and Dee in [Night Warriors 2 Arrange](games/vhunt2/README.md#night-warriors-2-arrange) |
| <a href="games/vhuntj/README.md"><img src="docs/screenshots/vhuntj/title.png" width="160" alt="The title screen: Vampire Hunter: Darkstalkers' Revenge"></a> | [**Vampire Hunter: Darkstalkers' Revenge**](games/vhuntj/README.md) (1995) | `vhuntj` (Japan 950316) | Night Warriors' Japanese version; in English too, with the [English Restoration](games/vhuntj/README.md#in-english) patch, and the [EX](games/vhuntj/README.md#night-warriors-ex) patch |
| <a href="games/vampire_savior/README.md"><img src="docs/screenshots/vampire_savior/title.png" width="160" alt="The title screen: Vampire Savior"></a> | [**Vampire Savior**](games/vampire_savior/README.md) (1997) | `vsavj` (Japan 970519), [`vsavu`](games/vsavu/README.md) (USA 970519) | Tag team battle; in English too, with the [English Restoration](games/vampire_savior/README.md#in-english) patch, and with Donovan, Huitzil, Pyron and Dee in [Vampire Savior Arrange](games/vampire_savior/README.md#vampire-savior-arrange) |
| <a href="games/vsav2/README.md"><img src="docs/screenshots/vsav2/title.png" width="160" alt="The title screen: Vampire Savior 2"></a> | [**Vampire Savior 2**](games/vsav2/README.md) (1997) | `vsav2` (Japan 970913) | Donovan, Phobos and Pyron back; in English too, with the [English Translation](games/vsav2/README.md#in-english) patch, and with Gallon, Aulbath, Sasquatch and Dee in [Vampire Savior 2 Arrange](games/vsav2/README.md#vampire-savior-2-arrange); all five Darkstalkers games in one in [Darkstalkers Chronicle EX](games/vsav2/README.md#darkstalkers-chronicle-ex) |
| <a href="games/vsav_definitive/README.md"><img src="docs/screenshots/vampire_savior/title.png" width="160" alt="The title screen: Vampire Savior's, which Definitive is made from"></a> | [**Vampire Savior Definitive**](games/vsav_definitive/README.md) (beta) | `vsavj` and `vsav2` (and `dstlk`, `nwarr`, `sfa`, `sfa2u`, `sfa3u`, `ssf2xjr1`, `msh`, `xmvsf`, `mshvsf`, `mvsc`, `xmcota`, `sgemf`, `cybots`, `sf2`, `sf2ce`, `sf2hf` for their stages) | Vampire Savior with all eighteen characters, and other games' stages |
| <a href="games/vampj/README.md"><img src="docs/screenshots/vampj/title.png" width="160" alt="The title screen: Vampire: The Night Warriors"></a> | [**Vampire: The Night Warriors**](games/vampj/README.md) (1994) | `vampj` (Japan 940705) | Darkstalkers' Japanese version; in English too, with the [English Restoration](games/vampj/README.md#in-english) patch, and the [EX](games/vampj/README.md#darkstalkers-ex) patch: Huitzil and Pyron to play, a console mode |
| <a href="games/xmvsf/README.md"><img src="docs/screenshots/xmvsf/title.png" width="160" alt="The title screen: X-Men vs. Street Fighter"></a> | [**X-Men vs. Street Fighter**](games/xmvsf/README.md) (1996) | `xmvsf` (Europe 961004), [`xmvsfjr3`](games/xmvsfjr3/README.md) (Japan 960910) | Tag-team co-op, and 2 vs 2 for four players |
| <a href="games/xmvsfj/README.md"><img src="docs/screenshots/xmvsfj/title.png" width="160" alt="The title screen: X-Men vs. Street Fighter (Japan)"></a> | [**X-Men vs. Street Fighter (Japan)**](games/xmvsfj/README.md) (1996) | `xmvsfj` (Japan 970113) | The last release, and the [EX](games/xmvsfj/README.md#x-men-vs-street-fighter-ex) patch: Apocalypse to play, a console mode, four colours a fighter |
| <a href="games/xmcota/README.md"><img src="docs/screenshots/xmcota/title.png" width="160" alt="The title screen: X-Men: Children of the Atom"></a> | [**X-Men: Children of the Atom**](games/xmcota/README.md) (1994) | `xmcota` (Euro 950331) | Juggernaut, Magneto and Akuma without codes |
| <a href="games/xmcotaj/README.md"><img src="docs/screenshots/xmcotaj/title.png" width="160" alt="The title screen: X-Men: Children of the Atom (Japan)"></a> | [**X-Men: Children of the Atom (Japan)**](games/xmcotaj/README.md) (1994) | `xmcotaj` (Japan 950105) | The release before it, and the [English Restoration](games/xmcotaj/README.md#x-men-children-of-the-atom-in-english) |

## Pictures

![The model viewer: Psylocke at 1.5x, going through her animations](docs/screenshots/msh/model-viewer-psylocke.gif)

![The colour editor: Rogue's green suit turned purple and her yellows pink, colour by colour](docs/screenshots/xmvsf/colour-editor-rogue.gif)

![Training mode in Street Fighter Alpha 2, in widescreen: hit boxes, input displays, the damage readout and the frame meter](docs/screenshots/sfa2/training.gif)

![Custom colours: Morrigan in nine colourings made in the colour editor](docs/screenshots/vampire_savior/morrigan-colours-1.png)

| | | |
| --- | --- | --- |
| [![Street Fighter Alpha 2: training mode](docs/screenshots/sfa2/training.png)](games/sfa2/README.md) | [![Vampire Savior: training mode](docs/screenshots/vampire_savior/training.png)](games/vampire_savior/README.md) | [![Cadillacs and Dinosaurs: three players](docs/screenshots/dino/three-players.png)](games/dino/README.md) |

## Four players in the three-player games

[Alien vs. Predator](games/avsp/README.md#four-players), [Armored Warriors](games/armwar/README.md#four-players),
[Cadillacs and Dinosaurs](games/dino/README.md#four-players) (`dino`), [Warriors of
Fate](games/wof/README.md#four-players) and [The King of Dragons](games/kod/README.md#four-players) were made for three
players; the port adds a fourth. Choose "Four, one chute" or "Four, a chute each" in the Board page's **Players**
setting: the fourth has its own panel and "4P" cursor, credits and place in the high scores, and the enemies come as for
three.

## Training mode

Every fighting game has a full training mode, from the in-game menu (not yet the two classic Street Fighter II games):

- **Hit boxes** (and throw boxes in Alpha 2 and 3), **frame data** and a **frame meter**, an **input display**, and a
  combo and damage readout (and stun, in the Street Fighter games and Pocket Fighter).
- **A dummy** that stands, crouches or jumps, guards (high, low or after the first hit), techs, gets up quickly,
  reverses, and **records and replays** what you show it, from the menu or with Coin (twice to record, once to replay)
  (each game's page says what its dummy can do).
- Health and meter refilled, a stage of your choice, and **start over** from the round's beginning with one button.

**[More about training mode →](docs/TRAINING.md)**

## Match replays

Every match you play in a fighting game, offline or online, is kept (the in-game menu's **Replays** tab lists them) to
watch again with training mode's hit boxes, input display and frame data on, from a bar of controls on the screen:
stop, a frame on or back, rewind, fast forward, slow motion, the round before or after, and a loop over one moment.
The mouse works it too: click the buttons, or drag along the timeline.
**Take over either player** from any frame and play on against what the other did, and reset to that point as
often as you like.
An online first-to set is kept whole, as one replay, with the set's score along the top as it stood at each moment.
The launcher's **Tools** tab lists them too: **Export** makes one into an MP4 video of the game alone, with none of the
replay's controls or readouts in it.

## Online play

Two players on two machines, or four on up to four in the tag-team games, with **rollback** netcode. Any mix of macOS,
Linux, the Steam Deck and Windows can play each other.

- **Host** a match from the launcher, or from the game you're playing (its menu's **Online** tab: you play on until
  someone joins), and give the other player its **code**: they type it on the launcher's **Online** page. If you've
  set your name, the match is also listed in the **lobby**, where anyone can pick it from **Online matches**. Nothing
  needs setting up on either router.
- **On the same network** (LAN), no internet needed: a match hosted there shows under **On this network** on the other
  machines' Online page, to join with one press. The join box takes the host's address too, which its game
  shows with **Show IP addresses** on (off unless you turn it on, for those who stream).
- The **waiting room** lists the players whose Online page is open: **Invite** one to a match in any game, and they
  **Accept** from their launcher.
- Both players need the same version of CPS-2 Recomp (the launcher shows yours at the top); a match on another
  version is greyed in the list. Your ROM sets may be different regions of the game: the match is the host's region
  (best effort: the same set is surest).
- Each player presses Start to come in, as at the arcade. The match uses the host's board settings (difficulty,
  timer, rounds); cheats are off.
- **Four players**: in the tag-team games, with Tag team at 2 vs 2 on the host, a match is four people, each on their
  own machine or two at a machine (**People at this machine** on the Online page), all joining with the one code. The
  games with three or four players play online with all of them too (**Players in the match**, on the host's Online
  page) ([more](docs/ONLINE.md)).
- **Ball battle and tag team online**: in two-person matches, the host starts either from its page in the in-game menu
  (Esc), at once for both, with the host's options. The other player changes their own fighter from their menu (the
  game pauses for both meanwhile), and the mode starts again with it.
- **Training together online**: in every fighting game the host can start a **training session** for both players
  (Esc, **Training mode**, **Start**): no clock, no knock-outs, and the host drives it, its Training mode options (refills,
  hit boxes, frame data, the input display...) the same on both screens. Either player can start the round over for both.
- **Your own input delay and run-ahead**: each player chooses their own, as on Fightcade (the launcher's Online page,
  or the game's menu); the match is the same for everyone. The **input lag readout** (Display tab) shows what a
  press takes to show, online too.
- **On screen:** the players' **names** and the **score** at the top, the **win streak** of a player who keeps winning,
  and, if you like, the **ping**, on one line along the top as on Fightcade. Detailed **network stats** add jitter, rollbacks and
  each player's delay and run-ahead.
- **FT3 / FT5 / FT10:** in every fighting game, the host chooses **Set format** under Host on the **Online** page.
  Everyone sees the score, and the first side to reach the target wins the set; after the machines agree on the
  result it is shown for ten seconds, counted down on the screen (time to say good games in the chat), and they
  return to the launcher. Casual keeps the score with no end.
- **Watch** a match: a host who allows spectators has **Watch** on its lobby entry once the match is under way. Up to
  eight viewers follow it, a moment behind, without touching it.
- **Chat** with the other players during a match: press T (or a gamepad's right stick, or the touch screen's Chat) and
  type, on a keyboard or your system's on-screen keyboard. It goes between the playing machines.
- A dropped connection waits for the other player to come back with the same code.

**[More about online play →](docs/ONLINE.md)**: the lobby, the waiting room, joining by address, and how rollback works.

## Everything else

- **A PC that only plays**: the launcher can open with the computer, full screen, straight into a game, and restart or
  shut the computer down from the game's menu, so a stick is all it needs (the launcher's Start up card).
  Each game also starts by itself from a command or a frontend ([more](docs/CABINET.md)).
- **Widescreen** in the fighting games, Warriors of Fate, Captain Commando and Muscle Bomber Duo: 16:9, with more of
  the stage on each side ([more](docs/PICTURE.md#widescreen)).
- **Other games' stages**: Vampire Savior Definitive, the other Vampire Savior games, the Alpha games and the Street
  Fighter II games can fight on every other fighting game's stages in the collection, as those games show them, their
  music too, the classic CPS-1 Street Fighter IIs' among them. Each needs that game's ROM set.
  With **Opponent's stages** each match is on one of the opponent's own stages from all those games, in turn: Ryu in
  Alpha 3 fights you on his Alpha 3, Alpha 2, Alpha, Street Fighter II and Gem Fighter stages
  ([more](docs/MODES.md#the-stage)).
  <img width="6144" height="4064" alt="vsav-all-stages" src="https://github.com/user-attachments/assets/71327539-0b51-499f-af01-8c0c55448471" />

- **Stage select**: the in-game menu's **Stage** tab puts the fights on the stage you choose, the game's own or
  another game's, whatever is played: arcade, versus, training, survival, the team and endless battles, and online
  (the host's choice) ([more](docs/MODES.md#the-stage)).
- **Alternative modes** in the fighting games: survival, ring out, an endless battle the game plays itself, and in
  most a tag team battle; plus a stage viewer and a model viewer that saves a character's animations as PNG frames, sheets and looping GIFs ([more](docs/MODES.md#model-viewer)).
- **Scene and stage export**: any moment of any game saved as its layers, each a see-through PNG (the scroll screens,
  the objects, and each sprite by itself), for a frame or a few seconds of them; and in the fighting games' stage viewer, a whole stage from end to
  end, each layer in full with its parallax pace ([more](docs/FEATURES.md#scene-export)).
- **Video recording**: what you play and hear saved as an MP4 that plays anywhere, the pixels sharp at 3 times the
  board's size or more, the custom soundtrack too (Alt+F12, or the menu's **Capture** tab); and **instant replay**, the
  last 30 seconds saved after they happen (Alt+Shift+F12) ([more](docs/FEATURES.md#video-recording)).
- **Speedrun timer**: a stopwatch over the picture in every game, in real time or in the game's own frames, started
  and stopped with F4 and set back with Shift+F4, and in the videos you record ([more](docs/FEATURES.md#speedrun-timer)).
- **Ball battle**, a ball game in the Vampire Savior games, the Street Fighter Alphas, the Street Fighter IIs and Marvel vs. Capcom: each fighter on a half of the stage, hitting a big ball past the other with
  their attacks, first to 3, 5 or 10 ([more](docs/COURT.md)).
- **Shoot-'em-up training mode** in Giga Wing, Mars Matrix, Progear, Dimahoo, 1941, Eco Fighters, Varth, U.N. Squadron, 19XX and 1944: any stage or straight at its boss, back to the start with one
  button, or to a practice point you set anywhere, and rewind through the last half a minute ([more](docs/PRACTICE.md)); the ships' true hit boxes, the enemies' and their shots' in any mode; a score attack,
  a caravan and a boss rush; and the board's slowdown, or none ([more](docs/MODES.md#the-shoot-em-ups)).
- **The picture your way**: sharp or smooth scaling, 4:3 or square pixels (a vertical game stood upright), and RetroArch shaders (CRT, scanlines,
  xBRZ and more, or your own preset). A camera zoom follows either fighter, keeps both in view, or closes in
  and out with the fighters' distance while the health bars stay put ([more](docs/PICTURE.md)).
- **Arcade monitors and CRT TVs**: one setting (CRT output) and the game goes full screen on the CRT at the board's
  own 224 lines and exact 59.637 Hz, synced to it with a frame delay. On Windows the mode is made as the game starts
  with Switchres, as GroovyMAME does: CRT Emudriver is all it needs, no modes to install.
- **Controls**: keyboard, gamepad or arcade stick, every button changeable per player and per game, also from the in-game menu: press each direction and button as the panel shown asks (handy for a stick with no labels).
- **An in-game menu**: save states (on a gamepad button too, each slot saying what it holds), reset and quit always in its top row, every option under the same tabs in every
  game (Game, Display, Sound, Online, Training, Modes, Stage, Cheats, Capture), rewind and a practice point, speed and
  pause, frame advance; for a keyboard, a gamepad (LB/RB change tab, X puts an option back) or the mouse. On an arcade
  monitor it is drawn at the board's own resolution, sharp on a 15 kHz CRT. The cog in its top row changes its colours:
  ready-made themes, or every colour your own, which export as a file to share.
- **English, Brazilian Portuguese, Spanish or Korean** in the launcher and every game's menu: chosen once in the launcher (or
  the system's language). The games' own words are left as they are.
- **The board's speed**: the processor runs as on the real board, so every game plays at the board's speed and
  slows down where and as much as the board does: matched to real CPS-1 and CPS-2 boards' measured timing
  ([docs/TIMING.md](docs/TIMING.md)) and checked frame by frame against the boards' FPGA cores
  ([the proof](docs/ACCURACY.md)). **Slowdown → None** gives it every clock instead.
- **Run-ahead** (Auto picks as many frames as this machine can afford, never past the game's own lag) **Early frame** (experimental: a press starts the next frame at once: about 6 ms less lag) and, in the fighting games (not the Slam Masters ones), **One frame less** (experimental: the picture the game holds back a frame shown at once: 16 ms less lag, the game the same; [how it is measured](docs/LATENCY.md)), the board's operator settings, free play, rapid fire, and straight to the title at start-up.
- **Your high scores kept**: the ranking stays from one play to the next (the board forgets it at power off).
- **A custom soundtrack**: your own music files in place of the board's music ([how](docs/SOUNDTRACK.md)).
- **CPS+ 2.0 soundtracks**. Put the `.cpk` files in `soundtracks/` beside `settings.ini` or in your custom soundtrack
  folder. For a supported game, choose **CPS+ soundtrack** and **Pack volume** on the Sound page. **Original** lets
  you use the board's music or your custom soundtrack. Packs are off during online play.
- **Multi game**: play several games one after another, such as an endless battle through every stage of each
  ([more](docs/MODES.md#multi-game)).
- **A launcher in the in-game menu's look**: your games as a grid of their last screens, title screens or covers
  (the games' arcade flyers, downloaded for you, or your own), Play and the few things set
  before a game starts; LB/RB through its tabs. **Updates** in the launcher, and a **portable mode** that keeps
  everything on a drive you carry ([the launcher](docs/LAUNCHER.md)).


## Getting started

1. Download the build for your system from the [releases page](https://github.com/tmcleroy/cps2recomp/releases) and
   unpack it.
2. Open the launcher (`CPS-2 Recomp.app`, `cps2recomp-launcher`). On its Settings tab, **Choose folder…** and pick the
   folder you keep your ROM sets in: it finds each game's set by name (`sfa2u.zip`, `sfa2u.7z`, `sfa2u.rar` or a folder of the set's files).
   Your ROM sets are only ever read.
3. Press **Play** beside a game.

While playing, Esc or `F1` opens the in-game menu (on a gamepad: the left stick's click, or Start and Select
together).

- **macOS:** the app isn't notarized: the first time, right-click it and choose Open. Move it to Applications first,
  so that it can update itself.
- **Windows:** run `cps2recomp-launcher.exe`.
- **Linux:** run `cps2recomp-launcher`.

### Android

1. Download `CPS2Recomp-android.apk` from the releases page on your phone or tablet and open it to install it
   (Android 9 or later, 64-bit ARM; allow installs from your browser or file manager when asked).
2. Open CPS-2 Recomp and press **Add ROM sets…** on its Settings tab: choose your sets' zips, 7zs or rars, as many at once as you
   like. They are copied into the app's folder.
3. Press **Play** beside a game.

The games show a stick and buttons on the screen (in the fighting games also **3P** and **3K**, all three punches or
kicks at once); a gamepad connected over Bluetooth or USB works too, and takes their
place. Back, or the screen's **Menu**, opens the in-game menu.

### Steam Deck

1. In Desktop Mode, download `CPS2Recomp-linux-x86_64.tar.gz` from the releases page, extract it, and move the
   `CPS2Recomp` folder somewhere it can stay (a new `Applications` folder in your home folder, say).
2. Copy your ROM sets into one folder on the Deck.
3. Open `cps2recomp-launcher`, **Choose folder…** on the Settings tab, and pick that folder.
4. On each game's page, press **Add to Steam**. The games then appear in Gaming Mode under **Non-Steam**.

## What you need

- The ROM set of each game you want, as named in the table above: a .zip, .7z or .rar (with its parent set's beside it if your
  collection keeps the shared files there) or a folder of its files. The launcher checks every file and says why a
  set won't do: a split set without its parent's zip, an old set without its `.key` file, another revision, a hack or
  another game's set. A current MAME set, non-merged, is the surest. A set whose program is right
  but has another dump of a graphics or samples file still plays, with a warning. **Other regions** of the same release work too for many games, played as the board plays in
  that region, and so do strygo's patches from [arcadepatches.com](https://arcadepatches.com/): **[every region and patch
  supported](docs/VERSIONS.md)**. For QSound exactly as the chip makes it, keep `qsound.zip` or `qsound_hle.zip` (the
  chip's own program, `dl-1425.bin`) beside your sets, unless they have that file already. Other revisions don't work: each port is made from one version's program.
  Vampire Savior Definitive needs both `vsavj` and `vsav2`, and shows the first
  Darkstalkers', Night Warriors', Alpha's, Alpha 2's, Alpha 3's, Super Turbo's, Super Gem Fighter's, Cyberbots' and five Marvel
  games' stages with `dstlk`, `nwarr`, `sfa`, `sfa2u`, `sfa3u`, `ssf2xjr1`, `msh`, `xmvsf`, `mshvsf`, `mvsc`, `xmcota`,
  `sgemf` and `cybots` too.
- macOS 10.15 Catalina or later (Apple silicon or Intel), Linux x86_64 or ARM64 (SteamOS included), Windows 10 or 11, 64-bit, or
  Android 9 or later on 64-bit ARM, with Vulkan.
- A gamepad or stick is recommended (six buttons for the fighting games, four for Cyberbots).

## How it works

Each game's 68000 program is translated ahead of time into C++ and compiled into that game's program, and the parts
its features touch are rewritten by hand as readable C++, each checked call by call against the game's own code. The
board (video, the QSound chip, the sound CPU, the settings memory) is code written for this project, not an emulator.
The [toolkit](docs/TOOLKIT.md) is shared by every game, so a fix or a feature there reaches all of them.

## Building from source

With your own ROM sets in `rom/<id>/` (ignored by Git), CMake, Ninja, SDL 3 and Python 3:

```sh
make GAME=sfa2              # twice the first time
make GAME=sfa2 explore      # optional, about ten minutes: finds more of the game's code (games/<id>/entries.txt)
make collection             # every game whose ROM set is here, and the launcher
```

[docs/BUILDING.md](docs/BUILDING.md) has every platform and the checks; [docs/TOOLKIT.md](docs/TOOLKIT.md) has how the
toolkit works and how a game is added.

## Feedback and contributing

Bug reports and pull requests are welcome: see [CONTRIBUTING.md](CONTRIBUTING.md) for the rules (above all: nothing
from any game, ever, and never a key). Security reports go by [SECURITY.md](SECURITY.md).

## Related projects

| Project | What |
| --- | --- |
| [satrecomp](https://github.com/tmcleroy/satrecomp) | The same kind of toolkit for Sega Saturn games |
| [recomp-common](https://github.com/tmcleroy/recomp-common) | The in-game menu, settings and launcher this project and satrecomp share |

## License and credits

[GPL-3.0-only](LICENSE). [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) has the notices in full.

- The program cipher (`machine/cps2crypt.*`) is MAME's (BSD-3-Clause), worked out by Andreas Naive and Nicola
  Salmoria. The QSound model follows MAME's (superctr, Valley Bell), and the hardware facts follow MAME's CPS-2 and
  CPS-1 drivers. The CPS-1 sound CPU's Kabuki cipher (`machine/kabuki.*`) is written from the facts MAME's
  `kabuki.cpp` publishes (Nicola Salmoria); its keys are not here: the port works each out from the player's own ROM.
- The launcher's look comes from the launcher of [wiiparty-recomp](https://github.com/arelkair/wiiparty-recomp) by
  arelkair (GPL-3.0-or-later), in `recomp-common/launcher/`.
- The programs use SDL 3 (zlib), Dear ImGui (MIT) and the Inter font (SIL OFL 1.1); the release archives carry their
  licenses.
- The Windows programs make arcade-monitor modes with [Switchres](https://github.com/antonioginer/switchres) (Chris
  Kennedy, Antonio Giner, Alexandre Wodarczyk, Gil Delescluse; GPL-2.0-or-later), downloaded at build time.

The repository holds no game data and nothing derived from it.

This project is not affiliated with, endorsed by, or sponsored by Capcom or Marvel. *Street Fighter*, *Super Puzzle
Fighter*, *Super Gem Fighter*, *Pocket Fighter*, *Vampire Savior*, *Vampire Hunter*, *Night Warriors*, *Darkstalkers*, *Mega Man*,
*Ghouls'n Ghosts*, *Gulun.Pa!*, *Strider*, *Magic Sword*, *Captain Commando*, *Carrier Air Wing*, *The King of Dragons*, *Knights of the Round*, *Cyberbots*, *Giga Wing*, *Mars Matrix*, *Battle Circuit*, *Progear*, *Pnickies*, *Nemo*, *Mega Twins*, *Three Wonders*, *Quiz & Dragons*, *Quiz Nanairo Dreams*, *Capcom World 2*, *Dynasty Wars*, *Dimahoo*, *U.N. Squadron*, *1941: Counter Attack*, *Eco Fighters*, *Varth: Operation Thunderstorm*, *19XX: The War Against Destiny* and *1944: The Loop Master* are trademarks of Capcom Co., Ltd.; *X-Men*, *Marvel Super Heroes*,
*The Punisher* and their characters are trademarks of Marvel Characters, Inc.; *Alien vs. Predator*, *Cadillacs and Dinosaurs*,
*Willow*, *Warriors of Fate*, *Pang! 3*, *Puzz Loop 2*, *Mighty! Pang* and *Dungeons & Dragons* are trademarks of their owners; "CPS-1", "CPS-2" and "QSound" are names and trademarks of their
owners, used here only to say what the programs work with.
