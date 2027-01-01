# The symbols for button boxes

The list behind "Game symbols" in [design.md](../design.md) ("Button boxes"): 289 icons from
[game-icons.net](https://game-icons.net), 157 in the game groups and 132 in **Other**. Picked with the owner 2026-12-30, and 2027-01-01
(**Messages and announcements**: 40 new ones, and 6 moved there from **Other**).
`src/BoxSymbolTable.cpp` is the same list for the addon, and `tests/BoxSymbolsTests.cpp` checks that the two are equal.

- **Source:** the [game-icons/icons](https://github.com/game-icons/icons) repository at commit `82d948812bfe3f269ef8f731dcdb07b08160edc4`. An icon's file is
  `<artist's folder>/<icon>.svg`: a black square with one white shape on it. The folder is the artist's name in small letters with
  hyphens, except HeavenlyDog's: `heavenly-dog` (`FOLDERS` in `tools/build_icon_font.py`).
- **Licence:** [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/) (its
  [license.txt](https://github.com/game-icons/icons/blob/82d948812bfe3f269ef8f731dcdb07b08160edc4/license.txt), read 2026-12-30).
- **Artists:** Lorc (140), Delapouite (122), Skoll (13), Sbed (7), Caro Asercion (2), HeavenlyDog (1), John Colburn (1), DarkZaitzev (1), Carl Olsen (1), Aussiesim (1).
- The order here is the order in the picker. **Name** is what the player sees and searches.
- **Number** is the icon's place in the font, and what's saved in a square's label. It's never changed or used for another icon.
- The 49 characters of **Shapes, arrows and numbers** aren't icons. They come from `resources/fonts/symbols.ttf`.

## Adding an icon

The font `resources/fonts/game-icons.ttf` ("Chat Game Icons") is made from this list by `tools/build_icon_font.py`. What it was made
with (2026-12-31), neither of them part of the addon or the repository:

| Tool | Version | From | Licence |
|---|---|---|---|
| [fontTools](https://github.com/fonttools/fonttools), makes the font | 4.69.1 | [PyPI](https://pypi.org/project/fonttools/4.69.1/), `fonttools-4.69.1-cp313-cp313-win_amd64.whl` (3 MB), SHA-256 `a1dedfe496cf57d0ff5f3874aaa87f618a61062e39d9cb6a8b809b87a8fe2ee9` | MIT |
| [game-icons/icons](https://github.com/game-icons/icons), the drawings | commit `82d948812bfe3f269ef8f731dcdb07b08160edc4` (4 MB) | GitHub, one commit with `git fetch --depth 1` | CC BY 3.0 |

1. **Pick it** as `.claude/rules/resources.md`, "Finding a new icon", says: search the names, look at the drawing, check the artist in
   `license.txt`.
2. **Add its row here,** in the group where it belongs, with **the next free number: U+E121**. Say the new next one here. The
   numbers of the others stay, so a group's numbers needn't be in order after that.
3. **Add the same row** to `src/BoxSymbolTable.cpp`. In `tests/BoxSymbolsTests.cpp`, change the counts and the next free
   number (also as UTF-8 bytes in `TestSymbolOf` and `TestReadsUntrusted`), and in `tests/LicencesTests.cpp` the count.
4. **Get the two tools** into `build\` (git ignores it) and make the font, from the repository's folder:
   ```powershell
   py -m venv build\venv
   build\venv\Scripts\python -m pip install fonttools==4.69.1
   git init --bare build\game-icons.git
   git -C build\game-icons.git fetch --depth 1 https://github.com/game-icons/icons 82d948812bfe3f269ef8f731dcdb07b08160edc4
   build\venv\Scripts\python -I -X utf8 tools\build_icon_font.py build\game-icons.git
   ```
   The same list gives the same file, byte for byte. The script stops when an icon isn't one plain white shape on the black square, or
   when its artist isn't in `FOLDERS`.
5. **An icon that's newer than that commit:** change the commit in the script (`COMMIT`) and here, and look at every icon again, since
   an old one may have been redrawn.
6. **Credit it:** `build\venv\Scripts\python -I -X utf8 tools\build_icon_font.py --credits` prints the list for
   `THIRD-PARTY-NOTICES.txt`. A new artist goes into every place of the credits table in `docs/design.md`, "Button boxes", "Game symbols",
   and into `FOLDERS` and `ADDRESSES` in the script, as `license.txt` gives them.
7. **Delete** `build\venv` and `build\game-icons.git` again.

## Calls

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E000 | Flag | `flying-flag` | Lorc |
| U+E001 | Map pin | `position-marker` | Delapouite |
| U+E002 | Warning | `hazard-sign` | Lorc |
| U+E003 | Stop | `stop-sign` | Delapouite |
| U+E004 | Check mark | `check-mark` | Delapouite |
| U+E005 | Cross mark | `cross-mark` | Lorc |
| U+E006 | Alarm clock | `alarm-clock` | Delapouite |
| U+E007 | Hourglass | `hourglass` | Lorc |
| U+E008 | Run | `run` | Lorc |
| U+E009 | Gather here | `convergence-target` | Delapouite |
| U+E00A | Megaphone | `megaphone` | Delapouite |
| U+E00B | Crown | `crown` | Lorc |

## Messages and announcements

### Announcements

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E0F9 | Speech | `public-speaker` | Delapouite |
| U+E0FA | Bugle | `bugle-call` | Lorc |
| U+E0FB | Hunting horn | `hunting-horn` | Lorc |
| U+E0FC | Herald | `trumpet-flag` | Delapouite |
| U+E0FD | Gong | `gong` | Delapouite |
| U+E0B9 | Bell | `ringing-bell` | Lorc |
| U+E0FE | Whistle | `whistle` | Delapouite |
| U+E0FF | Alarm bell | `ringing-alarm` | Delapouite |
| U+E100 | Siren | `siren` | Skoll |
| U+E101 | Rally | `rally-the-troops` | Lorc |
| U+E102 | Shouting | `shouting` | Lorc |

### Talking

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E0E6 | Chat bubble | `chat-bubble` | Delapouite |
| U+E0E7 | Conversation | `conversation` | Lorc |
| U+E103 | Discussion | `discussion` | Delapouite |
| U+E104 | Messages | `talk` | Skoll |
| U+E105 | Singing | `sing` | Lorc |
| U+E106 | Lips | `lips` | Lorc |
| U+E107 | Listen | `human-ear` | Delapouite |
| U+E108 | Not listening | `hearing-disabled` | Skoll |
| U+E0E9 | Silence | `mute` | Delapouite |
| U+E109 | Team plan | `team-idea` | Delapouite |

### Letters and notes

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E10A | Envelope | `envelope` | Lorc |
| U+E10B | Mailbox | `mailbox` | Delapouite |
| U+E10C | Post office | `post-office` | Delapouite |
| U+E10D | Stamp | `post-stamp` | Delapouite |
| U+E10E | Dove | `dove` | Lorc |
| U+E10F | Tied scroll | `tied-scroll` | Lorc |
| U+E110 | Scroll and quill | `scroll-quill` | Delapouite |
| U+E111 | Pinned note | `stabbed-note` | Delapouite |
| U+E112 | Hanging sign | `hanging-sign` | Delapouite |
| U+E113 | Newspaper | `newspaper` | Delapouite |
| U+E114 | Notebook | `notebook` | Delapouite |
| U+E115 | Pencil | `pencil` | Delapouite |

### Signals and signs

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E116 | Microphone | `microphone` | Delapouite |
| U+E117 | Studio microphone | `old-microphone` | Delapouite |
| U+E118 | Radio tower | `radio-tower` | Delapouite |
| U+E119 | Signal | `aerial-signal` | Lorc |
| U+E11A | Radio | `pocket-radio` | Delapouite |
| U+E11B | Walkie-talkies | `walkie-talkie` | Delapouite |
| U+E11C | Headphones | `headphones` | Delapouite |
| U+E0F6 | Sound on | `sound-on` | Delapouite |
| U+E0F7 | Sound off | `sound-off` | Delapouite |
| U+E11D | Phone | `phone` | Delapouite |
| U+E11E | Info | `info` | Delapouite |
| U+E11F | Question | `help` | Sbed |
| U+E120 | Vote | `vote` | Delapouite |

## World vs World

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E00C | Castle | `castle` | Delapouite |
| U+E00D | Watchtower | `watchtower` | Delapouite |
| U+E00E | Gate | `gate` | Delapouite |
| U+E00F | Broken wall | `broken-wall` | Delapouite |
| U+E010 | Catapult | `catapult` | HeavenlyDog |
| U+E011 | Trebuchet | `trebuchet` | Delapouite |
| U+E012 | Ballista | `ballista` | Skoll |
| U+E013 | Ram | `siege-ram` | Skoll |
| U+E014 | Cannon | `cannon` | Lorc |
| U+E015 | Mortar | `mortar` | Delapouite |
| U+E016 | Supply | `wooden-crate` | Delapouite |
| U+E017 | Camp | `camping-tent` | Delapouite |
| U+E018 | Dolyak | `bison` | Delapouite |
| U+E019 | Banner | `vertical-banner` | Delapouite |
| U+E01A | Scout | `spyglass` | Lorc |

## Player vs Player

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E01B | Crossed swords | `crossed-swords` | Lorc |
| U+E01C | Duel | `sword-clash` | Lorc |
| U+E01D | Trophy | `trophy` | Lorc |
| U+E01E | Medal | `medal` | Lorc |
| U+E01F | Podium | `podium` | Delapouite |
| U+E020 | Laurels | `laurels` | Lorc |
| U+E021 | Stopwatch | `stopwatch` | Lorc |
| U+E022 | Target dummy | `target-dummy` | Lorc |
| U+E023 | Capture flag | `flag-objective` | Delapouite |
| U+E024 | Bullseye | `bullseye` | Skoll |

## Player vs Environment

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E025 | Dragon | `dragon-head` | Lorc |
| U+E026 | Treasure chest | `open-treasure-chest` | Skoll |
| U+E027 | Compass | `compass` | Lorc |
| U+E028 | Treasure map | `treasure-map` | Lorc |
| U+E029 | Key | `key` | Lorc |
| U+E02A | Mining | `mining` | Lorc |
| U+E02B | Wood axe | `wood-axe` | Lorc |
| U+E02C | Herbs | `herbs-bundle` | Delapouite |
| U+E02D | Fishing | `fishing-pole` | Delapouite |
| U+E02E | Glider | `hang-glider` | Delapouite |
| U+E02F | Griffon | `griffin-symbol` | Delapouite |
| U+E030 | Raptor | `velociraptor` | Delapouite |
| U+E031 | Rabbit | `rabbit` | Delapouite |
| U+E032 | Manta ray | `manta-ray` | Delapouite |
| U+E033 | Beetle | `beetle-shell` | Lorc |
| U+E034 | Meteor | `meteor-impact` | Lorc |
| U+E035 | Gems | `gems` | Lorc |
| U+E036 | Coins | `two-coins` | Delapouite |

## Raids

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E037 | Crowned skull | `crowned-skull` | Lorc |
| U+E038 | Healing | `healing` | Delapouite |
| U+E039 | Shield | `shield` | Sbed |
| U+E03A | Broken shield | `broken-shield` | Lorc |
| U+E03B | Reflect | `shield-reflect` | Lorc |
| U+E03C | Linked heart | `chained-heart` | Lorc |
| U+E03D | Mushroom | `mushroom` | Lorc |
| U+E03E | Poison | `poison-cloud` | Sbed |
| U+E03F | Burning skull | `burning-skull` | Skoll |
| U+E040 | Bomb | `time-bomb` | Lorc |
| U+E041 | Portal | `magic-portal` | Lorc |
| U+E042 | Angel wings | `angel-wings` | Lorc |
| U+E043 | Backup | `backup` | Lorc |

## Fractals

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E044 | Vortex | `vortex` | Lorc |
| U+E045 | Rune stone | `rune-stone` | Lorc |
| U+E046 | Crystals | `crystal-cluster` | Lorc |
| U+E047 | Potion | `round-potion` | Caro Asercion |
| U+E048 | Atom | `atom` | Skoll |
| U+E049 | Cog | `cog` | Lorc |
| U+E04A | Puzzle piece | `jigsaw-piece` | Lorc |
| U+E04B | Cube | `cubeforce` | Lorc |
| U+E04C | Falling | `falling` | Sbed |
| U+E04D | Star swirl | `star-swirl` | Lorc |

## Roleplaying

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E04E | Theatre masks | `drama-masks` | Lorc |
| U+E04F | Beer | `beer-stein` | Lorc |
| U+E050 | Wine | `wine-glass` | Lorc |
| U+E051 | Quill | `quill-ink` | Lorc |
| U+E052 | Book | `open-book` | Lorc |
| U+E053 | Scroll | `scroll-unfurled` | Lorc |
| U+E054 | Lyre | `lyre` | Lorc |
| U+E055 | Music | `musical-notes` | Delapouite |
| U+E056 | Rose | `rose` | Lorc |
| U+E057 | Love letter | `love-letter` | Delapouite |
| U+E058 | Handshake | `shaking-hands` | Delapouite |
| U+E059 | Candle | `candle-light` | Lorc |
| U+E05A | Campfire | `campfire` | Lorc |
| U+E05B | Dice | `perspective-dice-six` | Delapouite |
| U+E05C | Wizard hat | `pointy-hat` | Lorc |
| U+E05D | House | `house` | Delapouite |

## Fighting and elements

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E05E | Sword | `broadsword` | Lorc |
| U+E05F | Battle axe | `battle-axe` | Lorc |
| U+E060 | Hammer | `warhammer` | Delapouite |
| U+E061 | Dagger | `plain-dagger` | Lorc |
| U+E062 | Bow | `pocket-bow` | Lorc |
| U+E063 | Staff | `crescent-staff` | Delapouite |
| U+E064 | Pistol | `pistol-gun` | John Colburn |
| U+E065 | Wrench | `spanner` | Lorc |
| U+E066 | Paw print | `paw-print` | Lorc |
| U+E067 | Fire | `fire` | Sbed |
| U+E068 | Lightning | `power-lightning` | Lorc |
| U+E069 | Snowflake | `snowflake-1` | Lorc |
| U+E06A | Water | `water-drop` | Sbed |
| U+E06B | Leaves | `three-leaves` | Lorc |
| U+E06C | Ghost | `ghost` | Lorc |
| U+E06D | Butterfly | `fairy` | Lorc |
| U+E06E | Assassin | `hooded-assassin` | DarkZaitzev |

## Other

### Animals

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E06F | Wolf | `wolf-head` | Lorc |
| U+E070 | Bear | `bear-head` | Delapouite |
| U+E071 | Lion | `lion` | Lorc |
| U+E072 | Eagle | `eagle-head` | Delapouite |
| U+E073 | Owl | `owl` | Lorc |
| U+E074 | Raven | `raven` | Lorc |
| U+E075 | Bat | `bat` | Delapouite |
| U+E076 | Spider | `spider-face` | Carl Olsen |
| U+E077 | Snake | `snake` | Lorc |
| U+E078 | Scorpion | `scorpion` | Lorc |
| U+E079 | Frog | `frog` | Lorc |
| U+E07A | Fox | `fox-head` | Lorc |
| U+E07B | Cat | `cat` | Lorc |
| U+E07C | Dog | `sitting-dog` | Delapouite |
| U+E07D | Pig | `pig` | Skoll |
| U+E07E | Deer | `deer` | Caro Asercion |
| U+E07F | Shark fin | `shark-fin` | Delapouite |
| U+E080 | Octopus | `octopus` | Lorc |
| U+E081 | Crab | `crab` | Lorc |
| U+E082 | Turtle | `turtle` | Lorc |
| U+E083 | Bee | `bee` | Lorc |
| U+E084 | Duck | `duck` | Delapouite |
| U+E085 | Unicorn | `unicorn` | Delapouite |
| U+E086 | Wyvern | `wyvern` | Lorc |

### Creatures

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E087 | Skeleton | `skeleton` | Skoll |
| U+E088 | Zombie | `raise-zombie` | Skoll |
| U+E089 | Vampire | `vampire-dracula` | Delapouite |
| U+E08A | Werewolf | `werewolf` | Lorc |
| U+E08B | Minotaur | `minotaur` | Lorc |
| U+E08C | Centaur | `centaur` | Delapouite |
| U+E08D | Ogre | `ogre` | Delapouite |
| U+E08E | Goblin | `goblin-head` | Delapouite |
| U+E08F | Fairy | `fairy` | Delapouite |
| U+E090 | Mermaid | `mermaid` | Delapouite |
| U+E091 | Golem | `rock-golem` | Delapouite |
| U+E092 | Tentacle | `kraken-tentacle` | Delapouite |
| U+E093 | Slime | `slime` | Delapouite |
| U+E094 | Pumpkin lantern | `pumpkin-lantern` | Lorc |

### Nature

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E095 | Pine tree | `pine-tree` | Lorc |
| U+E096 | Palm tree | `palm-tree` | Delapouite |
| U+E097 | Forest | `forest` | Delapouite |
| U+E098 | Cactus | `cactus` | Delapouite |
| U+E099 | Clover | `clover` | Lorc |
| U+E09A | Maple leaf | `maple-leaf` | Lorc |
| U+E09B | Sunflower | `sunflower` | Delapouite |
| U+E09C | Lotus | `lotus` | Lorc |
| U+E09D | Acorn | `acorn` | Lorc |
| U+E09E | Wheat | `wheat` | Lorc |
| U+E09F | Sun | `sun` | Lorc |
| U+E0A0 | Moon | `moon` | Lorc |
| U+E0A1 | Stars | `star-formation` | Delapouite |
| U+E0A2 | Rain | `raining` | Lorc |
| U+E0A3 | Volcano | `smoking-volcano` | Delapouite |
| U+E0A4 | Mountain | `mountaintop` | Lorc |
| U+E0A5 | Island | `island` | Delapouite |
| U+E0A6 | Wave | `big-wave` | Lorc |
| U+E0A7 | Whirlwind | `whirlwind` | Lorc |
| U+E0A8 | Night sky | `night-sky` | Lorc |

### Food and drink

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E0A9 | Bread | `bread` | Delapouite |
| U+E0AA | Meat | `meat` | Lorc |
| U+E0AB | Hot meal | `hot-meal` | Delapouite |
| U+E0AC | Cheese | `cheese-wedge` | Lorc |
| U+E0AD | Carrot | `carrot` | Delapouite |
| U+E0AE | Strawberry | `strawberry` | Delapouite |
| U+E0AF | Cherry | `cherry` | Delapouite |
| U+E0B0 | Pie | `pie-slice` | Lorc |
| U+E0B1 | Cookie | `cookie` | Delapouite |
| U+E0B2 | Cupcake | `cupcake` | Delapouite |
| U+E0B3 | Pizza | `pizza-slice` | Delapouite |
| U+E0B4 | Teapot | `teapot` | Lorc |
| U+E0B5 | Coffee | `coffee-cup` | Delapouite |
| U+E0B6 | Cauldron | `cauldron` | Lorc |

### Things

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E0B7 | Torch | `torch` | Delapouite |
| U+E0B8 | Lantern | `lantern` | Lorc |
| U+E0BA | Magnifying glass | `magnifying-glass` | Lorc |
| U+E0BB | Binoculars | `binoculars` | Delapouite |
| U+E0BC | Umbrella | `umbrella` | Lorc |
| U+E0BD | Hammer and nails | `hammer-nails` | Lorc |
| U+E0BE | Toolbox | `toolbox` | Delapouite |
| U+E0BF | Scissors | `scissors` | Lorc |
| U+E0C0 | Palette | `palette` | Delapouite |
| U+E0C1 | Camera | `photo-camera` | Delapouite |
| U+E0C2 | Calendar | `calendar` | Delapouite |
| U+E0C3 | Anvil | `anvil` | Lorc |
| U+E0C4 | Anchor | `anchor` | Lorc |
| U+E0C5 | Galleon | `galleon` | Lorc |
| U+E0C6 | Ship's wheel | `ship-wheel` | Delapouite |
| U+E0C7 | Lighthouse | `lighthouse` | Delapouite |
| U+E0C8 | Windmill | `windmill` | Delapouite |
| U+E0C9 | Bridge | `stone-bridge` | Delapouite |
| U+E0CA | Door | `wooden-door` | Lorc |
| U+E0CB | Padlock | `padlock` | Lorc |
| U+E0CC | Signpost | `wooden-sign` | Lorc |
| U+E0CD | Backpack | `knapsack` | Lorc |
| U+E0CE | Present | `present` | Delapouite |
| U+E0CF | Balloons | `balloons` | Lorc |
| U+E0D0 | Party popper | `party-popper` | Delapouite |
| U+E0D1 | Crystal ball | `crystal-ball` | Lorc |
| U+E0D2 | Spell book | `spell-book` | Delapouite |
| U+E0D3 | Playing card | `card-ace-spades` | Aussiesim |
| U+E0D4 | Guitar | `guitar` | Lorc |
| U+E0D5 | Drum | `drum` | Delapouite |
| U+E0D6 | Magnet | `magnet` | Lorc |
| U+E0D7 | Light bulb | `light-bulb` | Lorc |

### Armour

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E0D8 | Breastplate | `breastplate` | Lorc |
| U+E0D9 | Helmet | `barbute` | Lorc |
| U+E0DA | Gauntlet | `gauntlet` | Delapouite |
| U+E0DB | Boots | `boots` | Lorc |
| U+E0DC | Cape | `cape` | Delapouite |
| U+E0DD | Necklace | `gem-necklace` | Lorc |
| U+E0DE | Ring | `diamond-ring` | Delapouite |
| U+E0DF | Queen's crown | `queen-crown` | Lorc |

### People and signs

| Number | Name | Icon | Artist |
|---|---|---|---|
| U+E0E0 | Thumbs up | `thumb-up` | Delapouite |
| U+E0E1 | Thumbs down | `thumb-down` | Delapouite |
| U+E0E2 | Hand | `hand` | Sbed |
| U+E0E3 | Pointing | `pointing` | Lorc |
| U+E0E4 | High five | `high-five` | Lorc |
| U+E0E5 | Strong | `strong` | Lorc |
| U+E0E8 | Thinking | `think` | Delapouite |
| U+E0EA | Surprised | `surprised` | Lorc |
| U+E0EB | Shrug | `shrug` | Delapouite |
| U+E0EC | Sleepy | `sleepy` | Lorc |
| U+E0ED | Heart | `hearts` | Skoll |
| U+E0EE | Broken heart | `broken-heart` | Lorc |
| U+E0EF | Eye | `eyeball` | Lorc |
| U+E0F0 | Person | `person` | Delapouite |
| U+E0F1 | Group | `three-friends` | Delapouite |
| U+E0F2 | Crowd | `minions` | Lorc |
| U+E0F3 | Walk | `walk` | Delapouite |
| U+E0F4 | Upgrade | `upgrade` | Delapouite |
| U+E0F5 | Target | `targeting` | Lorc |
| U+E0F8 | Exit | `exit-door` | Delapouite |
