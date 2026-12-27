# Regions and patches

Every ROM set CPS-2 Recomp plays: 175 of Capcom's, 1 community game, 56 patched ones, and 5 mods. No game files and no patches are
included.

<!-- Made by tools/versions.py from games/*/game.cfg and games/*/patched/*.cfg: change those, not this. -->

- [Regions](#regions)
- [Patches](#patches)
- [Mods with a program of their own](#mods-with-a-program-of-their-own)

**Having several.** Keep the sets side by side in one folder, each as a .zip, .7z or .rar with its set's name (`mvscj.zip`)
or a folder of its files, and choose that folder in the launcher's settings. A game with more than one region there
has a **Region** list on its page. Another release with a program of its own, and each patched set, is in the game's
**Version** list.

**Checking them.** [`dat/cps2recomp.dat`](../dat/cps2recomp.dat) (also included in every release download) lists these
sets for a ROM manager (**clrmamepro**, **ROMVault**) to check or rebuild what you have: every file each game reads,
with its size, CRC32 and SHA-1, and each clone with its parent, so split, merged and non-merged sets all check. See
[MAME's guide to ROM sets](https://docs.mamedev.org/usingmame/aboutromsets.html) for how the different set types work
and why files may be missing.

**Revisions.** A set works only if it is in these tables: the date matters as much as the region. A port is made from
one release's program, and another date's has its code in other places. The launcher checks every file and says what
is different.

## Regions

The first set in each row is the one the port is made from. The others in the row are the same release for other
regions: they run on the same program, and play as the board plays in that region.

### 19XX

| Game | Made from | Also plays |
| --- | --- | --- |
| [19XX: The War Against Destiny](../games/x19xx/README.md) | `19xxu` (USA 951207) | `19xxar1` (Asia 951207), `19xxjr2` (Japan 951207) |

### Commando

| Game | Made from | Also plays |
| --- | --- | --- |
| [Mercs](../games/mercs/README.md) | `mercs` (World 900302) | `mercsur1` (USA 900302), `mercsj` (Japan 900302) |

### Darkstalkers

| Game | Made from | Also plays |
| --- | --- | --- |
| [Darkstalkers](../games/dstlk/README.md) | `dstlk` (Europe 940705) | – |
| [Darkstalkers Japan](../games/vampj/README.md) | `vampj` (Japan 940705) | – |
| [Night Warriors](../games/nwarr/README.md) | `nwarr` (Europe 950316) | – |
| [Night Warriors Japan](../games/vhuntj/README.md) | `vhuntj` (Japan 950316) | – |
| [Vampire Hunter 2](../games/vhunt2/README.md) | `vhunt2` (Japan 970929) | – |
| [Vampire Savior](../games/vampire_savior/README.md) | `vsavj` (Japan 970519) | – |
| [Vampire Savior USA](../games/vsavu/README.md) | `vsavu` (USA 970519) | `vsav` (Europe 970519), `vsava` (Asia 970519), `vsavh` (Hispanic 970519), `vsavb` (Brazil 970519) |
| [Vampire Savior 2](../games/vsav2/README.md) | `vsav2` (Japan 970913) | – |
| [Vampire Savior Definitive](../games/vsav_definitive/README.md) | `vsavj` (Japan 970519), with `vsav2` | – |

### Dungeons & Dragons

| Game | Made from | Also plays |
| --- | --- | --- |
| [Dungeons & Dragons: Shadow over Mystara](../games/ddsom/README.md) | `ddsomu` (USA 960619) | `ddsomj` (Japan 960619), `ddsoma` (Asia 960619) |
| [Dungeons & Dragons: Tower of Doom](../games/ddtod/README.md) | `ddtod` (Europe 940412) | – |

### Marvel

| Game | Made from | Also plays |
| --- | --- | --- |
| [Marvel Super Heroes](../games/msh/README.md) | `msh` (Europe 951024) | `mshu` (USA 951024), `mshjr1` (Japan 951024), `msha` (Asia 951024), `mshbr1` (Brazil 951024) |
| [Marvel Super Heroes Japan](../games/mshj/README.md) | `mshj` (Japan 951117) | `mshh` (Hispanic 951117), `mshb` (Brazil 951117) |
| [Marvel Super Heroes vs. Street Fighter](../games/mshvsf/README.md) | `mshvsf` (Europe 970625) | `mshvsfu1` (USA 970625), `mshvsfj2` (Japan 970625), `mshvsfh` (Hispanic 970625), `mshvsfa` (Asia 970625), `mshvsfb1` (Brazil 970625) |
| [Marvel Super Heroes vs. Street Fighter Japan](../games/mshvsfj/README.md) | `mshvsfj` (Japan 970707) | – |
| [Marvel vs. Capcom](../games/mvsc/README.md) | `mvsc` (Europe 980123) | `mvscu` (USA 980123), `mvscj` (Japan 980123), `mvsca` (Asia 980123), `mvsch` (Hispanic 980123), `mvscb` (Brazil 980123) |
| [X-Men vs. Street Fighter](../games/xmvsf/README.md) | `xmvsf` (Europe 961004) | `xmvsfur1` (USA 961004), `xmvsfjr2` (Japan 961004), `xmvsfar1` (Asia 961004), `xmvsfh` (Hispanic 961004) |
| [X-Men vs. Street Fighter Japan](../games/xmvsfj/README.md) | `xmvsfj` (Japan 970113) | – |
| [X-Men vs. Street Fighter Japan 960910](../games/xmvsfjr3/README.md) | `xmvsfjr3` (Japan 960910) | `xmvsfr1` (Europe 960910), `xmvsfur2` (USA 960910) |
| [X-Men: Children of the Atom](../games/xmcota/README.md) | `xmcota` (Europe 950331) | `xmcotah` (Hispanic 950331), `xmcotab` (Brazil 950331) |
| [X-Men: Children of the Atom Japan](../games/xmcotaj/README.md) | `xmcotaj` (Japan 950105) | `xmcotau` (USA 950105), `xmcotaa` (Asia 950105), `xmcotar1` (Europe 950105), `xmcotahr1` (Hispanic 950105) |

### Slam Masters

| Game | Made from | Also plays |
| --- | --- | --- |
| [Muscle Bomber Duo](../games/mbombrd/README.md) | `mbombrd` (World 931206) | – |
| [Ring of Destruction](../games/ringdest/README.md) | `ringdest` (Europe 940902) | `ringdesth` (Hispanic 940902), `ringdestb` (Brazil 940902) |
| [Saturday Night Slam Masters](../games/slammast/README.md) | `slammastu` (USA 930713) | `slammast` (World 930713), `mbomberj` (Japan 930713) |

### Street Fighter Alpha

| Game | Made from | Also plays |
| --- | --- | --- |
| [Street Fighter Alpha](../games/sfa/README.md) | `sfa` (Europe 950727) | `sfzbr1` (Brazil 950727) |
| [Street Fighter Alpha 2](../games/sfa2/README.md) | `sfa2u` (USA 960430) | – |
| [Street Fighter Alpha 2 Japan](../games/sfz2j/README.md) | `sfz2j` (Japan 960430) | – |
| [Street Fighter Alpha 3](../games/sfa3/README.md) | `sfa3u` (USA 980904) | `sfa3` (Europe 980904), `sfz3a` (Asia 980904), `sfa3h` (Hispanic 980904) |
| [Street Fighter Alpha 3 Japan](../games/sfz3jr1/README.md) | `sfz3jr1` (Japan 980727) | – |
| [Street Fighter Zero 2 Alpha](../games/sfz2al/README.md) | `sfz2al` (Asia 960826) | – |
| [Street Fighter Zero 2 Alpha Japan](../games/sfz2alj/README.md) | `sfz2alj` (Japan 960805) | – |

### Street Fighter II

| Game | Made from | Also plays |
| --- | --- | --- |
| [Hyper Street Fighter II](../games/hsf2/README.md) | `hsf2` (USA 040202) | `hsf2a` (Asia 040202), `hsf2j` (Japan 040202) |
| [Street Fighter II Champion Edition](../games/sf2ce/README.md) | `sf2ce` (World 920513) | `sf2ceub` (USA 920513) |
| [Street Fighter II Champion Edition Japan](../games/sf2cej/README.md) | `sf2cejb` (Japan 920513) | – |
| [Street Fighter II Champion Edition Japan 920803](../games/sf2cejc/README.md) | `sf2cejc` (Japan 920803) | – |
| [Street Fighter II Hyper Fighting](../games/sf2hf/README.md) | `sf2hf` (World 921209) | `sf2hfj` (Japan 921209), `sf2hfu` (USA 921209) |
| [Street Fighter II The World Warrior](../games/sf2/README.md) | `sf2` (World 910522) | `sf2ug` (USA 910522, Rev. G) |
| [Super Street Fighter II](../games/ssf2/README.md) | `ssf2` (World 931005) | – |
| [Super Street Fighter II Turbo](../games/ssf2t/README.md) | `ssf2xjr1` (Japan 940223) | `ssf2ta` (Asia 940223), `ssf2xj` (Japan 940311) |
| [Super Street Fighter II Turbo USA](../games/ssf2tur1/README.md) | `ssf2tur1` (USA 940223) | `ssf2t` (World 940223) |

### Other games

| Game | Made from | Also plays |
| --- | --- | --- |
| [1941 Counter Attack](../games/1941/README.md) | `1941u` (USA 900227) | – |
| [1944: The Loop Master](../games/1944/README.md) | `1944u` (USA 000620) | `1944` (Europe 000620), `1944j` (Japan 000620) |
| [Alien vs. Predator](../games/avsp/README.md) | `avspu` (USA 940520) | `avsp` (Europe 940520), `avspj` (Japan 940520), `avspa` (Asia 940520), `avsph` (Hispanic 940520) |
| [Armored Warriors](../games/armwar/README.md) | `armwar` (Europe 941024) | – |
| [Battle Circuit](../games/batcir/README.md) | `batcir` (Europe 970319) | – |
| [Cadillacs and Dinosaurs](../games/dino/README.md) | `dino` (World 930201) | – |
| [Cadillacs and Dinosaurs Japan](../games/dinoj/README.md) | `dinoj` (Japan 930201) | – |
| [Capcom Sports Club](../games/csclub/README.md) | `csclub` (Europe 971017) | – |
| [Capcom World 2](../games/cworld2j/README.md) | `cworld2j` (Japan 920611) | – |
| [Captain Commando](../games/captcomm/README.md) | `captcomm` (World 911202) | `captcommj` (Japan 911202) |
| [Carrier Air Wing](../games/cawing/README.md) | `cawing` (World 901012) | – |
| [Cyberbots: Fullmetal Madness](../games/cybots/README.md) | `cybots` (Europe 950424) | `cybotsu` (USA 950424) |
| [Cyberbots: Fullmetal Madness Japan](../games/cybotsj/README.md) | `cybotsj` (Japan 950420) | – |
| [Dimahoo](../games/dimahoo/README.md) | `dimahoou` (USA 000121) | `dimahoo` (Europe 000121), `gmahou` (Japan 000121) |
| [Dynasty Wars](../games/dynwar/README.md) | `dynwar` (USA, B-Board 89624B-?) | – |
| [Eco Fighters](../games/ecofghtr/README.md) | `ecofghtru` (USA 940215) | – |
| [Final Fight](../games/ffight/README.md) | `ffight` (World, set 1) | `ffightj` (Japan) |
| [Final Fight Anniversary Edition](../games/ffightae/README.md) | `ffightae_cps2` (CPS-2) | – |
| [Forgotten Worlds](../games/forgottn/README.md) | `forgottn` (World, newer) | `forgottna` (World), `forgottnuaa` (USA, B-Board 88618B-2, Rev. AA) |
| [Ghouls n Ghosts](../games/ghouls/README.md) | `ghouls` (World) | – |
| [Ghouls n Ghosts Japan](../games/daimakair/README.md) | `daimakair` (Japan Resale Ver.) | – |
| [Giga Wing](../games/gigawing/README.md) | `gigawing` (USA 990222) | `gigawinga` (Asia 990222), `gigawingh` (Hispanic 990222), `gigawingb` (Brazil 990222), `gigawingj` (Japan 990223) |
| [Gulun.Pa!](../games/gulunpa/README.md) | `gulunpa` (Japan 931220 L, prototype) | – |
| [Knights of the Round](../games/knights/README.md) | `knights` (World 911127) | – |
| [Magic Sword](../games/msword/README.md) | `msword` (World 900725) | – |
| [Mars Matrix](../games/mmatrix/README.md) | `mmatrix` (USA 000412) | `mmatrixa` (Asia 000412), `mmatrixj` (Japan 000412) |
| [Mega Man 2: The Power Fighters](../games/megaman2/README.md) | `megaman2` (USA 960708) | `megaman2a` (Asia 960708), `rockman2j` (Japan 960708) |
| [Mega Man: The Power Battle](../games/megaman/README.md) | `megaman` (CPS1, USA 951006) | `megamana` (CPS1, Asia 951006) |
| [Mega Man: The Power Battle (CPS-2)](../games/mmancp2u/README.md) | `mmancp2u` (CPS2, USA 951006, SAMPLE Version) | – |
| [Mega Twins](../games/mtwins/README.md) | `mtwins` (World 900619) | – |
| [Mighty! Pang](../games/mpang/README.md) | `mpang` (Europe 001010) | – |
| [Nemo](../games/nemo/README.md) | `nemo` (World 901130) | – |
| [Pang! 3](../games/pang3/README.md) | `pang3` (Europe 950601) | – |
| [Pnickies](../games/pnickies/README.md) | `pnickj` (Japan 940608) | – |
| [Progear](../games/progear/README.md) | `progearu` (USA 010117) | `progeara` (Asia 010117), `progear` (Europe 010117) |
| [Progear Japan](../games/progearj/README.md) | `progearj` (Japan 010117) | – |
| [Puzz Loop 2](../games/pzloop2/README.md) | `pzloop2` (Europe 010302) | – |
| [Quiz & Dragons](../games/qad/README.md) | `qad` (USA 920701) | – |
| [Quiz Nanairo Dreams](../games/qndream/README.md) | `qndream` (Japan 960826) | – |
| [Strider](../games/strider/README.md) | `strider` (USA, B-Board 89624B-2) | – |
| [Super Gem Fighter Mini Mix](../games/pocket_fighter/README.md) | `sgemf` (USA 970904) | `pfghtj` (Japan 970904), `sgemfa` (Asia 970904), `sgemfh` (Hispanic 970904) |
| [Super Puzzle Fighter II Turbo](../games/puzzle_fighter/README.md) | `spf2t` (Europe 960529) | `spf2ta` (Asia 960529) |
| [Super Puzzle Fighter II Turbo USA](../games/spf2tu/README.md) | `spf2tu` (USA 960620) | – |
| [The King of Dragons](../games/kod/README.md) | `kod` (World 910805) | `kodj` (Japan 910805, B-Board 90629B-3) |
| [The Punisher](../games/punisher/README.md) | `punisheru` (USA 930422) | – |
| [The Punisher Japan](../games/punisherj/README.md) | `punisherj` (Japan 930422) | – |
| [Three Wonders](../games/3wonders/README.md) | `3wonders` (World 910520) | – |
| [U.N. Squadron](../games/unsquad/README.md) | `unsquad` (USA) | – |
| [Varth](../games/varth/README.md) | `varth` (World 920714) | – |
| [Warriors of Fate](../games/wof/README.md) | `wof` (World 921031) | – |
| [Willow](../games/willow/README.md) | `willow` (World) | – |

## Patches

Steve Gordon (strygo) made most of these, at [arcadepatches.com](https://arcadepatches.com/). The Patch column links
to each patch's page. Get the kit or the patch files from that page, and make the set from your own ROM set as the
patch's readme says. Then show the launcher the zip it makes, with the original
game's zip beside it. Only the version in the table works: an earlier or later one has other files.

### Darkstalkers patches

| Patch | Set | Version | What it is | Made from your own |
| --- | --- | --- | --- | --- |
| [Darkstalkers EX](https://arcadepatches.com/dstlk-ex/) | `dstlkex` | rc1 | Console mode, Huitzil and Pyron to play, Night Warriors colours and restored moves, with the English Restoration | `vampj` |
| [Vampire EX (Japan)](https://arcadepatches.com/dstlk-ex/) | `dstlkexj` | rc1 | The same, in Japanese | `vampj` |
| [Darkstalkers English Restoration](https://arcadepatches.com/dstlk-restoration/) | `vamprest` | rc2 | The Japanese game in English | `vampj` |
| [Night Warriors EX](https://arcadepatches.com/nwarr-ex/) | `nwarrex` | rc1 | Console mode (Versus, Training and Options), the first Darkstalkers' music, colours and scenery, with the English Restoration | `vhuntj` and `vampj` |
| [Vampire Hunter EX (Japan)](https://arcadepatches.com/nwarr-ex/) | `nwarrexj` | rc1 | Night Warriors EX in Japanese | `vhuntj` and `vampj` |
| [Night Warriors English Restoration](https://arcadepatches.com/nwarr-restoration/) | `nwarrru` | rc2 | The Japanese game in English | `vhuntj` |
| [Vampire Hunter 2 English Translation](https://arcadepatches.com/vhunt2-english/) | `vhunt2s01` | rc4 (rc3 too) | The Japan-only game in English, as Night Warriors 2 | `vhunt2` |
| [Night Warriors 2 Arrange](https://arcadepatches.com/vhunt2-arrange/) | `vhunt2s02` | rc6 (rc5 too) | The arranged Vampire Hunter 2 of the PlayStation 2 collection as an arcade set, with Jedah, Lilith, Q-Bee, B.B. Hood and Dee to choose | Vampire: Darkstalkers Collection disc (PlayStation 2, Japan), `vhunt2`, `vsav2` and `vsavj` |
| [Vampire Hunter 2 Arrange](https://arcadepatches.com/vhunt2-arrange/) | `vhunt2s03` | rc6 (rc5 too) | `vhunt2s02` in Japanese | Vampire: Darkstalkers Collection disc (PlayStation 2, Japan), `vhunt2`, `vsav2` and `vsavj` |
| [Vampire Savior English Restoration](https://arcadepatches.com/vsav-restoration/) | `vsavru` | rc3 (rc2 too) | The Japanese game in English | `vsavj` |
| [Vampire Savior Arrange](https://arcadepatches.com/vsav-arrange/) | `vsavs01` | rc7 (rc6 too) | The arranged Vampire Savior of the PlayStation 2 collection as an arcade set, with Donovan, Huitzil, Pyron and Dee to choose | Vampire: Darkstalkers Collection disc (PlayStation 2, Japan), `vsavj` and `vsav2` |
| [Vampire Savior Arrange (Japan)](https://arcadepatches.com/vsav-arrange/) | `vsavs02` | rc7 (rc6 too) | `vsavs01` in Japanese | Vampire: Darkstalkers Collection disc (PlayStation 2, Japan), `vsavj` and `vsav2` |
| [Darkstalkers Chronicle EX](https://arcadepatches.com/darkstalkers-chronicle-ex/) | `dstlkcex` | rc1 | Darkstalkers, Night Warriors, Vampire Savior, Vampire Savior 2 and Vampire Hunter 2 as the five modes of one game, with all 19 fighters to choose in each | `vsav2`, `vsavj`, `vsav`, `vhunt2`, `vhuntj` and `vampj`, Vampire: Darkstalkers Collection disc (PlayStation 2, Japan) and Vampire Chronicle: The Chaos Tower disc (PSP, Japan) |
| [Vampire Chronicle EX (Japan)](https://arcadepatches.com/darkstalkers-chronicle-ex/) | `dstlkcexj` | rc1 | `dstlkcex` in Japanese | `vsav2`, `vsavj`, `vsav`, `vhunt2`, `vhuntj` and `vampj`, Vampire: Darkstalkers Collection disc (PlayStation 2, Japan) and Vampire Chronicle: The Chaos Tower disc (PSP, Japan) |
| [Vampire Savior 2 English Translation](https://arcadepatches.com/vsav2-english/) | `vsav2s04` | rc4 (rc3 too) | The Japan-only game in English | `vsav2` |
| [Vampire Savior 2 Arrange](https://arcadepatches.com/vsav2-arrange/) | `vsav2s05` | rc6 (rc5 too) | The arranged Vampire Savior 2 of the PlayStation 2 collection as an arcade set, with Jon Talbain, Rikuo, Sasquatch and Dee to choose | Vampire: Darkstalkers Collection disc (PlayStation 2, Japan), `vhunt2`, `vsav2` and `vsavj` |
| [Vampire Savior 2 Arrange (Japan)](https://arcadepatches.com/vsav2-arrange/) | `vsav2s06` | rc6 (rc5 too) | `vsav2s05` in Japanese | Vampire: Darkstalkers Collection disc (PlayStation 2, Japan), `vhunt2`, `vsav2` and `vsavj` |

### Marvel patches

| Patch | Set | Version | What it is | Made from your own |
| --- | --- | --- | --- | --- |
| [Marvel Super Heroes EX (Japan)](https://arcadepatches.com/msh-ex/) | `mshexj` | rc3 (rc2 too) | Anita to play, more colours and Console mode, in Japanese | `mshj` |
| [Marvel Super Heroes EX](https://arcadepatches.com/msh-ex/) | `mshexu` | rc3 (rc2 too) | Anita to play, more colours and Console mode, with the English Restoration | `mshj` |
| [Marvel Super Heroes English Restoration](https://arcadepatches.com/msh-english-restoration/) | `mshrest` | rc1 | The last Japanese release in English | `mshj` |
| [Marvel Super Heroes vs. Street Fighter EX (Japan)](https://arcadepatches.com/mshvsf-ex/) | `mshvsfej` | rc8 (rc7 too) | The added fighters, colours and Console mode, in Japanese | `mshvsfj` |
| [Marvel Super Heroes vs. Street Fighter EX](https://arcadepatches.com/mshvsf-ex/) | `mshvsfex` | rc8 (rc7 too) | The added fighters, colours and Console mode, in a new English translation | `mshvsfj` |
| [Marvel Super Heroes vs. Street Fighter Restoration (Japan)](https://arcadepatches.com/mshvsf-restoration/) | `mshvsfrj` | rc1 | The Japanese text, with its fixes | `mshvsfj` |
| [Marvel Super Heroes vs. Street Fighter English Restoration](https://arcadepatches.com/mshvsf-restoration/) | `mshvsfru` | rc1 | The Japanese game in English | `mshvsfj` |
| [X-Men vs. Street Fighter EX](https://arcadepatches.com/xmvsf-ex/) | `xmvsfex` | rc3 (rc2 too) | Apocalypse to play, more colours and Console mode, with the English Restoration | `xmvsfj` |
| [X-Men vs. Street Fighter EX (Japan)](https://arcadepatches.com/xmvsf-ex/) | `xmvsfexj` | rc3 (rc2 too) | Apocalypse to play, more colours and Console mode, in Japanese | `xmvsfj` |
| [X-Men vs. Street Fighter English Restoration](https://arcadepatches.com/xmvsf-restoration/) | `xmvsfre` | rc1 | The last Japanese release in English | `xmvsfj` |
| [X-Men: Children of the Atom English Restoration](https://arcadepatches.com/xmcota-restoration/) | `xmcotare` | rc1 | The last Japanese release in English | `xmcotaj` |
| [X-Men: Children of the Atom Restoration (Japan)](https://arcadepatches.com/xmcota-restoration/) | `xmcotarej` | rc1 | The last Japanese release with its fixes, in Japanese | `xmcotaj` |

### Street Fighter Alpha patches

| Patch | Set | Version | What it is | Made from your own |
| --- | --- | --- | --- | --- |
| [Street Fighter Alpha EX](https://arcadepatches.com/sfa-ex/) | `sfaexu` | rc5 (rc4 too) | Alpha with a console mode, its own training, Akuma, Dan and M. Bison on the character screen, and six colours a fighter | `sfzj` |
| [Street Fighter Alpha English Restoration](https://arcadepatches.com/sfa-restoration/) | `sfaru` | rc2 | The Japanese game in English | `sfzj` |
| [Street Fighter Zero English Restoration (Asia)](https://arcadepatches.com/sfa-restoration/) | `sfzra` | rc2 | In English, with the Zero title | `sfzj` |
| [Street Fighter Zero Restoration (Japan)](https://arcadepatches.com/sfa-restoration/) | `sfzrj` | rc2 | The Japanese text, with its fixes | `sfzj` |
| [Street Fighter Alpha 2 English Restoration](https://arcadepatches.com/sfa2-restoration/) | `sfa2ru` | rc2 | The Japanese game in English | `sfz2j` |
| [Street Fighter Zero 2 English Restoration (Asia)](https://arcadepatches.com/sfa2-restoration/) | `sfz2ra` | rc2 | In English, with the Zero title | `sfz2j` |
| [Street Fighter Zero 2 Restoration (Japan)](https://arcadepatches.com/sfa2-restoration/) | `sfz2rj` | rc2 | The Japanese text, with its fixes | `sfz2j` |
| [Street Fighter Alpha 3 MAX](https://arcadepatches.com/sfa3-double-upper-cps2/) | `sfa3max` | rc4 (rc2, rc1 too) | The PSP's Alpha 3 MAX as an arcade set, with Guile, Fei Long, Dee Jay, T. Hawk, Evil Ryu, Shin Akuma, Eagle, Maki, Yun and Ingrid | `sfa3`, `sfa3u`, `sfz3j` and `qsound`, Alpha Anthology disc (PlayStation 2, USA), Zero Fighter's Generation disc (PlayStation 2, Japan), Zero 3 Upper GD-ROM (NAOMI) and Alpha 3 MAX disc (PSP, USA) |
| [Street Fighter Alpha 3 English Restoration](https://arcadepatches.com/sfa3-restoration/) | `sfa3ru` | rc8 (rc7 too) | The Japanese game in English | `sfz3j` |
| [Street Fighter Alpha 3 Upper](https://arcadepatches.com/sfa3-upper-cps2/) | `sfa3up` | rc7 (rc5 too) | The NAOMI's Zero 3 Upper as an arcade set, in English, with Guile, Fei Long, Dee Jay, T. Hawk, Evil Ryu and Shin Akuma | `sfa3`, `sfa3u`, `sfz3j` and `qsound`, Alpha Anthology disc (PlayStation 2, USA), Zero Fighter's Generation disc (PlayStation 2, Japan) and Zero 3 Upper GD-ROM (NAOMI) |
| [Street Fighter Zero 3 Double Upper (Japan)](https://arcadepatches.com/sfa3-double-upper-cps2/) | `sfz3dup` | rc4 (rc2 too) | Alpha 3 MAX as Japan has it, with the Japanese text and names | `sfa3`, `sfa3u`, `sfz3j` and `qsound`, Alpha Anthology disc (PlayStation 2, USA), Zero Fighter's Generation disc (PlayStation 2, Japan), Zero 3 Upper GD-ROM (NAOMI) and Zero 3 Double Upper disc (PSP, Japan) |
| [Street Fighter Zero 3 Restoration (Japan)](https://arcadepatches.com/sfa3-restoration/) | `sfz3rj` | rc8 (rc7 too) | The Japanese text, with its fixes | `sfz3j` |
| [Street Fighter Zero 3 Upper (Japan)](https://arcadepatches.com/sfa3-upper-cps2/) | `sfz3up` | rc7 (rc5 too) | The NAOMI's Zero 3 Upper as an arcade set, with the Japanese text | `sfa3`, `sfa3u`, `sfz3j` and `qsound`, Alpha Anthology disc (PlayStation 2, USA), Zero Fighter's Generation disc (PlayStation 2, Japan) and Zero 3 Upper GD-ROM (NAOMI) |
| [Street Fighter Alpha 2 EX](https://arcadepatches.com/sfa2-ex/) | `sfa2ex` | rc6 (rc5 too) | Alpha 2 Gold with a console mode, its own training and more | `sfz2al` and Street Fighter Alpha Anthology disc (PlayStation 2, USA) |
| [Street Fighter Alpha 2 Gold](https://arcadepatches.com/sfa2-gold/) | `sfa2g` | rc10 (rc9 too) | The home version's Cammy and the rest put into Zero 2 Alpha | `sfz2al` and Street Fighter Alpha Anthology disc (PlayStation 2, USA) |
| [Street Fighter Zero 2 Alpha English Restoration](https://arcadepatches.com/sfz2al-restoration/) | `sfz2alr` | rc2 | The Japanese script in English | `sfz2al` |

### Street Fighter II patches

| Patch | Set | Version | What it is | Made from your own |
| --- | --- | --- | --- | --- |
| [Hyper Street Fighter II English Restoration](https://arcadepatches.com/hsf2-restoration/) | `hsf2re` | rc3 | The Japanese game in English | `hsf2j` |
| [Super Street Fighter II English Restoration](https://arcadepatches.com/ssf2-restoration/) | `ssf2re` | rc2 | The Japanese game in English | `ssf2j` |
| [Super Street Fighter II Turbo: Grand Master Challenge](https://arcadepatches.com/ssf2t-gmc/) | `ssf2tgmc` | rc5 | Japan's Super Street Fighter II X in English | `ssf2xj` |
| [Super Street Fighter II EX](https://arcadepatches.com/ssf2-ex/) | `ssf2tuc` | rc16 (rc15 too) | Super Turbo with Akuma, the bonus stages and more, in English | `ssf2xj` |
| [Super Street Fighter II EX (Japan)](https://arcadepatches.com/ssf2-ex/) | `ssf2xuc` | rc16 (rc15 too) | The same, with the Japanese text | `ssf2xj` |
| [Ultra Street Fighter II (Japan)](https://arcadepatches.com/usf2-backport/) | `usf2j` | rc9 | The Switch's game as an arcade set, with the Japanese text | `ssf2xj` and Ultra Street Fighter II (Nintendo Switch) |
| [Ultra Street Fighter II](https://arcadepatches.com/usf2-backport/) | `usf2u` | rc9 | The Switch's game as an arcade set, with Evil Ryu, Violent Ken and Akuma to choose, a stage select, its sounds and endings, and a console mode, in English | `ssf2xj` and Ultra Street Fighter II (Nintendo Switch) |

### Other patches

| Patch | Set | Version | What it is | Made from your own |
| --- | --- | --- | --- | --- |
| [Cyberbots EX](https://arcadepatches.com/cybots-ex/) | `cybotsex` | rc1 | The arcade game with everything the Saturn and PlayStation versions added, in English: a console mode, and Devilotte, Chiyomaru & Tessan, Shade and Zero Akuma to play | `cybotsj`, Cyberbots Saturn disc and Cyberbots PlayStation disc (Japan) |
| [Cyberbots EX (Japan)](https://arcadepatches.com/cybots-ex/) | `cybotsexj` | rc1 | The same, in Japanese | `cybotsj`, Cyberbots Saturn disc and Cyberbots PlayStation disc (Japan) |
| [Cyberbots English Restoration](https://arcadepatches.com/cybots-restoration/) | `cybotsru` | rc1 | The Japanese game in English | `cybotsj` |
| [Super Puzzle Fighter II X'](https://github.com/KScl/puzzle-fighter-x-prime) | `spf2xpri` | v1 | The X' balance of Super Puzzle Fighter II Turbo HD Remix on the arcade game: new drop patterns, other attack strengths for some characters, a diamond that always sends 80%, and Devilot, Akuma and Dan on the character select | `spf2t` |

## Mods with a program of their own

Community editions of *Hyper Fighting*, each a ROM set of its own, under that game's row in the launcher.

| Mod | Set |
| --- | --- |
| [Street Fighter II Hyper Fighting CSL Edition](../games/sf2hf_csl/README.md) | `sf2hf_csl` |
| [Street Fighter II Hyper Fighting CSL Remix Edition](../games/sf2hf_cslr/README.md) | `sf2hf_cslr` |
| [Ultra Final Fighter](../games/ffightsf2/README.md) | `ffightsf2` |
| [Super Final Fighter](../games/ffightsf2/README.md) | `ffights2` |
| [Super Final Fighter Turbo](../games/ffightsf2/README.md) | `ffightst` |
