# Every game's songs

The names of the files [a custom soundtrack](SOUNDTRACK.md) plays in place of particular songs: name a file as the
first column (`ryu.flac`, `player_select.ogg`) or the number, the second, which is hexadecimal (`12.mp3`,
`0x12.mp3`), with `.ogg`, `.flac`, `.mp3` or `.wav`. A song played once (a fanfare, the versus screen) is played once
whatever the file. Each game also writes this list, as `songs.txt`, into its soundtrack folder, with the music it has
no name for yet by number.

<!-- Made by tools/songs.py from each game's --list-songs: change games/<id>/src/music.cpp, not this. -->

- [19XX: The War Against Destiny](#19xx-the-war-against-destiny) (18)
- [Alien vs. Predator](#alien-vs-predator) (23)
- [Battle Circuit](#battle-circuit) (14)
- [Cadillacs and Dinosaurs](#cadillacs-and-dinosaurs) (28)
- [Capcom World 2](#capcom-world-2) (40)
- [Captain Commando](#captain-commando) (31)
- [Carrier Air Wing](#carrier-air-wing) (24)
- [Cyberbots: Fullmetal Madness](#cyberbots-fullmetal-madness) (32)
- [Darkstalkers](#darkstalkers) (22)
- [Dimahoo](#dimahoo) (16)
- [Dungeons & Dragons: Shadow over Mystara](#dungeons--dragons-shadow-over-mystara) (13)
- [Dungeons & Dragons: Tower of Doom](#dungeons--dragons-tower-of-doom) (20)
- [Eco Fighters](#eco-fighters) (26)
- [Dynasty Wars](#dynasty-wars) (26)
- [Final Fight](#final-fight) (19)
- [Forgotten Worlds](#forgotten-worlds) (20)
- [Giga Wing](#giga-wing) (16)
- [Gulun.Pa!](#gulunpa) (34)
- [Hyper Street Fighter II](#hyper-street-fighter-ii) (43)
- [Knights of the Round](#knights-of-the-round) (31)
- [Magic Sword](#magic-sword) (23)
- [Marvel Super Heroes](#marvel-super-heroes) (22)
- [Marvel Super Heroes vs. Street Fighter](#marvel-super-heroes-vs-street-fighter) (29)
- [Marvel vs. Capcom](#marvel-vs-capcom) (28)
- [Nemo](#nemo) (23)
- [Mega Twins](#mega-twins) (25)
- [Mega Man: The Power Battle](#mega-man-the-power-battle) (31)
- [Mega Man: The Power Battle (CPS-2)](#mega-man-the-power-battle-cps-2) (31)
- [Mega Man 2: The Power Fighters](#mega-man-2-the-power-fighters) (45)
- [Mighty! Pang](#mighty-pang) (26)
- [Mercs](#mercs) (19)
- [Night Warriors](#night-warriors) (24)
- [Pang! 3](#pang-3) (14)
- [Pnickies](#pnickies) (44)
- [Progear](#progear) (10)
- [Progear Japan](#progear-japan) (10)
- [Quiz & Dragons](#quiz--dragons) (43)
- [Quiz Nanairo Dreams](#quiz-nanairo-dreams) (40)
- [Puzz Loop 2](#puzz-loop-2) (16)
- [Street Fighter Alpha](#street-fighter-alpha) (37)
- [Street Fighter Alpha 2](#street-fighter-alpha-2) (59)
- [Street Fighter Alpha 3](#street-fighter-alpha-3) (44)
- [Street Fighter II Champion Edition](#street-fighter-ii-champion-edition) (29)
- [Street Fighter II Champion Edition Japan](#street-fighter-ii-champion-edition-japan) (29)
- [Street Fighter II Hyper Fighting](#street-fighter-ii-hyper-fighting) (29)
- [Street Fighter II Hyper Fighting CSL Edition](#street-fighter-ii-hyper-fighting-csl-edition) (29)
- [Street Fighter II Hyper Fighting CSL Remix Edition](#street-fighter-ii-hyper-fighting-csl-remix-edition) (29)
- [Street Fighter II The World Warrior](#street-fighter-ii-the-world-warrior) (29)
- [Street Fighter Zero 2 Alpha](#street-fighter-zero-2-alpha) (59)
- [Strider](#strider) (36)
- [Super Gem Fighter Mini Mix](#super-gem-fighter-mini-mix) (21)
- [Super Puzzle Fighter II Turbo](#super-puzzle-fighter-ii-turbo) (24)
- [Super Street Fighter II](#super-street-fighter-ii) (41)
- [Super Street Fighter II Turbo](#super-street-fighter-ii-turbo) (42)
- [The King of Dragons](#the-king-of-dragons) (29)
- [The Punisher](#the-punisher) (22)
- [Three Wonders](#three-wonders) (41)
- [U.N. Squadron](#un-squadron) (25)
- [Vampire Hunter 2](#vampire-hunter-2) (61)
- [Vampire Savior](#vampire-savior) (78)
- [Vampire Savior 2](#vampire-savior-2) (48)
- [Vampire Savior Definitive](#vampire-savior-definitive) (78)
- [Varth](#varth) (29)
- [Warriors of Fate](#warriors-of-fate) (21)
- [Willow](#willow) (25)
- [X-Men vs. Street Fighter](#x-men-vs-street-fighter) (27)
- [X-Men: Children of the Atom](#x-men-children-of-the-atom) (18)

## 19XX: The War Against Destiny

| File name | Number | What it is |
|---|---|---|
| `start` | `0D` | The board's start (the warning, the rankings, the logos) |
| `title` | `1E` | The title |
| `choose` | `09` | The choice of machine |
| `briefing` | `0A` | The briefing before a stage |
| `stage_1` | `01` | Stage 1 |
| `stage_2` | `02` | Stage 2 |
| `stage_3` | `03` | Stage 3 |
| `stage_4` | `04` | Stage 4 |
| `stage_5` | `05` | Stage 5 |
| `stage_6` | `06` | Stage 6 |
| `boss_1` | `11` | Stage 1's boss |
| `boss_2` | `12` | Stage 2's boss |
| `boss_3` | `19` | Stage 3's boss |
| `boss_3b` | `13` | Stage 3's last boss |
| `boss_4` | `14` | Stage 4's boss |
| `boss_5` | `18` | Stage 5's boss |
| `boss_5b` | `15` | Stage 5's last boss |
| `stage_clear` | `0B` | A stage cleared (played once) |

## Alien vs. Predator

| File name | Number | What it is |
|---|---|---|
| `story` | `1A` | The story (attract mode, and before a game) |
| `player_select` | `05` | Player select |
| `round_1` | `07` | Round 1: City of Despair (and round 7) |
| `round_2_start` | `16` | Round 2's title and first words |
| `round_2` | `06` | Round 2: War in the Underpass |
| `round_2_later` | `09` | Round 2, further on (and round 4) |
| `round_3_start` | `15` | Before round 3 (and round 5): the radio's words |
| `round_3` | `08` | Round 3 (and round 5) |
| `round_4` | `0A` | Round 4: the hive |
| `round_6_start` | `17` | Round 6's title: Nightmare in the Lab |
| `round_6` | `0B` | Round 6 |
| `special_stage` | `1C` | Special stage |
| `round_7_start` | `18` | Round 7's title: Hunt's End |
| `boss_appears` | `1F` | A boss appears (its name shown) |
| `boss` | `0F` | Boss fight (Chrysalis, round 1; Stalker, round 3) |
| `boss_2` | `10` | Boss fight (Razor Claws, round 2) |
| `boss_3` | `11` | Boss fight (round 5's drop ship) |
| `results` | `04` | A round's results (played once) |
| `continue` | `01` | Continue? |
| `qsound` | `19` | The QSound notice (played once) |
| `capcom` | `20` | Capcom's notice (played once) |
| `fanfare_1b` | `1B` | A long piece the board plays once (where is not known yet: an ending?) (played once) |
| `fanfare_03` | `03` | A short fanfare (where it plays is not known yet) (played once) |

## Battle Circuit

| File name | Number | What it is |
|---|---|---|
| `ranking` | `21` | The ranking |
| `notices` | `2E` | Capcom's and QSound's notices |
| `story` | `1A` | The story: the stolen disk and the bounty hunters |
| `demonstration_1b` | `1B` | The show's first demonstration fight, after the title |
| `player_select` | `1C` | Player select |
| `stage_1_opening` | `25` | Stage 1's opening: the ship |
| `stage_1` | `0C` | Stage 1 |
| `boss_beaten` | `1E` | A boss beaten, the stage's end |
| `between_stages` | `15` | Between the stages: the office |
| `shop` | `1F` | The shop: SELECT YOUR UPGRADE SOFT |
| `stage_2` | `01` | Stage 2: the disco |
| `demonstration_02` | `02` | A demonstration fight's (a later stage's, not heard in play yet) |
| `demonstration_08` | `08` | A demonstration fight's (a later stage's, not heard in play yet) |
| `demonstration_06` | `06` | A demonstration fight's (a later stage's, not heard in play yet) |

## Cadillacs and Dinosaurs

| File name | Number | What it is |
|---|---|---|
| `story` | `24` | Attract mode: the story, first part |
| `story_2` | `25` | Attract mode: the story, second part (played once) |
| `episode` | `00` | An episode's title and map |
| `episode_1_start` | `01` | Episode 1's opening words |
| `rooftop` | `02` | Episode 1: the top of the building |
| `mansion` | `03` | Episode 1: the mansion (and episode 2's sawmill, episode 6's start) |
| `street` | `04` | Episode 1: 47th Street (and episode 7) |
| `jungle` | `05` | Episode 2: the jungle (and episode 6) |
| `swamp` | `06` | Episode 2: the mud swamp |
| `waste_land` | `07` | Episode 3: the waste land |
| `harbour` | `09` | Episode 4's start (and episode 8's underground) |
| `indoors` | `0A` | Episode 4: indoors |
| `episode_4_later` | `0B` | Episode 4, further on |
| `grassland` | `17` | Episode 5: the grassland |
| `laboratory` | `0C` | Episode 8: the laboratory |
| `boss_words` | `20` | A boss's words before its fight |
| `boss` | `0E` | Boss fight (Vice T., episode 1) |
| `boss_2` | `0F` | Boss fight (heard in episode 2) |
| `boss_3` | `10` | Boss fight (Hogg, episode 3) |
| `boss_4` | `0D` | Boss fight (heard against Blade) |
| `results` | `18` | An episode's results (played once) |
| `drive_on` | `13` | On to the next episode (and attract mode's start) |
| `continue` | `1B` | Continue? |
| `fanfare_14` | `14` | A short fanfare (where it plays is not known yet) (played once) |
| `fanfare_1d` | `1D` | A short fanfare (where it plays is not known yet) (played once) |
| `fanfare_1e` | `1E` | A short fanfare (where it plays is not known yet) (played once) |
| `fanfare_22` | `22` | A piece the board plays once (where is not known yet) (played once) |
| `fanfare_26` | `26` | A short fanfare (where it plays is not known yet) (played once) |

## Capcom World 2

| File name | Number | What it is |
|---|---|---|
| `story` | `02` | The story |
| `name` | `17` | A name for the ranking |
| `hero` | `12` | The choice of a hero |
| `course` | `11` | The choice of a course |
| `beginner_1` | `00` | Beginner course: stage 1 |
| `beginner_2` | `01` | Beginner course: stage 2 |
| `normal_1` | `03` | Normal course: stages 1 and 2 |
| `normal_3` | `04` | Normal course: stage 3 |
| `normal_4` | `05` | Normal course: stages 4 and 5 |
| `expert_1` | `07` | Expert course: stage 1 |
| `expert_2` | `08` | Expert course: stage 2 |
| `expert_3` | `09` | Expert course: stage 3 |
| `expert_4` | `0A` | Expert course: stages 4 to 7 |
| `expert_8` | `0B` | Expert course: stage 8 |
| `expert_9` | `0C` | Expert course: stage 9 |
| `questions_beginner_1` | `46` | Beginner course: the first questions |
| `questions_beginner_2` | `47` | Beginner course: from the fifth question |
| `questions_beginner_3` | `48` | Beginner course: from the eighth question |
| `questions_normal_1` | `49` | Normal course: the first questions |
| `questions_normal_2` | `4A` | Normal course: from the fifth question |
| `questions_normal_3` | `4B` | Normal course: from the eighth question |
| `questions_expert_1` | `4C` | Expert course: the first questions |
| `questions_expert_2` | `4D` | Expert course: from the fifth question |
| `questions_expert_3` | `4E` | Expert course: from the eighth question |
| `questions_boss_1` | `4F` | A boss: the first questions |
| `questions_boss_2` | `50` | A boss: from the fifth question |
| `questions_boss_3` | `51` | A boss: from the eighth question |
| `questions_strong_1` | `52` | A strong opponent: the first questions |
| `questions_strong_2` | `53` | A strong opponent: from the fifth question |
| `questions_strong_3` | `54` | A strong opponent: from the eighth question |
| `last_vitality` | `56` | The last vitality |
| `final` | `1B` | The last battle |
| `opponent` | `0D` | An opponent |
| `meeting` | `10` | Somebody on the way |
| `won` | `0F` | A fight won |
| `points` | `18` | The points |
| `last_gate` | `1A` | Before the last battle |
| `stage_over` | `0E` | A stage crossed |
| `ending` | `19` | The ending |
| `game_over` | `16` | The end of a game |

## Captain Commando

| File name | Number | What it is |
|---|---|---|
| `player_select` | `8E` | Player Select |
| `player_chosen` | `91` | Player Chosen (played once) |
| `stage_1_start` | `80` | Stage 1 (Start) (played once) |
| `stage_1` | `81` | Stage 1 |
| `stage_1_boss` | `93` | Stage 1 (Boss) |
| `stage_2` | `82` | Stage 2 |
| `stage_2_boss` | `94` | Stage 2 (Boss) |
| `stage_3` | `83` | Stage 3 |
| `stage_3_boss` | `95` | Stage 3 (Boss) |
| `stage_4` | `84` | Stage 4 |
| `stage_4_boss` | `96` | Stage 4 (Boss) |
| `stage_4_last` | `9C` | Stage 4 (Last part) |
| `stage_5` | `85` | Stage 5 |
| `stage_5_boss` | `97` | Stage 5 (Boss) |
| `stage_6` | `86` | Stage 6 |
| `stage_6_boss` | `98` | Stage 6 (Boss) |
| `stage_7` | `87` | Stage 7 |
| `stage_7_boss` | `99` | Stage 7 (Boss) |
| `stage_8` | `88` | Stage 8 |
| `stage_8_boss` | `9A` | Stage 8 (Boss) |
| `stage_9` | `89` | Stage 9 |
| `stage_9_second` | `9B` | Stage 9 (Second part) |
| `stage_9_boss` | `9D` | Stage 9 (Boss) |
| `continue` | `8B` | Continue |
| `game_over` | `8C` | Game Over (played once) |
| `theme_8a` | `8A` | Theme 8A |
| `theme_8d` | `8D` | Theme 8D |
| `theme_8f` | `8F` | Theme 8F |
| `theme_90` | `90` | Theme 90 |
| `theme_9e` | `9E` | Theme 9E |
| `theme_9f` | `9F` | Theme 9F |

## Carrier Air Wing

| File name | Number | What it is |
|---|---|---|
| `credit` | `00` | Credit In |
| `planes` | `01` | Choice of Plane |
| `orders` | `02` | The Orders (and the Hangar) |
| `take_off` | `03` | Take-off |
| `mission_1` | `07` | Mission 1 |
| `mission_2` | `08` | Mission 2 |
| `mission_3` | `09` | Mission 3 |
| `mission_4` | `0A` | Mission 4 |
| `mission_5` | `0B` | Mission 5 |
| `mission_6` | `0C` | Mission 6 |
| `mission_7` | `0D` | Mission 7 |
| `mission_8` | `0E` | Mission 8 |
| `mission_9` | `0F` | Mission 9 |
| `mission_10` | `10` | Mission 10 |
| `boss_1` | `11` | Boss (Missions 1 and 8) |
| `boss_2` | `12` | Boss (Missions 2 and 7) |
| `boss_3` | `13` | Boss (Missions 3, 6 and 10) |
| `boss_4` | `14` | Boss (Mission 4) |
| `boss_5` | `1E` | Boss (Missions 5 and 9) |
| `mission_clear` | `05` | Mission Clear |
| `last_boss_down` | `1D` | The Last Boss Is Down |
| `all_clear` | `1B` | Mission Accomplished |
| `epilogue` | `06` | After the War |
| `ending` | `18` | Ending (and Staff) |

## Cyberbots: Fullmetal Madness

| File name | Number | What it is |
|---|---|---|
| `city` | `12` | The city and the burning city |
| `desert` | `13` | The desert, the desert at sunset and the ice cave at night |
| `space_station` | `14` | The space station |
| `town_3` | `15` | Town 3 |
| `forest` | `16` | The forest |
| `fortress` | `17` | The fortress |
| `ice_cave` | `18` | The ice cave |
| `jungle_base` | `1A` | The jungle base and the burning ruins |
| `volcano` | `1B` | The volcano |
| `space` | `1C` | Space |
| `story_fight_2` | `19` | A fight of the story (the second) |
| `story_fight_5` | `1D` | A fight of the story (the fifth) |
| `story_fight_3` | `1E` | A fight of the story (the third) |
| `story_fight_6` | `1F` | A fight of the story (the sixth) |
| `last_fight` | `32` | The last fight |
| `qsound` | `2D` | The QSound notice (played once) |
| `select` | `02` | Pilot and machine select |
| `phase` | `0B` | A round begins ("Phase 1") (played once) |
| `map` | `07` | The map before a fight |
| `story_1` | `03` | A scene of the story (1) |
| `story_2` | `04` | A scene of the story (2) |
| `story_3` | `05` | A scene of the story (3) |
| `story_4` | `06` | A scene of the story (4) |
| `story_5` | `08` | A scene of the story (5) |
| `story_6` | `34` | A scene of the story (6) |
| `ending_start` | `F1` | After the last fight |
| `ending` | `39` | Ending (Jin's) |
| `staff_roll` | `36` | Staff roll |
| `game_over` | `0F` | Game over (played once) |
| `ranking` | `0A` | Ranking |
| `attract` | `01` | Attract mode: the machines |
| `attract_machine` | `33` | Attract mode: a machine's parts |

## Darkstalkers

| File name | Number | What it is |
|---|---|---|
| `demitri` | `08` | Demitri's stage |
| `jon_talbain` | `09` | Jon Talbain's stage |
| `victor` | `0A` | Victor's stage |
| `lord_raptor` | `0B` | Lord Raptor's stage |
| `morrigan` | `0C` | Morrigan's stage |
| `anakaris` | `0D` | Anakaris's stage |
| `felicia` | `0E` | Felicia's stage |
| `bishamon` | `0F` | Bishamon's stage |
| `rikuo` | `10` | Rikuo's stage |
| `sasquatch` | `11` | Sasquatch's stage |
| `huitzil` | `12` | Huitzil's stage |
| `pyron` | `13` | Pyron's stage |
| `introduction` | `00` | The introduction and the title |
| `qsound` | `2B` | The QSound notice (played once) |
| `select` | `01` | Character select |
| `map` | `03` | The map, before the next opponent (played once) |
| `versus` | `02` | Versus (played once) |
| `winner` | `15` | Winner (played once) |
| `ranking` | `05` | The ranking (played once) |
| `ending_start` | `21` | After the last fight, before the ending |
| `ending` | `2A` | Ending (Jon Talbain's) |
| `after_ending` | `07` | After the ending |

## Dimahoo

| File name | Number | What it is |
|---|---|---|
| `title` | `D1` | The title |
| `story` | `C1` | The story (the show, after the logos) |
| `choose` | `C2` | The choice of character |
| `stage_1` | `C3` | Stage 1 |
| `stage_2` | `C4` | Stage 2 |
| `stage_3` | `C5` | Stage 3 |
| `stage_4` | `C6` | Stage 4 |
| `stage_5` | `C7` | Stage 5 |
| `stage_6` | `C8` | Stage 6 |
| `boss` | `C9` | A boss (stages 1, 3, 4 and 6) |
| `boss_2` | `CA` | Stage 2's boss |
| `boss_3` | `CC` | Stage 5's boss, and stage 6's before the last |
| `last_boss` | `CB` | The last boss |
| `stage_clear` | `CD` | A stage cleared (played once) |
| `ending` | `CE` | The ending |
| `staff` | `CF` | The staff roll |

## Dungeons & Dragons: Shadow over Mystara

| File name | Number | What it is |
|---|---|---|
| `opening` | `06` | The show's opening: the dragon's hoard |
| `player_select` | `02` | Player select |
| `stage_title` | `2A` | A stage's title and its first words (Stage 1: Descent from the Broken Lands) |
| `broken_lands` | `08` | Stage 1: the Broken Lands |
| `boss_beaten` | `03` | A boss beaten, the stage's end |
| `village` | `0E` | The village |
| `continue` | `05` | Continue? |
| `village_night` | `20` | The village at night, after a stage |
| `the_captain` | `04` | The captain's words, after the village |
| `on_the_road` | `2B` | Before the next stage (after the captain's words) |
| `dark_warrior` | `0D` | The cliff road, and the Dark Warrior |
| `stage_23` | `23` | A later stage (heard after the cliff road) |
| `fanfare_3a` | `3A` | A piece the board plays once (where is not known yet) (played once) |

## Dungeons & Dragons: Tower of Doom

| File name | Number | What it is |
|---|---|---|
| `opening` | `25` | The show's opening, under the warning and the notices (played once) |
| `player_select` | `01` | Player select |
| `inn` | `02` | The names, and the night at the inn before the journey |
| `forest_road` | `0A` | The first stage: the road through the forest |
| `boss` | `0F` | A boss fight (the first stage's, and the forest's) |
| `after_the_stage` | `1D` | After a stage: the words with those who were saved |
| `caves` | `08` | The caves (and the third demonstration) |
| `boss_2` | `11` | A boss fight (in the caves, and in two demonstrations) |
| `canyon` | `14` | The red canyon |
| `results` | `04` | A stage's results: the bonus for the time it took |
| `shop_door` | `1B` | Into the shop (played once) |
| `shop` | `06` | The shop |
| `forest` | `0B` | The deep forest |
| `demonstration_1` | `0C` | A later stage (the first demonstration) |
| `demonstration_1_later` | `10` | Further on in the first demonstration |
| `demonstration_2` | `12` | A later stage (the second demonstration) |
| `demonstration_4` | `0E` | A later stage (the fourth demonstration) |
| `continue` | `03` | Continue? |
| `game_over` | `05` | Game over (played once) |
| `fanfare_1c` | `1C` | A short piece the board plays once (where is not known yet) (played once) |

## Eco Fighters

| File name | Number | What it is |
|---|---|---|
| `logo` | `11` | The Capcom logo (played once) |
| `story` | `10` | The story |
| `briefing` | `1B` | Dr. Moly's words as a stage begins |
| `goyolk` | `1C` | Goyolk's words as stages 6 and 7 begin |
| `stage_1` | `00` | Stage 1 |
| `stage_2` | `01` | Stage 2 |
| `stage_3` | `02` | Stage 3 |
| `stage_4` | `03` | Stage 4 |
| `stage_5` | `04` | Stage 5 |
| `stage_6` | `05` | Stage 6 |
| `stage_7` | `06` | Stage 7 |
| `boss_1` | `07` | Stage 1's boss |
| `boss_2` | `08` | Stage 2's boss |
| `boss_3` | `09` | Stage 3's boss |
| `boss_4` | `0A` | Stage 4's boss |
| `boss_5` | `0B` | Stage 5's boss |
| `boss_6` | `0C` | Stage 6's boss |
| `boss_7` | `0D` | Stage 7's boss |
| `last_boss` | `0E` | The last boss |
| `last_boss_2` | `0F` | The last boss's last form |
| `stage_clear` | `17` | A stage cleared (played once) |
| `continue` | `13` | The continue, and a name entered |
| `game_over` | `14` | The game over (played once) |
| `high_scores` | `15` | The high scores |
| `ending` | `19` | The ending |
| `staff` | `1A` | The staff |

## Dynasty Wars

| File name | Number | What it is |
|---|---|---|
| `one_or_two_players` | `01` | One Player or Two |
| `heroes` | `15` | The Choice of a Hero |
| `stage_1` | `02` | Stage 1: Da Xing Shan |
| `stage_2` | `05` | Stage 2: Tie Men Sha |
| `stage_3` | `03` | Stage 3: Tong Men Gu |
| `stage_4` | `04` | Stage 4: Fan Shui Guan |
| `stage_5` | `06` | Stage 5: Hu Shou Guan |
| `stage_6` | `07` | Stage 6: Luo Yang |
| `stage_7` | `08` | Stage 7: Nong Gang Chang |
| `stage_8` | `09` | Stage 8: Tsu Hong Chang |
| `before_stage_4` | `17` | Before Stage 4 |
| `general` | `0A` | A General |
| `ambush` | `0B` | The Last General Appears (Stages 7 and 8) |
| `castle` | `0C` | In Thung Chok's Castle (Stage 8) |
| `last_battles` | `0D` | The Last Battles |
| `level_up` | `16` | A Level Up (played once) |
| `stage_clear` | `10` | Stage Clear (played once) |
| `stage_2_clear` | `1C` | Stage 2 Clear (played once) |
| `stage_3_clear` | `0E` | Stage 3 Clear (played once) |
| `victory` | `0F` | Victory (played once) |
| `continue` | `14` | Continue? |
| `game_over` | `11` | Game Over |
| `ending` | `12` | Ending |
| `staff` | `13` | Staff |
| `name` | `18` | A Name for the Ranking |
| `ranking` | `19` | The Best Score |

## Final Fight

| File name | Number | What it is |
|---|---|---|
| `opening` | `52` | Opening / Title (played once) |
| `player_select` | `55` | Player Select |
| `stage_start` | `57` | Stage Start (played once) |
| `stage_1` | `50` | Stage 1: Slum |
| `stage_1_underground` | `41` | Stage 1: Slum (Underground) |
| `stage_2` | `42` | Stage 2: Subway |
| `stage_2_ring` | `43` | Stage 2: Subway (Ring) |
| `stage_3` | `40` | Stage 3: West Side / Stage 6: Up Town |
| `bonus` | `4C` | Bonus Stage |
| `stage_4` | `48` | Stage 4: Industrial Area |
| `stage_5` | `45` | Stage 5: Bay Area |
| `boss` | `44` | Boss Theme |
| `theme_46` | `46` | Stage / Boss Theme (0x46) |
| `theme_47` | `47` | Stage / Boss Theme (0x47) |
| `final_boss` | `49` | Final Boss (Belger) |
| `stage_clear` | `51` | Stage Clear (played once) |
| `ending` | `58` | Ending |
| `continue` | `53` | Continue |
| `game_over` | `54` | Game Over (played once) |

## Forgotten Worlds

| File name | Number | What it is |
|---|---|---|
| `credit` | `00` | Credit In |
| `opening` | `01` | Opening |
| `stage_1` | `02` | Stage 1 |
| `stage_2` | `03` | Stage 2 |
| `stage_3` | `04` | Stage 3 |
| `stage_4` | `05` | Stage 4 |
| `stage_5` | `06` | Stage 5 |
| `stage_6` | `07` | Stage 6 (and Tutankhamen) |
| `stage_7` | `08` | Stage 7 |
| `stage_8` | `09` | Stage 8 |
| `stage_9` | `0A` | Stage 9 |
| `boss` | `0B` | Boss (Paramecium, Dust Dragon, Iceman) |
| `boss_2` | `0C` | Boss (God Rah, Centipede, Laidin and Whodin) |
| `god_of_war` | `0D` | God of War |
| `bios` | `0E` | Bios |
| `bonus_zenny` | `0F` | Bonus Zenny |
| `shop` | `12` | Shop |
| `ending` | `14` | Ending |
| `staff` | `10` | Staff |
| `game_over` | `13` | Game Over |

## Giga Wing

| File name | Number | What it is |
|---|---|---|
| `title` | `01` | The title |
| `medallion` | `15` | Attract mode: the Medallion's story |
| `choose` | `02` | The choice of fighter |
| `pilot_story` | `0B` | A pilot's story, before each stage |
| `stage_1` | `03` | Stage 1 |
| `stage_2` | `04` | Stage 2 |
| `stage_3` | `05` | Stage 3 |
| `stage_3_later` | `12` | Stage 3, a stretch after its start |
| `stage_4` | `06` | Stage 4 |
| `stage_5` | `07` | Stage 5 |
| `stage_6` | `08` | Stage 6: the bosses again |
| `stage_7` | `09` | Stage 7: the Medallion |
| `midboss` | `13` | A big enemy part way through a stage (stages 2, 4 and 5) |
| `boss` | `0A` | A boss |
| `stage_clear` | `14` | A stage cleared (played once) |
| `continue` | `10` | Continue and game over |

## Gulun.Pa!

| File name | Number | What it is |
|---|---|---|
| `levels_1` | `20` | Levels 1 to 19 |
| `levels_20` | `34` | Levels 20 to 39 |
| `levels_40` | `2F` | Levels 40 to 59 |
| `levels_60` | `25` | Levels 60 to 79 |
| `levels_80` | `2A` | From level 80 on |
| `nearly_full` | `2C` | The space is nearly full |
| `mode` | `3B` | The choice of a mode |
| `game_over` | `3C` | The end of a game |
| `bonus` | `3E` | The space tidied |
| `ranking` | `29` | The rankings |
| `how_to_play` | `43` | How to play |
| `name` | `3A` | A name for the ranking |
| `unused_21` | `21` | Only in the test menu: 21 |
| `unused_22` | `22` | Only in the test menu: 22 |
| `unused_23` | `23` | Only in the test menu: 23 |
| `unused_26` | `26` | Only in the test menu: 26 |
| `unused_27` | `27` | Only in the test menu: 27 |
| `unused_28` | `28` | Only in the test menu: 28 |
| `unused_2b` | `2B` | Only in the test menu: 2B |
| `unused_2d` | `2D` | Only in the test menu: 2D |
| `unused_2e` | `2E` | Only in the test menu: 2E |
| `unused_30` | `30` | Only in the test menu: 30 |
| `unused_31` | `31` | Only in the test menu: 31 |
| `unused_32` | `32` | Only in the test menu: 32 |
| `unused_33` | `33` | Only in the test menu: 33 |
| `unused_35` | `35` | Only in the test menu: 35 |
| `unused_36` | `36` | Only in the test menu: 36 |
| `unused_37` | `37` | Only in the test menu: 37 |
| `unused_38` | `38` | Only in the test menu: 38 |
| `unused_39` | `39` | Only in the test menu: 39 |
| `unused_3d` | `3D` | Only in the test menu: 3D |
| `unused_3f` | `3F` | Only in the test menu: 3F |
| `unused_44` | `44` | Only in the test menu: 44 |
| `unused_45` | `45` | Only in the test menu: 45 |

## Hyper Street Fighter II

| File name | Number | What it is |
|---|---|---|
| `ryu` | `02` | Ryu's stage |
| `honda` | `03` | E. Honda's stage |
| `blanka` | `05` | Blanka's stage |
| `guile` | `07` | Guile's stage |
| `ken` | `01` | Ken's stage |
| `chunli` | `04` | Chun-Li's stage |
| `zangief` | `06` | Zangief's stage |
| `dhalsim` | `08` | Dhalsim's stage |
| `bison` | `0C` | M. Bison's stage |
| `sagat` | `0B` | Sagat's stage |
| `balrog` | `09` | Balrog's stage |
| `vega` | `0A` | Vega's stage |
| `cammy` | `0E` | Cammy's stage |
| `thawk` | `0F` | T. Hawk's stage |
| `feilong` | `0D` | Fei Long's stage |
| `deejay` | `10` | Dee Jay's stage |
| `ryu_later` | `12` | Ryu's stage, faster (a fighter's health low) |
| `honda_later` | `13` | E. Honda's stage, faster (a fighter's health low) |
| `blanka_later` | `15` | Blanka's stage, faster (a fighter's health low) |
| `guile_later` | `17` | Guile's stage, faster (a fighter's health low) |
| `ken_later` | `11` | Ken's stage, faster (a fighter's health low) |
| `chunli_later` | `14` | Chun-Li's stage, faster (a fighter's health low) |
| `zangief_later` | `16` | Zangief's stage, faster (a fighter's health low) |
| `dhalsim_later` | `18` | Dhalsim's stage, faster (a fighter's health low) |
| `bison_later` | `1C` | M. Bison's stage, faster (a fighter's health low) |
| `sagat_later` | `1B` | Sagat's stage, faster (a fighter's health low) |
| `balrog_later` | `19` | Balrog's stage, faster (a fighter's health low) |
| `vega_later` | `1A` | Vega's stage, faster (a fighter's health low) |
| `cammy_later` | `1E` | Cammy's stage, faster (a fighter's health low) |
| `thawk_later` | `1F` | T. Hawk's stage, faster (a fighter's health low) |
| `feilong_later` | `1D` | Fei Long's stage, faster (a fighter's health low) |
| `deejay_later` | `20` | Dee Jay's stage, faster (a fighter's health low) |
| `final_fight` | `D5` | The final fight |
| `final_fight_later` | `D6` | The final fight, faster (a fighter's health low) |
| `title` | `33` | The introduction and the title (played once) |
| `qsound` | `3D` | The QSound notice (played once) |
| `player_select` | `34` | Player select |
| `versus` | `35` | Versus screen (played once) |
| `winner` | `36` | Winner (the winner's quote) (played once) |
| `continue` | `37` | Continue? (played once) |
| `ranking` | `3A` | Score ranking (played once) |
| `ryu_ending` | `23` | Ryu's ending |
| `staff_roll` | `3C` | Staff roll |

## Knights of the Round

| File name | Number | What it is |
|---|---|---|
| `credit` | `00` | Credit In |
| `player_select` | `1A` | Player Select |
| `stage_map` | `1B` | Stage Map |
| `stage_1` | `01` | Stage 1 |
| `boss_1` | `0D` | Stage 1's Boss |
| `stage_2` | `02` | Stage 2 |
| `boss_2` | `0E` | Stage 2, Part 2 (Boss) |
| `stage_3` | `03` | Stage 3 (and Stage 7, Parts 1, 3 and 5) |
| `stage_4` | `04` | Stage 4 |
| `stage_4_part_2` | `05` | Stage 4, Part 2 |
| `stage_5` | `06` | Stage 5 |
| `boss_5` | `10` | Stage 5's Boss |
| `stage_6` | `07` | Stage 6 |
| `stage_6_part_2` | `08` | Stage 6, Part 2 |
| `boss_6` | `11` | Stage 6's Boss |
| `stage_7_part_2` | `16` | Stage 7, Parts 2 and 4 (and the staff) |
| `boss_7` | `13` | Stage 7, Part 5's Boss |
| `stage_7_part_6` | `09` | Stage 7, Part 6 |
| `last_boss` | `12` | The Last Boss |
| `last_boss_beaten` | `14` | The Last Boss Beaten |
| `part_clear` | `1D` | Part Clear |
| `boss_beaten` | `1E` | Boss Beaten |
| `stage_clear` | `0B` | Stage Clear |
| `ending` | `0A` | Ending |
| `ending_2` | `18` | Ending 2 |
| `name_entry` | `19` | Name Entry |
| `ranking` | `1C` | Ranking |
| `theme_0c` | `0C` | Theme 0C |
| `theme_0f` | `0F` | Theme 0F |
| `theme_15` | `15` | Theme 15 |
| `theme_17` | `17` | Theme 17 |

## Magic Sword

| File name | Number | What it is |
|---|---|---|
| `ending` | `00` | The Wizard's Words (and the Ending) |
| `way_to_the_tower` | `02` | The Way to the Tower |
| `floor_1` | `03` | Floor 1 |
| `floor_2` | `0F` | Floor 2 (and most of the others) |
| `floor_3` | `0D` | Floor 3 (and 7, 19, 22, 39, 42, 46 and 48) |
| `floor_6` | `04` | Floor 6 (and 9 and 20) |
| `floor_11` | `0E` | Floor 11 (and 28, 31 and 33) |
| `floor_14` | `05` | Floor 14 (and 17) |
| `floor_26` | `06` | Floor 26 (and 30, 32 and 34) |
| `floor_38` | `07` | Floor 38 (and 41, 43 and 45) |
| `floor_50` | `10` | Floor 50 |
| `boss_appears` | `16` | A Boss Appears |
| `boss_chimera` | `09` | Boss: the Chimera (the Tower's Gate, Floors 12 and 49) |
| `boss_dragon` | `08` | Boss: the Dragon (Floors 4 and 17) |
| `boss_floor_24` | `0A` | Boss: Floor 24 |
| `boss_floor_36` | `0B` | Boss: Floor 36 |
| `boss_drokmar` | `0C` | Boss: Drokmar |
| `boss_beaten` | `17` | Boss Beaten (played once) |
| `into_the_tower` | `11` | Into the Tower (and Evil Vanquished) |
| `orb_broken` | `1B` | The Black Orb Broken |
| `staff` | `12` | Staff |
| `game_over` | `14` | Game Over (played once) |
| `ranking` | `13` | Enter Your Name |

## Marvel Super Heroes

| File name | Number | What it is |
|---|---|---|
| `spiderman` | `09` | Spider-Man's theme |
| `captain_america` | `0A` | Captain America's theme |
| `hulk` | `0B` | Hulk's theme |
| `iron_man` | `0C` | Iron Man's theme |
| `wolverine` | `0D` | Wolverine's theme |
| `psylocke` | `0E` | Psylocke's theme |
| `blackheart` | `0F` | Blackheart's theme |
| `shuma_gorath` | `10` | Shuma-Gorath's theme |
| `juggernaut` | `11` | Juggernaut's theme |
| `magneto` | `12` | Magneto's theme |
| `doom` | `13` | Dr. Doom's theme |
| `thanos` | `14` | Thanos's theme |
| `qsound` | `2F` | The QSound logo (played once) |
| `rankings` | `07` | The rankings |
| `opening` | `01` | The opening |
| `player_select` | `02` | Player select |
| `next_opponent` | `08` | The next opponent (played once) |
| `versus` | `04` | Before each fight (played once) |
| `winner` | `1E` | Winner |
| `before_thanos` | `2B` | Before Thanos |
| `ending` | `2E` | Ending |
| `game_over` | `06` | Game over (played once) |

## Marvel Super Heroes vs. Street Fighter

| File name | Number | What it is |
|---|---|---|
| `apocalypse` | `0C` | Apocalypse's theme |
| `cyclops` | `0D` | Cyclops's theme |
| `captain_america` | `0E` | Captain America's theme |
| `hulk` | `0F` | Hulk's theme |
| `wolverine` | `10` | Wolverine's theme |
| `shuma_gorath` | `11` | Shuma-Gorath's theme |
| `omega_red` | `12` | Omega Red's theme |
| `spiderman` | `13` | Spider-Man's theme |
| `blackheart` | `14` | Blackheart's theme |
| `ryu` | `15` | Ryu's theme |
| `ken` | `16` | Ken's theme |
| `chunli` | `17` | Chun-Li's theme |
| `dhalsim` | `18` | Dhalsim's theme |
| `zangief` | `19` | Zangief's theme |
| `bison` | `1A` | M. Bison's theme |
| `akuma` | `1B` | Akuma's theme |
| `sakura` | `1C` | Sakura's theme |
| `dan` | `1E` | Dan's theme |
| `cyber_akuma` | `1F` | Cyber-Akuma's theme |
| `qsound` | `07` | The QSound logo (played once) |
| `opening` | `01` | The opening |
| `player_select` | `02` | Player select |
| `next_stage` | `04` | Before each stage |
| `winner` | `05` | Winner (played once) |
| `warning` | `0B` | Before the last fights |
| `last_win` | `32` | After the last fight (played once) |
| `ending` | `24` | Ending |
| `staff_roll` | `20` | Staff roll |
| `game_over` | `0A` | Game over |

## Marvel vs. Capcom

| File name | Number | What it is |
|---|---|---|
| `onslaught` | `0C` | Onslaught's theme |
| `war_machine` | `0D` | War Machine's theme |
| `captain_america` | `0E` | Captain America's theme |
| `hulk` | `0F` | Hulk's theme |
| `wolverine` | `10` | Wolverine's theme |
| `gambit` | `11` | Gambit's theme |
| `venom` | `12` | Venom's theme |
| `spiderman` | `13` | Spider-Man's theme |
| `roll` | `14` | Roll's theme |
| `ryu` | `15` | Ryu's theme |
| `captain_commando` | `16` | Captain Commando's theme |
| `chunli` | `17` | Chun-Li's theme |
| `jin` | `18` | Jin's theme |
| `zangief` | `19` | Zangief's theme |
| `strider` | `1A` | Strider Hiryu's theme |
| `morrigan` | `1B` | Morrigan's theme |
| `megaman` | `1C` | Mega Man's theme |
| `qsound` | `07` | The QSound logo (played once) |
| `opening` | `01` | The opening |
| `player_select` | `02` | Player select |
| `next_stage` | `04` | Before each stage |
| `winner` | `05` | Winner (played once) |
| `warning` | `0B` | Before Onslaught |
| `last_win` | `2E` | After Onslaught |
| `ending` | `20` | Ending |
| `staff_roll` | `1D` | Staff roll |
| `game_over` | `0A` | Game over |
| `rankings` | `2F` | The rankings |

## Nemo

| File name | Number | What it is |
|---|---|---|
| `story` | `00` | The Story |
| `stage_1` | `03` | Stage 1: King Morpheus |
| `stage_1_boss` | `0A` | Stage 1's Boss |
| `stage_2` | `01` | Stage 2: Slumber Land |
| `stage_2_boss` | `1C` | Stage 2's Boss |
| `stage_3` | `05` | Stage 3: Big Balloon |
| `stage_3_boss` | `0C` | Stage 3's Boss |
| `stage_4` | `06` | Stage 4: Police Station |
| `cells` | `65` | The Cells (Stage 4) |
| `stage_4_boss` | `0D` | Stage 4's Boss |
| `nightmare_gate` | `14` | The Gate of Nightmare Land |
| `stage_5` | `07` | Stage 5: Nightmare Land |
| `ground_shakes` | `6E` | The Ground Shakes (Stage 5) |
| `stage_5_boss` | `0E` | Stage 5's Boss |
| `stage_6` | `08` | Stage 6: Nightmare Castle |
| `stage_6_boss` | `0F` | Stage 6's Boss |
| `stage_7` | `09` | Stage 7: Nightmare King |
| `last_boss` | `10` | The Nightmare King |
| `stage_clear` | `16` | Stage Clear (played once) |
| `ending` | `5D` | Ending |
| `awake` | `5C` | Awake |
| `name` | `19` | A Name for the Ranking |
| `name_done` | `18` | The Name Given (played once) |

## Mega Twins

| File name | Number | What it is |
|---|---|---|
| `world_map` | `00` | Your Name (and the World Map) |
| `round_1` | `02` | Round 1: the Earth |
| `round_2` | `03` | Round 2: the Heavens |
| `round_3` | `04` | Round 3: the Sea |
| `monster_castle` | `05` | Monster Castle Appears |
| `round_4_map` | `19` | Round 4: the Map |
| `round_4_1` | `06` | Round 4, Stage 1: Discovery of Monster Castle |
| `round_4_2` | `07` | Round 4, Stage 2: Invasion of Monster Castle |
| `round_4_3` | `08` | Round 4, Stage 3: Monster Castle's Dungeon |
| `round_4_4` | `09` | Round 4, Stage 4: into the Sky |
| `round_4_5` | `0A` | Round 4, Stage 5: Top of Monster Castle |
| `round_5` | `0B` | Round 5: Escape to Paradise |
| `boss` | `0D` | Boss |
| `boss_wind_and_thunder` | `1E` | Boss: Wind and Thunder (Round 2) |
| `boss_clown` | `0F` | Boss: the Clown |
| `tower_in_the_sky` | `10` | The Tower in the Heavens (Round 2) |
| `boss_beaten` | `16` | Boss Beaten (played once) |
| `sea_palace` | `1C` | The Palace under the Sea (Round 3) (played once) |
| `round_clear` | `0E` | Round Clear (played once) |
| `down` | `1A` | A Twin Is Down (played once) |
| `continue` | `12` | Continue? |
| `epilogue` | `18` | Epilogue |
| `staff` | `1F` | Staff |
| `ending` | `11` | The End |
| `ranking` | `13` | Your Ranking |

## Mega Man: The Power Battle

| File name | Number | What it is |
|---|---|---|
| `opening` | `01` | Opening |
| `player_select` | `02` | Player Select |
| `boss_select_1` | `03` | Boss Select (Course 1) |
| `boss_select_2` | `04` | Boss Select (Course 2) |
| `boss_select_3` | `05` | Boss Select (Course 3) |
| `versus` | `06` | Versus |
| `guts_man` | `0F` | Guts Man (and Dust Man) |
| `wood_man` | `0D` | Wood Man (and Plant Man) |
| `heat_man` | `11` | Heat Man (and Gyro Man) |
| `cut_man` | `0E` | Cut Man (and Magnet Man) |
| `ice_man` | `16` | Ice Man |
| `crash_man` | `0C` | Crash Man (and Napalm Man) |
| `gemini_man` | `10` | Gemini Man (and Freeze Man) |
| `turbo_man` | `12` | Turbo Man |
| `slash_man` | `13` | Slash Man |
| `cloud_man` | `17` | Cloud Man |
| `shade_man` | `14` | Shade Man |
| `junk_man` | `15` | Junk Man |
| `wily_castle` | `09` | Wily's Castle |
| `yellow_devil` | `18` | Yellow Devil and VAN Pookin |
| `van_pookin` | `1F` | VAN Pookin (one time in sixteen) |
| `dr_wily` | `19` | Dr. Wily |
| `boss_beaten` | `07` | Boss Beaten |
| `dr_wily_beaten` | `1A` | Dr. Wily Beaten |
| `ending_mega_man` | `1B` | Mega Man's Ending |
| `ending_proto_man` | `1C` | Proto Man's Ending |
| `ending_bass` | `1D` | Bass's Ending |
| `staff` | `1E` | Staff |
| `new_weapon` | `08` | New Weapon (and the Ranking) |
| `continue` | `0A` | Continue |
| `game_over` | `0B` | Game Over |

## Mega Man: The Power Battle (CPS-2)

The same songs as [Mega Man: The Power Battle](#mega-man-the-power-battle).

## Mega Man 2: The Power Fighters

| File name | Number | What it is |
|---|---|---|
| `notice` | `2A` | The show's start, with QSound's notice (played once) |
| `story` | `01` | The story and the title |
| `high_scores` | `02` | The high scores |
| `player_select` | `03` | The choice of character, and of the story |
| `boss_select` | `04` | The choice of boss |
| `versus` | `05` | The versus picture (played once) |
| `shadow_man` | `1A` | Shadow Man |
| `plant_man` | `0E` | Plant Man |
| `gyro_man` | `11` | Gyro Man |
| `centaur_man` | `1D` | Centaur Man |
| `bubble_man` | `16` | Bubble Man |
| `heat_man` | `19` | Heat Man |
| `mad_grinder` | `20` | Mad Grinder |
| `cut_man` | `14` | Cut Man |
| `stone_man` | `1E` | Stone Man |
| `shade_man` | `13` | Shade Man |
| `elec_man` | `15` | Elec Man |
| `elec_man_2` | `2F` | Elec Man, now and then in place of his own |
| `dive_man` | `1B` | Dive Man |
| `slash_man` | `12` | Slash Man |
| `yellow_devil` | `1F` | Yellow Devil |
| `guts_man` | `0F` | Guts Man |
| `pharaoh_man` | `1C` | Pharaoh Man |
| `air_man` | `17` | Air Man |
| `quick_man` | `18` | Quick Man |
| `gemini_man` | `10` | Gemini Man |
| `napalm_man` | `0D` | Napalm Man |
| `mech_dragon` | `21` | Mech Dragon |
| `castle` | `0A` | On the way to Wily's castle |
| `wily_machine` | `22` | Wily Machine |
| `wily_capsule` | `23` | Dr. Wily in his capsule |
| `boss_beaten` | `06` | A boss beaten (played once) |
| `visit` | `09` | Somebody comes after a fight |
| `visit_2` | `08` | Somebody comes after a fight (another tune) |
| `new_weapon` | `07` | A new weapon (played once) |
| `continue` | `0B` | The continue |
| `game_over` | `0C` | The game over, and a name entered |
| `castle_falls` | `28` | Wily's castle falls (played once) |
| `ending_mega_man` | `24` | Mega Man's ending |
| `ending_proto_man` | `25` | Proto Man's ending, and his staff |
| `ending_bass` | `26` | Bass's ending |
| `ending_duo` | `27` | Duo's ending |
| `staff_mega_man` | `29` | The staff, for Mega Man |
| `staff_bass` | `2D` | The staff, for Bass |
| `staff_duo` | `2E` | The staff, for Duo |

## Mighty! Pang

| File name | Number | What it is |
|---|---|---|
| `title` | `00` | The Title |
| `mode_select` | `0E` | Mode Select |
| `world_map` | `1E` | The World Map (and How to Play) |
| `himeji_castle` | `16` | Himeji Castle (and Himalaya, Mont-St-Michel and Quebec) |
| `great_wall` | `0F` | The Great Wall |
| `ayers_rock` | `17` | Ayers Rock (and Arctic Circle and Big Ben) |
| `angkor_wat` | `10` | Angkor Wat |
| `kremlin` | `11` | Kremlin |
| `kilimanjaro` | `12` | Kilimanjaro (and Sahara) |
| `abu_simbel` | `13` | Abu Simbel |
| `santorini` | `14` | Santorini (and Colosseo) |
| `neuschwanstein` | `15` | Neuschwanstein (and Amsterdam) |
| `amazon` | `1A` | The Amazon (and Angel Fall and Mayan Ruin) |
| `monument_valley` | `18` | Monument Valley |
| `statue_of_liberty` | `19` | The Statue of Liberty |
| `bonus_stage` | `1B` | Bonus Stage |
| `hurry_up` | `07` | Hurry Up |
| `last_seconds` | `02` | The Last Seconds |
| `stage_clear` | `09` | Stage Clear (played once) |
| `tour_clear` | `0A` | The Tour Is Over |
| `ending` | `0B` | Ending (Tour and Expert) |
| `ending_panic` | `0C` | Ending (Panic) |
| `continue` | `05` | Continue |
| `name_entry` | `03` | Enter Your Name |
| `game_over` | `04` | Game Over (played once) |
| `ranking` | `0D` | The Rankings |

## Mercs

| File name | Number | What it is |
|---|---|---|
| `mission_1` | `02` | Mission 1 |
| `mission_2` | `03` | Mission 2 |
| `mission_3` | `04` | Mission 3 |
| `mission_4` | `05` | Mission 4 |
| `mission_5` | `06` | Mission 5 |
| `mission_6` | `07` | Mission 6 |
| `mission_7` | `0F` | Mission 7 (and Mission 3's last part) |
| `boss` | `08` | Boss |
| `boss_2` | `09` | Boss 2 |
| `mission_clear` | `0E` | Mission Clear (played once) |
| `game_over` | `0D` | Game Over (played once) |
| `best_fighters` | `0A` | Best Fighters |
| `theme_00` | `00` | Theme 00 |
| `theme_01` | `01` | Theme 01 |
| `theme_0b` | `0B` | Theme 0B |
| `theme_0c` | `0C` | Theme 0C |
| `theme_10` | `10` | Theme 10 |
| `theme_11` | `11` | Theme 11 |
| `theme_12` | `12` | Theme 12 |

## Night Warriors

| File name | Number | What it is |
|---|---|---|
| `demitri` | `08` | Demitri's stage |
| `jon_talbain` | `09` | Jon Talbain's stage |
| `victor` | `0A` | Victor's stage |
| `lord_raptor` | `0B` | Lord Raptor's stage |
| `morrigan` | `0C` | Morrigan's stage |
| `anakaris` | `0D` | Anakaris's stage |
| `felicia` | `0E` | Felicia's stage |
| `bishamon` | `0F` | Bishamon's stage |
| `rikuo` | `10` | Rikuo's stage |
| `sasquatch` | `11` | Sasquatch's stage |
| `huitzil` | `12` | Huitzil's stage |
| `pyron` | `13` | Pyron's stage |
| `hsien_ko` | `3EC` | Hsien-Ko's stage |
| `donovan` | `3ED` | Donovan's stage |
| `qsound` | `2B` | The QSound notice (played once) |
| `introduction` | `01` | The introduction and the title |
| `ranking` | `05` | The Best 5 ranking (played once) |
| `select` | `03` | Character select |
| `next_opponent` | `2F` | The next opponent chosen (played once) |
| `versus` | `02` | Versus (played once) |
| `winner` | `17` | Winner (played once) |
| `ending_start` | `23` | After the last fight, before the ending |
| `ending` | `3F5` | Ending (Lord Raptor's) |
| `staff_roll` | `2A` | Staff roll |

## Pang! 3

| File name | Number | What it is |
|---|---|---|
| `stage_a` | `11` | The Stages: Rousseau, Monet, Renoir, Ingres |
| `stage_b` | `13` | The Stages: Munch, the Orient, Modigliani, Mona Lisa |
| `stage_c` | `12` | The Stages: Hokusai, Tutankhamen, Michelangelo, La Venus du Milo |
| `stage_d` | `14` | The Stages: Van Gogh, Millet, Lautrec, La Nascita di Venere, Sharaku |
| `last_stage` | `08` | The Last Stage |
| `panic` | `03` | Panic |
| `panic_crowded` | `04` | Panic, Ten Balloons or More |
| `panic_last` | `05` | Panic, Its Last Level |
| `hints` | `10` | The Beginner's Hints |
| `stage_clear` | `0D` | Stage Clear |
| `continue` | `09` | Continue? |
| `name` | `0A` | A Name for the Ranking |
| `ending` | `15` | Ending |
| `staff` | `0C` | Staff |

## Pnickies

| File name | Number | What it is |
|---|---|---|
| `one_player` | `28` | One player, or two side by side |
| `versus` | `25` | Against each other |
| `all_clear` | `42` | Level 100: all clear |
| `results` | `43` | The results |
| `bottle_full` | `40` | The bottle is full (played once) |
| `game_over` | `47` | Game over (played once) |
| `versus_won` | `4B` | A game won against the other (played once) |
| `unused_20` | `20` | Only in the test menu: 20 |
| `unused_21` | `21` | Only in the test menu: 21 |
| `unused_22` | `22` | Only in the test menu: 22 |
| `unused_23` | `23` | Only in the test menu: 23 |
| `unused_24` | `24` | Only in the test menu: 24 |
| `unused_26` | `26` | Only in the test menu: 26 |
| `unused_27` | `27` | Only in the test menu: 27 |
| `unused_29` | `29` | Only in the test menu: 29 |
| `unused_2a` | `2A` | Only in the test menu: 2A |
| `unused_2b` | `2B` | Only in the test menu: 2B |
| `unused_2c` | `2C` | Only in the test menu: 2C |
| `unused_2d` | `2D` | Only in the test menu: 2D |
| `unused_2e` | `2E` | Only in the test menu: 2E |
| `unused_2f` | `2F` | Only in the test menu: 2F |
| `unused_30` | `30` | Only in the test menu: 30 |
| `unused_31` | `31` | Only in the test menu: 31 |
| `unused_32` | `32` | Only in the test menu: 32 |
| `unused_33` | `33` | Only in the test menu: 33 |
| `unused_34` | `34` | Only in the test menu: 34 |
| `unused_35` | `35` | Only in the test menu: 35 |
| `unused_36` | `36` | Only in the test menu: 36 |
| `unused_37` | `37` | Only in the test menu: 37 |
| `unused_38` | `38` | Only in the test menu: 38 |
| `unused_39` | `39` | Only in the test menu: 39 |
| `unused_3a` | `3A` | Only in the test menu: 3A |
| `unused_3b` | `3B` | Only in the test menu: 3B |
| `unused_3c` | `3C` | Only in the test menu: 3C |
| `unused_3d` | `3D` | Only in the test menu: 3D |
| `unused_3e` | `3E` | Only in the test menu: 3E (played once) |
| `unused_3f` | `3F` | Only in the test menu: 3F (played once) |
| `unused_41` | `41` | Only in the test menu: 41 |
| `unused_44` | `44` | Only in the test menu: 44 |
| `unused_45` | `45` | Only in the test menu: 45 |
| `unused_46` | `46` | Only in the test menu: 46 (played once) |
| `unused_48` | `48` | Only in the test menu: 48 (played once) |
| `unused_49` | `49` | Only in the test menu: 49 |
| `unused_4a` | `4A` | Only in the test menu: 4A (played once) |

## Progear

| File name | Number | What it is |
|---|---|---|
| `title` | `0E` | The title (and the show; it comes back after a game over) |
| `choose` | `03` | The choice of pilot and gunner |
| `stage_1` | `04` | Stage 1 |
| `stage_2` | `05` | Stage 2 |
| `stage_3` | `06` | Stage 3 |
| `stage_4` | `07` | Stage 4 |
| `stage_5` | `08` | Stage 5 |
| `boss` | `02` | A boss (stages 1 to 4) |
| `last_boss` | `0C` | The last boss (stage 5) |
| `stage_clear` | `09` | A stage cleared (played once) |

## Progear Japan

The same songs as [Progear](#progear).

## Quiz & Dragons

| File name | Number | What it is |
|---|---|---|
| `story` | `49` | The Story |
| `title` | `48` | Title |
| `heroes` | `4A` | Four Brave Adventurers |
| `select` | `20` | Select Your Character |
| `map` | `21` | The Map |
| `woods_of_legend` | `22` | Stage 1: Woods of Legend |
| `the_flatfield` | `23` | Stage 2: The Flatfield |
| `beast_mountain` | `24` | Stage 2: Beast Mountain |
| `chateau_of_avalon` | `25` | Stage 3: Chateau of Avalon |
| `fairy_lake` | `26` | Stage 4: Fairy Lake |
| `midnight_forest` | `27` | Stage 5: Midnight Forest |
| `destroyed_town` | `28` | Stage 5: Destroyed Town |
| `dungeon` | `29` | Stage 6: Dungeon |
| `gordians_palace` | `2A` | Stage 7: Gordian's Palace |
| `prepare` | `3D` | Prepare For an Opponent |
| `prepare_boss` | `3E` | Prepare For a Stage's Last Opponent |
| `prepare_gordian` | `3F` | Prepare For Gordian |
| `prepare_elf` | `40` | Prepare For the Elf (and the Inn) |
| `battle_1` | `2B` | Weak Opponent |
| `battle_1_from_6` | `2C` | Weak Opponent (from the Sixth Question) |
| `battle_1_from_11` | `2D` | Weak Opponent (from the Eleventh) |
| `battle_2` | `2E` | Opponent |
| `battle_2_from_6` | `2F` | Opponent (from the Sixth Question) |
| `battle_2_from_11` | `30` | Opponent (from the Eleventh) |
| `battle_3` | `31` | Strong Opponent |
| `battle_3_from_6` | `32` | Strong Opponent (from the Sixth Question) |
| `battle_3_from_11` | `33` | Strong Opponent (from the Eleventh) |
| `boss` | `34` | A Stage's Last Opponent |
| `boss_from_6` | `35` | A Stage's Last Opponent (from the Sixth Question) |
| `boss_from_11` | `36` | A Stage's Last Opponent (from the Eleventh) |
| `gordian` | `37` | Gordian |
| `gordian_from_6` | `38` | Gordian (from the Sixth Question) |
| `gordian_from_11` | `39` | Gordian (from the Eleventh) |
| `last_vitality` | `3A` | The Last of the Vitality |
| `elf` | `3B` | The Elf (and the Inn) |
| `category` | `45` | Category Select Chance |
| `point_clear` | `4B` | Point Clear |
| `stage_clear` | `3C` | Stage Clear (and Treasure) |
| `continue` | `44` | Continue? |
| `game_over` | `47` | Game Over |
| `ending` | `41` | Ending |
| `name_entry` | `42` | Name Entry |
| `ranking` | `43` | Ranking |

## Quiz Nanairo Dreams

| File name | Number | What it is |
|---|---|---|
| `capcom` | `2E` | The first notices |
| `story_1` | `24` | The show: the story, its beginning |
| `story_2` | `25` | The show: the story, its end |
| `ranking` | `2A` | The ranking |
| `fairy` | `0A` | The fairy |
| `name` | `0C` | A new player's name |
| `board_spring` | `0D` | The board, April to June |
| `board_summer` | `20` | The board, July to September |
| `megumi` | `01` | Megumi Morinaga |
| `kumiko` | `02` | Kumiko Ezaki |
| `emi` | `03` | Emi Sakuma |
| `saki` | `04` | Saki Kanebo |
| `mayumi` | `05` | Mayumi Tohato |
| `momoko` | `06` | Momoko Fujiya |
| `charlotte` | `07` | Charlotte |
| `comic` | `08` | Somebody else in town |
| `demon` | `0B` | The demon |
| `hearts` | `12` | Whose heart do you want to know? |
| `month` | `11` | A new month |
| `scene_13` | `13` | Scenes with Kumiko |
| `scene_19` | `19` | A scene with Kumiko |
| `scene_16` | `16` | A scene with Momoko |
| `scene_1c` | `1C` | Scenes with Momoko and Megumi |
| `scene_14` | `14` | Scenes with Charlotte: 14 |
| `scene_1e` | `1E` | Scenes with Charlotte: 1E |
| `scene_1f` | `1F` | Scenes with Charlotte: 1F |
| `scene_18` | `18` | Scenes with Saki |
| `scene_15` | `15` | Scenes with Mayumi and Megumi |
| `scene_1d` | `1D` | A scene with Mayumi |
| `scene_17` | `17` | Scenes with Kumiko and Momoko |
| `scene_1a` | `1A` | Scenes with several of them |
| `danger` | `1B` | Danger |
| `heroine` | `23` | The masked heroine |
| `demon_king_1` | `21` | The demon king |
| `demon_king_2` | `22` | The demon king's true shape |
| `staff` | `2D` | The staff, after a happy ending |
| `ending_megumi` | `2B` | Megumi's ending |
| `ending` | `2C` | The others' endings, and the staff |
| `continue` | `0F` | Continue? |
| `game_over` | `10` | The end of a game |

## Puzz Loop 2

| File name | Number | What it is |
|---|---|---|
| `opening` | `1A` | The Opening |
| `title` | `16` | The Title |
| `mode_select` | `01` | Mode Select (and the choice of a course) |
| `ready` | `18` | Ready (played once) |
| `play_1` | `06` | A Stage, the first of its two tunes (the game draws which) |
| `play_2` | `0B` | A Stage, the second of its two tunes |
| `danger` | `0F` | The Balls Are Near the Middle |
| `stage_clear` | `12` | Stage Clear (and a target reached, and a match won) (played once) |
| `round_over` | `10` | A Round of Versus Won (played once) |
| `all_clear` | `17` | The Last Stage Clear (played once) |
| `ending` | `15` | The Ending |
| `continue` | `0E` | Continue? |
| `result` | `13` | The Result |
| `name_entry` | `14` | Name Entry |
| `game_over` | `11` | Game Over (played once) |
| `ranking` | `02` | The Ranking |

## Street Fighter Alpha

| File name | Number | What it is |
|---|---|---|
| `ryu` | `01` | Ryu's theme |
| `ken` | `02` | Ken's theme |
| `chunli` | `03` | Chun-Li's theme |
| `sagat` | `04` | Sagat's theme |
| `sodom` | `05` | Sodom's theme |
| `adon` | `06` | Adon's theme |
| `birdie` | `07` | Birdie's theme |
| `guy` | `08` | Guy's theme |
| `charlie` | `09` | Charlie's theme |
| `rose` | `0A` | Rose's theme |
| `akuma` | `0B` | Akuma's theme |
| `bison` | `0C` | M. Bison's theme |
| `dan` | `32` | Dan's theme |
| `qsound` | `22` | The QSound notice (played once) |
| `attract` | `0D` | The introduction (and its demonstration fights) (played once) |
| `player_select` | `0E` | Player select |
| `versus` | `0F` | Versus screen (played once) |
| `winner` | `10` | Winner (the winner's quote) (played once) |
| `challenger` | `12` | Here comes a new challenger (played once) |
| `continue` | `11` | Continue? |
| `game_over` | `13` | Game over (played once) |
| `ranking` | `24` | Score ranking (played once) |
## Three Wonders

| File name | Number | What it is |
|---|---|---|
| `title` | `2F` | Three Wonders |
| `select` | `E6` | The Choice of a Game |
| `wanderers_1` | `20` | Midnight Wanderers: Stage 1 |
| `wanderers_1_golem` | `22` | Midnight Wanderers: Golem Wood (Stage 1) |
| `wanderers_1_caves` | `23` | Midnight Wanderers: The Caves (Stage 1) |
| `wanderers_2` | `25` | Midnight Wanderers: Stage 2 |
| `wanderers_2_boss` | `26` | Midnight Wanderers: Stage 2's Boss |
| `wanderers_3` | `27` | Midnight Wanderers: Stage 3 |
| `wanderers_3_dumpty` | `28` | Midnight Wanderers: Dumpty (Stage 3) |
| `wanderers_boss` | `29` | Midnight Wanderers: A Boss (Stages 3 and 5) |
| `wanderers_4` | `2A` | Midnight Wanderers: Stage 4 |
| `wanderers_5` | `2C` | Midnight Wanderers: Stage 5 |
| `wanderers_5_boss` | `2D` | Midnight Wanderers: The Last Boss |
| `wanderers_clear` | `30` | Midnight Wanderers: Stage Clear (played once) |
| `wanderers_ending` | `32` | Midnight Wanderers: Ending |
| `wanderers_name` | `2E` | Midnight Wanderers: A Name for the Ranking |
| `chariot_1` | `35` | Chariot: Stage 1 |
| `chariot_2` | `36` | Chariot: Stage 2 |
| `chariot_3` | `37` | Chariot: Stage 3 |
| `chariot_4` | `38` | Chariot: Stage 4 |
| `chariot_5` | `39` | Chariot: Stage 5 |
| `chariot_6` | `E4` | Chariot: Stage 6 |
| `chariot_7` | `E5` | Chariot: Stage 7 |
| `chariot_midway` | `34` | Chariot: The Enemy Midway |
| `chariot_1_boss` | `3A` | Chariot: Stage 1's Boss |
| `chariot_2_boss` | `3B` | Chariot: Stage 2's Boss |
| `chariot_3_boss` | `3C` | Chariot: Stage 3's Boss |
| `chariot_4_boss` | `3D` | Chariot: Stage 4's Boss |
| `chariot_5_boss` | `C8` | Chariot: Stage 5's Boss |
| `chariot_6_boss` | `2B` | Chariot: Stage 6's Boss |
| `chariot_7_boss` | `C4` | Chariot: Stage 7's Boss |
| `chariot_clear` | `C2` | Chariot: Stage Clear (played once) |
| `chariot_ending` | `33` | Chariot: Ending |
| `chariot_name` | `C7` | Chariot: A Name for the Ranking |
| `dont_pull_1` | `40` | Don't Pull: Rounds 1, 5, 9 and so on |
| `dont_pull_2` | `41` | Don't Pull: Rounds 2, 6, 10 and so on |
| `dont_pull_3` | `42` | Don't Pull: Rounds 3, 7, 11 and so on |
| `dont_pull_4` | `43` | Don't Pull: Rounds 4, 8, 12 and so on |
| `dont_pull_start` | `7B` | Don't Pull: A Round Begins (played once) |
| `dont_pull_time` | `5D` | Don't Pull: Time Over (played once) |
| `dont_pull_ending` | `3E` | Don't Pull: Ending |

| `ryu_ending` | `15` | Ryu's ending |
| `ken_ending` | `16` | Ken's ending |
| `chunli_ending` | `17` | Chun-Li's ending (and its staff roll) (played once) |
| `sagat_ending` | `18` | Sagat's ending |
| `sodom_ending` | `19` | Sodom's ending |
| `adon_ending` | `1A` | Adon's ending |
| `birdie_ending` | `1B` | Birdie's ending |
| `guy_ending` | `1C` | Guy's ending |
| `charlie_ending` | `1D` | Charlie's ending |
| `rose_ending` | `1E` | Rose's ending |
| `akuma_ending` | `1F` | Akuma's ending |
| `bison_ending` | `20` | M. Bison's ending |
| `dan_ending` | `33` | Dan's ending |
| `staff_roll_a` | `21` | Staff roll (after Ryu's, Akuma's, Charlie's, Guy's, Rose's, M. Bison's and Sagat's endings) |
| `staff_roll_b` | `31` | Staff roll (after Ken's, Adon's, Sodom's, Birdie's and Dan's endings) |

## Street Fighter Alpha 2

| File name | Number | What it is |
|---|---|---|
| `ryu` | `01` | Ryu's theme |
| `ken` | `02` | Ken's theme |
| `chunli` | `03` | Chun-Li's theme |
| `sagat` | `04` | Sagat's theme |
| `sodom` | `05` | Sodom's theme |
| `adon` | `06` | Adon's theme |
| `birdie` | `07` | Birdie's theme |
| `guy` | `08` | Guy's theme |
| `charlie` | `09` | Charlie's theme |
| `rose` | `0A` | Rose's theme |
| `akuma` | `0B` | Akuma's theme |
| `bison` | `0C` | M. Bison's theme |
| `dan` | `0D` | Dan's theme |
| `dhalsim` | `0E` | Dhalsim's theme |
| `zangief` | `0F` | Zangief's theme |
| `gen` | `10` | Gen's theme |
| `rolento` | `11` | Rolento's theme |
| `sakura` | `12` | Sakura's theme |
| `title` | `3E` | Title (with the QSound logo) (played once) |
| `attract` | `13` | The attract mode's introduction of the fighters (played once) |
| `player_select` | `14` | Player select |
| `versus` | `15` | Versus screen (played once) |
| `winner` | `16` | Winner (the winner's quote) (played once) |
| `continue` | `17` | Continue? |
| `challenger` | `18` | Here comes a new challenger (played once) |
| `game_over` | `19` | Game over (played once) |
| `fanfare_1a` | `1A` | A short fanfare (where it plays is not known yet) (played once) |
| `ranking` | `1B` | Score ranking (played once) |
| `rival` | `34` | Before the last fight (the rival's words) |
| `sagat_final` | `35` | Sagat's last fight |
| `ryu_ending` | `1C` | Ryu's ending (played once) |
| `ryu_ending_2` | `1D` | Ryu's ending, second part |
| `ken_ending` | `1E` | Ken's ending |
| `chunli_ending` | `1F` | Chun-Li's ending |
| `sagat_ending` | `3A` | Sagat's ending |
| `sagat_ending_2` | `20` | Sagat's ending, second part (played once) |
| `sodom_ending` | `21` | Sodom's ending |
| `adon_ending` | `22` | Adon's ending |
| `adon_ending_2` | `23` | Adon's ending, second part |
| `birdie_ending` | `24` | Birdie's ending |
| `guy_ending` | `25` | Guy's ending (played once) |
| `charlie_ending` | `26` | Charlie's ending |
| `charlie_ending_2` | `36` | Charlie's ending, second part |
| `rose_ending` | `27` | Rose's ending (played once) |
| `akuma_ending` | `28` | Akuma's ending |
| `akuma_ending_2` | `37` | Akuma's ending, second part |
| `bison_ending` | `29` | M. Bison's ending |
| `dan_ending` | `2A` | Dan's ending (played once) |
| `dhalsim_ending` | `2B` | Dhalsim's ending |
| `zangief_ending` | `2C` | Zangief's ending |
| `zangief_ending_2` | `38` | Zangief's ending, second part |
| `gen_ending` | `2D` | Gen's ending |
| `gen_ending_2` | `2E` | Gen's ending, second part |
| `rolento_ending` | `2F` | Rolento's ending |
| `sakura_ending` | `30` | Sakura's ending |
| `sakura_ending_2` | `31` | Sakura's ending, second part |
| `staff_roll_a` | `32` | Staff roll (after Ken's, Sodom's and Guy's endings) |
| `staff_roll_b` | `33` | Staff roll (after Chun-Li's, Charlie's, Adon's, Rose's, M. Bison's, Sagat's, Rolento's and Gen's) |
| `staff_roll_c` | `39` | Staff roll (after Ryu's, Birdie's, Dan's, Sakura's, Dhalsim's and Zangief's) |

## Street Fighter Alpha 3

| File name | Number | What it is |
|---|---|---|
| `ryu` | `09` | Ryu's theme |
| `ken` | `0A` | Ken's theme |
| `akuma` | `0B` | Akuma's theme |
| `charlie` | `0C` | Charlie's theme |
| `chunli` | `0D` | Chun-Li's theme |
| `adon` | `0E` | Adon's theme |
| `sodom` | `0F` | Sodom's theme |
| `guy` | `10` | Guy's theme |
| `birdie` | `11` | Birdie's theme |
| `rose` | `12` | Rose's theme |
| `bison` | `13` | M. Bison's theme |
| `sagat` | `14` | Sagat's theme |
| `dan` | `15` | Dan's theme |
| `sakura` | `16` | Sakura's theme |
| `rolento` | `17` | Rolento's theme |
| `dhalsim` | `18` | Dhalsim's theme |
| `zangief` | `19` | Zangief's theme |
| `gen` | `1A` | Gen's theme |
| `balrog` | `1E` | Balrog's theme |
| `cammy` | `1F` | Cammy's theme |
| `honda` | `21` | E. Honda's theme |
| `blanka` | `22` | Blanka's theme |
| `mika` | `23` | R. Mika's theme |
| `cody` | `24` | Cody's theme |
| `vega` | `25` | Vega's theme |
| `karin` | `26` | Karin's theme |
| `juli_juni` | `27` | Juli's and Juni's theme |
| `sodom_other` | `1D` | Sodom's theme, another version (003A54: for one of his kinds) |
| `rival_final_stage` | `29` | The rival's fight on the final stage (the ninth) |
| `ninth_akuma_stage` | `1B` | The ninth fight when it is on Akuma's stage |
| `tenth_ryu` | `28` | The tenth fight when it is against Ryu |
| `before_final` | `2C` | Before the final fight (M. Bison's words) |
| `final` | `20` | The final fight (M. Bison) |
| `notices` | `2F` | The notices at the start of the show (played once) |
| `attract` | `01` | The attract mode's introduction, to the title (played once) |
| `player_select` | `02` | Player select |
| `introduction` | `08` | A character's introduction before a match |
| `rival` | `2B` | A rival's words before a match |
| `winner` | `04` | Winner (the winner's quote) |
| `challenger` | `03` | Here comes a new challenger (played once) |
| `continue` | `05` | Continue? |
| `game_over` | `06` | Game over (played once) |
| `ranking` | `07` | Score ranking |
| `ending` | `2D` | The ending and the staff roll |

## Street Fighter II Champion Edition

| File name | Number | What it is |
|---|---|---|
| `ryu` | `01` | Ryu's stage |
| `honda` | `02` | E. Honda's stage |
| `blanka` | `03` | Blanka's stage |
| `guile` | `05` | Guile's stage |
| `ken` | `04` | Ken's stage |
| `chunli` | `06` | Chun-Li's stage |
| `zangief` | `07` | Zangief's stage |
| `dhalsim` | `08` | Dhalsim's stage |
| `bison` | `0C` | M. Bison's stage |
| `sagat` | `0B` | Sagat's stage |
| `balrog` | `09` | Balrog's stage |
| `vega` | `0A` | Vega's stage |
| `ryu_later` | `79` | Ryu's stage, faster (a fighter's health low) |
| `honda_later` | `7A` | E. Honda's stage, faster (a fighter's health low) |
| `blanka_later` | `7B` | Blanka's stage, faster (a fighter's health low) |
| `guile_later` | `7C` | Guile's stage, faster (a fighter's health low) |
| `ken_later` | `7D` | Ken's stage, faster (a fighter's health low) |
| `chunli_later` | `7E` | Chun-Li's stage, faster (a fighter's health low) |
| `zangief_later` | `7F` | Zangief's stage, faster (a fighter's health low) |
| `dhalsim_later` | `80` | Dhalsim's stage, faster (a fighter's health low) |
| `bison_later` | `84` | M. Bison's stage, faster (a fighter's health low) |
| `balrog_later` | `81` | Balrog's stage, faster (a fighter's health low) |
| `vega_later` | `82` | Vega's stage, faster (a fighter's health low) |
| `sagat_later` | `83` | Sagat's stage, faster (a fighter's health low) |
| `title` | `16` | The introduction and the title (played once) |
| `player_select` | `0E` | Player select |
| `versus` | `0F` | Versus screen (played once) |
| `winner` | `10` | A match won (played once) |
| `bonus` | `0D` | A bonus stage |

## Street Fighter II Champion Edition Japan

The same songs as [Street Fighter II Champion Edition](#street-fighter-ii-champion-edition).

## Street Fighter II Hyper Fighting

The same songs as [Street Fighter II Champion Edition](#street-fighter-ii-champion-edition).

## Street Fighter II Hyper Fighting CSL Edition

The same songs as [Street Fighter II Champion Edition](#street-fighter-ii-champion-edition).

## Street Fighter II Hyper Fighting CSL Remix Edition

The same songs as [Street Fighter II Champion Edition](#street-fighter-ii-champion-edition).

## Street Fighter II The World Warrior

The same songs as [Street Fighter II Champion Edition](#street-fighter-ii-champion-edition).

## Street Fighter Zero 2 Alpha

The same songs as [Street Fighter Alpha 2](#street-fighter-alpha-2).

## Strider

| File name | Number | What it is |
|---|---|---|
| `stage_1_1` | `00` | Stage 1: Part 1 |
| `stage_1_2` | `01` | Stage 1: Part 2 |
| `stage_1_3` | `02` | Stage 1: Part 3 |
| `stage_1_4` | `03` | Stage 1: Part 4 |
| `stage_1_middle_boss` | `04` | Stage 1: Middle Boss |
| `stage_1_boss` | `05` | Stage 1: Boss |
| `stage_2_boss` | `06` | Stage 2: Boss |
| `stage_2_1` | `07` | Stage 2: Part 1 |
| `stage_2_2` | `08` | Stage 2: Part 2 |
| `stage_2_3` | `09` | Stage 2: Part 3 |
| `stage_4_opening` | `0A` | Stage 4: Opening |
| `stage_4_1` | `0B` | Stage 4: Part 1 |
| `stage_4_2` | `0C` | Stage 4: Part 2 |
| `stage_4_boss` | `0D` | Stage 4: Boss |
| `game_over` | `0E` | Game Over |
| `grandmaster_beaten` | `0F` | Grandmaster Beaten |
| `stage_2_boss_2` | `10` | Stage 2: Boss 2 |
| `stage_1_scene` | `11` | Stage 1: Scene Before It |
| `stage_2_scene` | `12` | Stage 2: Scene Before It |
| `stage_4_scene` | `13` | Stage 4: Scene Before It |
| `credit_in` | `14` | Credit In |
| `continue` | `15` | Continue |
| `stage_4_second_part` | `16` | Stage 4: Second Part |
| `stage_4_third_part` | `17` | Stage 4: Third Part |
| `stage_3_1` | `18` | Stage 3: Part 1 |
| `stage_3_2` | `19` | Stage 3: Part 2 |
| `stage_3_boss` | `1A` | Stage 3: Boss |
| `stage_5_1` | `1B` | Stage 5: Part 1 |
| `stage_5_2` | `1C` | Stage 5: Part 2 |
| `stage_5_boss` | `1D` | Stage 5: Boss |
| `stage_3_scene` | `1E` | Stage 3: Scene Before It |
| `stage_5_scene` | `1F` | Stage 5: Scene Before It |
| `stage_cleared` | `20` | Stage Cleared |
| `ending` | `21` | Ending |
| `ranking` | `22` | Ranking |
| `time_over` | `23` | Time Over |

## Super Gem Fighter Mini Mix

| File name | Number | What it is |
|---|---|---|
| `felicia` | `01` | Felicia's stage (the shop) |
| `ibuki` | `02` | Ibuki's stage (the big screen) |
| `hsienko` | `03` | Hsien-Ko's stage (the snowy village) |
| `chunli_sakura` | `04` | Chun-Li's and Sakura's stage (the elephant) |
| `morrigan_dan` | `05` | Morrigan's and Dan's stage (Chinatown) |
| `ryu` | `06` | Ryu's stage (the forge) |
| `tessa_akuma` | `07` | Tessa's and Akuma's stage (the castle) |
| `ken_zangief` | `08` | Ken's and Zangief's stage (the hall) |
| `qsound` | `2E` | The QSound logo (played once) |
| `capcom` | `09` | The maker's logo (played once) |
| `attract` | `0A` | The attract mode's introduction |
| `player_select` | `0B` | Player select |
| `story` | `12` | The story before the first fight |
| `versus` | `0C` | Versus (the next opponent, one player) |
| `versus_two` | `0F` | Versus (two players) |
| `winner` | `0E` | Winner (played once) |
| `last_fight` | `10` | Before the last fight |
| `ending` | `22` | Ending |
| `staff_roll` | `2D` | Staff roll |
| `game_over` | `1E` | Game over (the name entry) |
| `ranking` | `1F` | Score ranking |

## Super Puzzle Fighter II Turbo

| File name | Number | What it is |
|---|---|---|
| `morrigan` | `01` | Morrigan's theme |
| `chunli` | `02` | Chun-Li's theme |
| `ryu` | `03` | Ryu's theme |
| `ken` | `04` | Ken's theme |
| `hsienko` | `05` | Hsien-Ko's theme |
| `donovan` | `06` | Donovan's theme |
| `felicia` | `07` | Felicia's theme |
| `sakura` | `08` | Sakura's theme |
| `devilot` | `09` | Devilot's theme |
| `akuma` | `0A` | Akuma's theme |
| `dan` | `0B` | Dan's theme |
| `qsound` | `1E` | The QSound logo (played once) |
| `title` | `0C` | Title (played once) |
| `dojo` | `0D` | The Karate Puzzle Dojo (how to play) |
| `select` | `0E` | Mode and character select |
| `logo` | `0F` | The game's logo before each match (played once) |
| `winner` | `10` | Winner (played once) |
| `intermission` | `11` | Intermission |
| `continue` | `12` | Continue |
| `challenger` | `13` | Here comes a new challenger (played once) |
| `game_over` | `14` | Game over (played once) |
| `ranking` | `15` | Score ranking (played once) |
| `best_player` | `16` | Score ranking: the best player (played once) |
| `staff_roll` | `17` | Ending and staff roll |

## Super Street Fighter II

| File name | Number | What it is |
|---|---|---|
| `ryu` | `02` | Ryu's stage |
| `honda` | `03` | E. Honda's stage |
| `blanka` | `05` | Blanka's stage |
| `guile` | `07` | Guile's stage |
| `ken` | `01` | Ken's stage |
| `chunli` | `04` | Chun-Li's stage |
| `zangief` | `06` | Zangief's stage |
| `dhalsim` | `08` | Dhalsim's stage |
| `bison` | `0C` | M. Bison's stage |
| `sagat` | `0B` | Sagat's stage |
| `balrog` | `09` | Balrog's stage |
| `vega` | `0A` | Vega's stage |
| `cammy` | `0E` | Cammy's stage |
| `thawk` | `0F` | T. Hawk's stage |
| `feilong` | `0D` | Fei Long's stage |
| `deejay` | `10` | Dee Jay's stage |
| `ryu_later` | `12` | Ryu's stage, faster (a fighter's health low) |
| `honda_later` | `13` | E. Honda's stage, faster (a fighter's health low) |
| `blanka_later` | `15` | Blanka's stage, faster (a fighter's health low) |
| `guile_later` | `17` | Guile's stage, faster (a fighter's health low) |
| `ken_later` | `11` | Ken's stage, faster (a fighter's health low) |
| `chunli_later` | `14` | Chun-Li's stage, faster (a fighter's health low) |
| `zangief_later` | `16` | Zangief's stage, faster (a fighter's health low) |
| `dhalsim_later` | `18` | Dhalsim's stage, faster (a fighter's health low) |
| `bison_later` | `1C` | M. Bison's stage, faster (a fighter's health low) |
| `sagat_later` | `1B` | Sagat's stage, faster (a fighter's health low) |
| `balrog_later` | `19` | Balrog's stage, faster (a fighter's health low) |
| `vega_later` | `1A` | Vega's stage, faster (a fighter's health low) |
| `cammy_later` | `1E` | Cammy's stage, faster (a fighter's health low) |
| `thawk_later` | `1F` | T. Hawk's stage, faster (a fighter's health low) |
| `feilong_later` | `1D` | Fei Long's stage, faster (a fighter's health low) |
| `deejay_later` | `20` | Dee Jay's stage, faster (a fighter's health low) |
| `title` | `33` | The introduction and the title (played once) |
| `qsound` | `3D` | The QSound notice (played once) |
| `player_select` | `34` | Player select |
| `versus` | `35` | Versus screen (played once) |
| `winner` | `36` | Winner (the winner's quote) (played once) |
| `ranking` | `3A` | Score ranking (played once) |
| `ryu_ending` | `23` | Ryu's ending |
| `staff_roll` | `3C` | Staff roll |
| `bonus` | `3B` | A bonus stage |

## Super Street Fighter II Turbo

| File name | Number | What it is |
|---|---|---|
| `ryu` | `02` | Ryu's stage |
| `honda` | `03` | E. Honda's stage |
| `blanka` | `05` | Blanka's stage |
| `guile` | `07` | Guile's stage |
| `ken` | `01` | Ken's stage |
| `chunli` | `04` | Chun-Li's stage |
| `zangief` | `06` | Zangief's stage |
| `dhalsim` | `08` | Dhalsim's stage |
| `bison` | `0C` | M. Bison's stage |
| `sagat` | `0B` | Sagat's stage |
| `balrog` | `09` | Balrog's stage |
| `vega` | `0A` | Vega's stage |
| `cammy` | `0E` | Cammy's stage |
| `thawk` | `0F` | T. Hawk's stage |
| `feilong` | `0D` | Fei Long's stage |
| `deejay` | `10` | Dee Jay's stage |
| `ryu_later` | `12` | Ryu's stage, faster (a fighter's health low) |
| `honda_later` | `13` | E. Honda's stage, faster (a fighter's health low) |
| `blanka_later` | `15` | Blanka's stage, faster (a fighter's health low) |
| `guile_later` | `17` | Guile's stage, faster (a fighter's health low) |
| `ken_later` | `11` | Ken's stage, faster (a fighter's health low) |
| `chunli_later` | `14` | Chun-Li's stage, faster (a fighter's health low) |
| `zangief_later` | `16` | Zangief's stage, faster (a fighter's health low) |
| `dhalsim_later` | `18` | Dhalsim's stage, faster (a fighter's health low) |
| `bison_later` | `1C` | M. Bison's stage, faster (a fighter's health low) |
| `sagat_later` | `1B` | Sagat's stage, faster (a fighter's health low) |
| `balrog_later` | `19` | Balrog's stage, faster (a fighter's health low) |
| `vega_later` | `1A` | Vega's stage, faster (a fighter's health low) |
| `cammy_later` | `1E` | Cammy's stage, faster (a fighter's health low) |
| `thawk_later` | `1F` | T. Hawk's stage, faster (a fighter's health low) |
| `feilong_later` | `1D` | Fei Long's stage, faster (a fighter's health low) |
| `deejay_later` | `20` | Dee Jay's stage, faster (a fighter's health low) |
| `final_fight` | `D5` | The final fight |
| `final_fight_later` | `D6` | The final fight, faster (a fighter's health low) |
| `title` | `D4` | The introduction and the title (played once) |
| `qsound` | `3D` | The QSound notice (played once) |
| `player_select` | `D3` | Player select |
| `versus` | `35` | Versus screen (played once) |
| `winner` | `36` | Winner (the winner's quote) (played once) |
| `ranking` | `3A` | Score ranking (played once) |
| `ryu_ending` | `23` | Ryu's ending |
| `staff_roll` | `3C` | Staff roll |

## The King of Dragons

| File name | Number | What it is |
|---|---|---|
| `title_opening` | `17` | Title (Opening) (played once) |
| `title` | `18` | Title |
| `story` | `1D` | Story |
| `characters` | `1F` | The Characters |
| `player_select` | `0C` | Player Select |
| `stage_start` | `1C` | Stage Start (played once) |
| `stage_1` | `0B` | Stages 1 and 16 |
| `stage_2` | `02` | Stages 2 and 9 |
| `stage_3` | `03` | Stages 3, 6 and 13 |
| `stage_4` | `04` | Stages 4 and 14 |
| `stage_5` | `09` | Stages 5 and 11 |
| `stage_7` | `00` | Stages 7, 10 and 15 |
| `stage_8` | `01` | Stages 8 and 12 |
| `boss` | `06` | Boss |
| `boss_beaten` | `15` | Boss Beaten (played once) |
| `stage_clear` | `13` | Stage Clear (played once) |
| `theme_0d` | `0D` | Theme 0D |
| `theme_05` | `05` | Theme 05 |
| `theme_07` | `07` | Theme 07 |
| `theme_08` | `08` | Theme 08 |
| `theme_0a` | `0A` | Theme 0A |
| `theme_0e` | `0E` | Theme 0E |
| `theme_0f` | `0F` | Theme 0F |
| `theme_10` | `10` | Theme 10 |
| `theme_11` | `11` | Theme 11 |
| `theme_12` | `12` | Theme 12 |
| `theme_14` | `14` | Theme 14 |
| `theme_16` | `16` | Theme 16 |
| `theme_19` | `19` | Theme 19 |

## The Punisher

| File name | Number | What it is |
|---|---|---|
| `story` | `04` | Attract mode: the story (and stage 5) |
| `players` | `A1` | After Start: the players' screen (the Punisher and Nick Fury) |
| `stage_1` | `00` | Stage 1: Back to the War (and stage 5's river) |
| `stage_2_title` | `08` | Stage 2's title |
| `stage_2` | `01` | Stage 2: Raid on Pantaberde |
| `stage_3_title` | `09` | Stage 3's title |
| `stage_3` | `02` | Stage 3: Waterfront Warfare |
| `bonus` | `1A` | The bonus round (breaking barrels, before stage 4) |
| `stage_4_title` | `0A` | Stage 4's title |
| `stage_4` | `03` | Stage 4: Death on Rails |
| `stage_5_title` | `0B` | Stage 5's title |
| `stage_6_title` | `0C` | Stage 6's title |
| `stage_6` | `05` | Stage 6: Final Punishment |
| `stage_6_hall` | `A4` | Stage 6: the hall, further on |
| `stage_6_machines` | `06` | Stage 6: the machine room, further on |
| `boss_entrance` | `1B` | A boss's entrance (stage 1) |
| `boss_entrance_2` | `18` | A boss's entrance (stage 2) |
| `boss` | `0D` | Boss fight (stages 1 and 3) |
| `boss_2` | `0E` | Boss fight (stages 2 and 4) |
| `stage_clear` | `10` | A stage cleared (played once) |
| `continue` | `A2` | Continue? |
| `game_over` | `13` | Game over (played once) |

## U.N. Squadron

| File name | Number | What it is |
|---|---|---|
| `credit` | `00` | Credit In |
| `pilots` | `01` | Choice of Pilot |
| `shop` | `02` | The Shop |
| `game_over` | `03` | Game Over |
| `mission_1` | `04` | Mission 1 |
| `mission_2` | `05` | Mission 2 |
| `mission_3` | `06` | Mission 3 |
| `mission_4` | `09` | Mission 4 |
| `mission_5` | `08` | Mission 5 |
| `mission_6` | `18` | Mission 6 |
| `mission_7` | `0A` | Mission 7 |
| `mission_8` | `0B` | Mission 8 |
| `mission_9` | `0C` | Mission 9 |
| `mission_10` | `0D` | Mission 10 |
| `mission_special` | `17` | Special Mission |
| `boss_1` | `0E` | Boss (Missions 2 and 5) |
| `boss_2` | `0F` | Boss (Missions 1 and 6) |
| `boss_3` | `10` | Boss (Mission 8) |
| `boss_4` | `11` | Boss (Missions 4 and 7) |
| `boss_5` | `12` | Boss (Missions 3 and 9) |
| `mission_clear` | `13` | Mission Clear |
| `last_mission_clear` | `15` | Last Mission Clear |
| `ending` | `16` | Ending (and Staff) |
| `after_staff` | `14` | After the Staff |
| `special_orders` | `19` | Special Mission: the Orders |

## Vampire Hunter 2

| File name | Number | What it is |
|---|---|---|
| `opening` | `01` | The opening (played once) |
| `character_select` | `02` | Character select |
| `next` | `03` | Between a win and the next versus screen |
| `versus` | `05` | Versus screen (played once) |
| `continue` | `06` | Continue? |
| `game_over` | `07` | Game over (played once) |
| `ranking` | `08` | Score ranking (played once) |
| `demitri_theme` | `0A` | Demitri's theme |
| `gallon_theme` | `0B` | Gallon's theme |
| `victor_theme` | `0C` | Victor's theme |
| `zabel_theme` | `0D` | Zabel's theme |
| `morrigan_theme` | `0E` | Morrigan's theme |
| `anakaris_theme` | `0F` | Anakaris's theme |
| `felicia_theme` | `10` | Felicia's theme |
| `bishamon_theme` | `11` | Bishamon's theme |
| `aulbath_theme` | `12` | Aulbath's theme |
| `sasquatch_theme` | `13` | Sasquatch's theme |
| `leilei_theme` | `16` | Lei-Lei's theme |
| `phobos_theme` | `19` | Phobos's theme |
| `pyron_theme` | `1A` | Pyron's theme |
| `donovan_theme` | `1C` | Donovan's theme |
| `rival` | `3B` | Before the last fight (the rival) |
| `pyron_appears` | `EA` | Pyron appears (played once) |
| `ending` | `3D` | The ending |
| `ending_2` | `3E` | The ending, on (one way) |
| `ending_3` | `3F` | The ending, on (the other way) |
| `demitri_win` | `23` | Demitri wins |
| `gallon_win` | `24` | Gallon wins |
| `victor_win` | `25` | Victor wins |
| `zabel_win` | `26` | Zabel wins |
| `morrigan_win` | `27` | Morrigan wins |
| `anakaris_win` | `28` | Anakaris wins |
| `felicia_win` | `29` | Felicia wins |
| `bishamon_win` | `2A` | Bishamon wins |
| `aulbath_win` | `2B` | Aulbath wins |
| `sasquatch_win` | `2C` | Sasquatch wins |
| `leilei_win` | `2F` | Lei-Lei wins |
| `phobos_win` | `32` | Phobos wins |
| `pyron_win` | `33` | Pyron wins |
| `donovan_win` | `35` | Donovan wins |
| `music_04` | `04` | Where it plays is not known yet |
| `music_21` | `21` | Where it plays is not known yet |
| `music_36` | `36` | Where it plays is not known yet |
| `music_37` | `37` | Where it plays is not known yet |
| `music_3a` | `3A` | Where it plays is not known yet |
| `music_3c` | `3C` | Where it plays is not known yet |
| `music_40` | `40` | Where it plays is not known yet |
| `music_41` | `41` | Where it plays is not known yet |
| `music_4a` | `4A` | Where it plays is not known yet |
| `music_4b` | `4B` | Where it plays is not known yet |
| `music_4c` | `4C` | Where it plays is not known yet |
| `music_4d` | `4D` | Where it plays is not known yet |
| `music_4e` | `4E` | Where it plays is not known yet |
| `music_4f` | `4F` | Where it plays is not known yet |
| `music_50` | `50` | Where it plays is not known yet |
| `music_51` | `51` | Where it plays is not known yet |
| `music_52` | `52` | Where it plays is not known yet |
| `music_53` | `53` | Where it plays is not known yet |
| `music_59` | `59` | Where it plays is not known yet |
| `music_5a` | `5A` | Where it plays is not known yet |
| `music_d0` | `D0` | Where it plays is not known yet |

## Vampire Savior

| File name | Number | What it is |
|---|---|---|
| `feast_of_the_damned` | `09` | Feast of the Damned |
| `concrete_cave` | `0A` | Concrete Cave |
| `tower_of_arrogance` | `0B` | Tower of Arrogance |
| `red_thirst` | `0C` | Red Thirst |
| `deserted_chateau` | `0D` | Deserted Chateau |
| `abaraya` | `0E` | Abaraya |
| `vanity_paradise` | `0F` | Vanity Paradise |
| `war_agony` | `10` | War Agony |
| `forever_torment` | `11` | Forever Torment |
| `green_scream` | `12` | Green Scream |
| `iron_horse_iron_terror` | `13` | Iron Horse, Iron Terror |
| `fetus_of_god` | `14` | Fetus of God |
| `qsound` | `55` | The QSound logo (played once) |
| `capcom` | `57` | The Capcom logo (played once) |
| `opening` | `01` | The opening (played once) |
| `character_select` | `02` | Character select |
| `next` | `03` | Between a win and the next versus screen |
| `versus` | `05` | Versus screen (played once) |
| `rival` | `47` | Before the last fight (the rival) |
| `jedah_appears` | `E2` | Jedah appears (played once) |
| `continue` | `06` | Continue? |
| `game_over` | `07` | Game over (played once) |
| `ranking` | `08` | Score ranking (played once) |
| `staff_roll` | `45` | Staff roll |
| `bulleta_win` | `15` | Bulleta wins |
| `demitri_win` | `16` | Demitri wins |
| `gallon_win` | `17` | Gallon wins |
| `victor_win` | `18` | Victor wins |
| `zabel_win` | `19` | Zabel wins |
| `morrigan_win` | `1A` | Morrigan wins |
| `anakaris_win` | `1B` | Anakaris wins |
| `felicia_win` | `1C` | Felicia wins |
| `bishamon_win` | `1D` | Bishamon wins |
| `aulbath_win` | `1E` | Aulbath wins |
| `sasquatch_win` | `1F` | Sasquatch wins |
| `qbee_win` | `21` | Q-Bee wins |
| `leilei_win` | `22` | Lei-Lei wins |
| `lilith_win` | `23` | Lilith wins |
| `jedah_win` | `24` | Jedah wins |
| `bulleta_ending` | `25` | Bulleta's ending |
| `demitri_ending` | `26` | Demitri's ending (played once) |
| `gallon_ending` | `27` | Gallon's ending (played once) |
| `victor_ending` | `28` | Victor's ending |
| `zabel_ending` | `29` | Zabel's ending |
| `morrigan_ending` | `2A` | Morrigan's ending |
| `anakaris_ending` | `2B` | Anakaris's ending |
| `felicia_ending` | `2C` | Felicia's ending |
| `bishamon_ending` | `2D` | Bishamon's ending |
| `aulbath_ending` | `2E` | Aulbath's ending |
| `sasquatch_ending` | `2F` | Sasquatch's ending |
| `qbee_ending` | `31` | Q-Bee's ending |
| `leilei_ending` | `32` | Lei-Lei's ending |
| `lilith_ending` | `33` | Lilith's ending |
| `jedah_ending` | `34` | Jedah's ending |
| `music_04` | `04` | Where it plays is not known yet (played once) |
| `music_35` | `35` | Where it plays is not known yet |
| `music_36` | `36` | Where it plays is not known yet |
| `music_37` | `37` | Where it plays is not known yet |
| `music_38` | `38` | Where it plays is not known yet |
| `music_39` | `39` | Where it plays is not known yet |
| `music_3a` | `3A` | Where it plays is not known yet |
| `music_3b` | `3B` | Where it plays is not known yet |
| `music_3c` | `3C` | Where it plays is not known yet |
| `music_3d` | `3D` | Where it plays is not known yet |
| `music_3e` | `3E` | Where it plays is not known yet |
| `music_3f` | `3F` | Where it plays is not known yet |
| `music_42` | `42` | Where it plays is not known yet |
| `music_43` | `43` | Where it plays is not known yet |
| `music_44` | `44` | Where it plays is not known yet |
| `music_46` | `46` | Where it plays is not known yet |
| `music_4e` | `4E` | Where it plays is not known yet |
| `music_4f` | `4F` | Where it plays is not known yet |
| `music_50` | `50` | Where it plays is not known yet |
| `music_51` | `51` | Where it plays is not known yet |
| `music_52` | `52` | Where it plays is not known yet |
| `music_53` | `53` | Where it plays is not known yet |
| `music_54` | `54` | Where it plays is not known yet (played once) |
| `music_478` | `478` | Where it plays is not known yet (played once) |

## Vampire Savior 2

| File name | Number | What it is |
|---|---|---|
| `opening` | `01` | The opening (played once) |
| `character_select` | `02` | Character select |
| `next` | `03` | Between a win and the next versus screen |
| `versus` | `05` | Versus screen (played once) |
| `continue` | `06` | Continue? |
| `game_over` | `07` | Game over (played once) |
| `ranking` | `08` | Score ranking (played once) |
| `feast_of_the_damned` | `09` | Feast of the Damned |
| `concrete_cave` | `0A` | Concrete Cave |
| `tower_of_arrogance` | `0B` | Tower of Arrogance |
| `red_thirst` | `0C` | Red Thirst |
| `deserted_chateau` | `0D` | Deserted Chateau |
| `abaraya` | `0E` | Abaraya |
| `vanity_paradise` | `0F` | Vanity Paradise |
| `war_agony` | `10` | War Agony |
| `forever_torment` | `11` | Forever Torment |
| `green_scream` | `12` | Green Scream |
| `iron_horse_iron_terror` | `13` | Iron Horse, Iron Terror |
| `fetus_of_god` | `14` | Fetus of God |
| `feast_of_the_damned_empty` | `15` | Feast of the Damned, empty |
| `rival` | `30` | Before the last fight (the rival) |
| `jedah_appears` | `E2` | Jedah appears (played once) |
| `ending` | `38` | The ending |
| `ending_2` | `39` | The ending, on (one way) |
| `ending_3` | `3A` | The ending, on (the other way) |
| `bulleta_win` | `17` | Bulleta wins |
| `demitri_win` | `18` | Demitri wins |
| `victor_win` | `1A` | Victor wins |
| `zabel_win` | `1B` | Zabel wins |
| `morrigan_win` | `1C` | Morrigan wins |
| `anakaris_win` | `1D` | Anakaris wins |
| `felicia_win` | `1E` | Felicia wins |
| `bishamon_win` | `1F` | Bishamon wins |
| `qbee_win` | `23` | Q-Bee wins |
| `leilei_win` | `24` | Lei-Lei wins |
| `lilith_win` | `25` | Lilith wins |
| `jedah_win` | `26` | Jedah wins |
| `phobos_win` | `27` | Phobos wins |
| `pyron_win` | `28` | Pyron wins |
| `donovan_win` | `2A` | Donovan wins |
| `music_04` | `04` | Where it plays is not known yet |
| `music_16` | `16` | Where it plays is not known yet |
| `music_2b` | `2B` | Where it plays is not known yet |
| `music_2c` | `2C` | Where it plays is not known yet |
| `music_2f` | `2F` | Where it plays is not known yet |
| `music_31` | `31` | Where it plays is not known yet |
| `music_3b` | `3B` | Where it plays is not known yet |
| `music_3c` | `3C` | Where it plays is not known yet |

## Vampire Savior Definitive

The same songs as [Vampire Savior](#vampire-savior).

## Varth

| File name | Number | What it is |
|---|---|---|
| `pods` | `14` | Pod Select |
| `area_1` | `00` | Areas 1, 16 and 30 |
| `area_2` | `01` | Area 2 |
| `area_3` | `02` | Area 3 |
| `area_4` | `0B` | Areas 4 and 21 |
| `area_5` | `07` | Areas 5 and 10 |
| `area_6` | `08` | Areas 6 and 26 |
| `area_7` | `0D` | Areas 7 and 22 |
| `area_8` | `06` | Area 8 |
| `area_9` | `05` | Areas 9 and 13 |
| `area_11` | `0E` | Areas 11 and 23 |
| `area_12` | `1F` | Areas 12 and 17 |
| `area_14` | `09` | Area 14 |
| `area_15` | `0F` | Areas 15 and 24 |
| `area_18` | `03` | Areas 18 and 28 |
| `area_19` | `10` | Areas 19 and 25 |
| `area_20` | `1E` | Area 20 |
| `area_27` | `04` | Area 27 |
| `area_29` | `11` | Area 29 |
| `spider` | `0A` | Boss: Spider (Area 1) |
| `satellite` | `0C` | Boss: Satellite (Areas 4 and 21) |
| `area_clear` | `12` | Area Clear |
| `last_clear` | `13` | Final Stage Clear |
| `ending` | `17` | Ending |
| `staff` | `1A` | Staff |
| `continue` | `1B` | Continue |
| `game_over` | `1C` | Game Over |
| `ranking` | `16` | Ranking |
| `other_15` | `15` | Another (not heard in play yet) |

## Warriors of Fate

| File name | Number | What it is |
|---|---|---|
| `story` | `7B` | Attract mode: the story |
| `opening` | `60` | A game's opening: Kuan-Ti's council |
| `select` | `70` | Choosing the warriors |
| `round_1` | `61` | Round 1 |
| `round_2` | `63` | Round 2 |
| `feast` | `74` | The feast after round 2 |
| `eating_contest` | `73` | Bonus: the eating contest |
| `round_3` | `64` | Round 3 |
| `ambush` | `77` | Round 3's second half: the ambush's words |
| `round_3_second_half` | `6D` | Round 3's second half |
| `victory` | `78` | The scene before round 4 |
| `round_4` | `65` | Round 4 |
| `round_5` | `66` | Round 5 |
| `massacre` | `79` | Round 5's second half: the villagers' words |
| `round_5_second_half` | `67` | Round 5's second half |
| `round_6` | `68` | Round 6 |
| `training` | `85` | Bonus: the training dummies |
| `round_7` | `69` | Round 7 |
| `round_8` | `6A` | Round 8 |
| `round_9` | `6C` | Round 9 |
| `last_fight` | `6F` | The last fight: Akkila-Orkhan |

## Willow

| File name | Number | What it is |
|---|---|---|
| `map` | `12` | The Map |
| `stage_1` | `13` | Stage 1: Crossroad |
| `stage_1_again` | `00` | Stage 1, Gone on With |
| `stage_1_boss` | `01` | The Beast of the Crossroad |
| `stage_2` | `02` | Stage 2: Cherlindrea's Forest |
| `wagon` | `03` | The Wagon Ride (Stage 2) |
| `stage_3` | `04` | Stage 3: Fin Raziel's Island |
| `boat` | `05` | The Boat (Stage 3) |
| `stage_3_boss` | `06` | The Wizard of the Island |
| `stage_4` | `07` | Stage 4: Sorsha's Camp |
| `cave` | `09` | The Cave (Stage 4) |
| `sled` | `08` | The Sled Ride (Stage 4) |
| `stage_5` | `0A` | Stage 5: Tir Asleen Castle |
| `stage_5_boss` | `0B` | The Two-Headed Dragon |
| `stage_6` | `0C` | Stage 6: Nockmaar Castle |
| `kael` | `0E` | General Kael |
| `tower` | `0D` | The Tower (Stage 6) |
| `bavmorda` | `0F` | Queen Bavmorda |
| `stage_clear` | `10` | Stage Clear (played once) |
| `shop` | `1B` | The Shop |
| `ending` | `1D` | Ending |
| `game_over` | `14` | Game Over (played once) |
| `continue` | `15` | Continue? |
| `name` | `18` | A Name for the Ranking |
| `name_done` | `16` | The Name Given (played once) |

## X-Men vs. Street Fighter

| File name | Number | What it is |
|---|---|---|
| `wolverine` | `0B` | Wolverine's theme |
| `cyclops` | `0C` | Cyclops's theme |
| `storm` | `0D` | Storm's theme |
| `rogue` | `0E` | Rogue's theme |
| `gambit` | `0F` | Gambit's theme |
| `sabretooth` | `10` | Sabretooth's theme |
| `juggernaut` | `11` | Juggernaut's theme |
| `magneto` | `12` | Magneto's theme |
| `apocalypse` | `13` | Apocalypse's theme |
| `ryu` | `14` | Ryu's theme |
| `ken` | `15` | Ken's theme |
| `chunli` | `16` | Chun-Li's theme |
| `dhalsim` | `17` | Dhalsim's theme |
| `zangief` | `18` | Zangief's theme |
| `bison` | `19` | M. Bison's theme |
| `akuma` | `1A` | Akuma's theme |
| `charlie` | `1B` | Charlie's theme |
| `cammy` | `1C` | Cammy's theme |
| `qsound` | `07` | The QSound logo (played once) |
| `opening` | `01` | The opening |
| `player_select` | `02` | Player select |
| `next_stage` | `04` | Before each stage |
| `winner` | `05` | Winner (played once) |
| `warning` | `2B` | Before Apocalypse |
| `ending` | `24` | Ending |
| `staff_roll` | `1D` | Staff roll |
| `game_over` | `0A` | Game over |

## X-Men: Children of the Atom

| File name | Number | What it is |
|---|---|---|
| `wolverine` | `07` | Wolverine's theme |
| `psylocke` | `08` | Psylocke's theme |
| `colossus` | `09` | Colossus's theme |
| `cyclops` | `0A` | Cyclops's theme |
| `storm` | `0B` | Storm's theme |
| `iceman` | `0C` | Iceman's theme |
| `spiral` | `0D` | Spiral's theme |
| `silver_samurai` | `0E` | Silver Samurai's theme |
| `omega_red` | `0F` | Omega Red's theme |
| `sentinel` | `10` | Sentinel's theme |
| `juggernaut` | `11` | Juggernaut's theme |
| `magneto` | `12` | Magneto's theme |
| `winner` | `05` | Winner (played once) |
| `magneto_beaten` | `02` | Magneto beaten |
| `ending` | `17` | Ending |
| `ending_2` | `18` | Ending, continued |
| `staff_roll` | `19` | Staff roll |
| `game_over` | `04` | Game over (played once) |
