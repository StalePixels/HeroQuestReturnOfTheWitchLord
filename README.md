# Hero Quest: Return of the Witch Lord Enhancer

A mod for the ZX Spectrum Next of the Spectrum game Hero Quest: Return of the Witch Lord, by Gremlin Graphics, with 256-colour pictures, hardware sprites that walk smoothly, and the music and the effects together. All ten quests are here, with the rules, the dice and the texts of the original. The start-up is that of [SPO/OGE](https://github.com/StalePixels/SPOOGE).

<img src="docs/screenshots/room.png" width="256" height="192" alt="The four heroes among a skeleton, a mummy and a zombie"> <img src="docs/screenshots/quest.png" width="256" height="192" alt="Heroes and warriors of chaos in an armoury"> <img src="docs/screenshots/fight.png" width="256" height="192" alt="A blow kills a zombie">

A barbarian, a dwarf, an elf and a wizard go into a dungeon, turn by turn. One to four players share the keys. When all heroes have had their turn, Morcar moves his monsters.

## Get the game

The game is on SPUN, the Next's package manager: [Hero Quest: Return of the Witch Lord Enhancer](https://spun.nextbestnetwork.com/catalogue/fz1hzb). On a Next with SPUN:

```
.spun get fz1hzb
```

Or download the [zip](https://spun.nextbestnetwork.com/catalogue/fz1hzb/download) and copy its files to a folder on the SD card. The game's page is [www.stalepixels.com/dev/spooge/hero_quest_return_of_the_witch_lord](https://www.stalepixels.com/dev/spooge/hero_quest_return_of_the_witch_lord/).

## Start it

Open `HeroQuestReturnOfTheWitchLord.nex` in the NextZXOS Browser. The first run downloads the original disk image through the Next's WiFi and saves it beside the NEX. Later runs need no network. You can also put the file there yourself:

| File | Bytes | CRC32 |
|---|---|---|
| `Hero Quest - Return Of The Witchlord.dsk` | 199680 | `CDAC513E` |

The program checks it at each start, and never writes over a file that is on the card.

## Play

| | Keys | Joystick |
|---|---|---|
| Move | Z left, X right, O up, K down | Kempston, after you choose it in the controls |
| Choose | SPACE | fire |

In the menus, up and down move the bar. The elf chooses one set of spells and the wizard gets three, then you choose a quest.

At the start of a turn the dice roll until you press SPACE. Then an arrow points at the icons around the room, or at a square to walk to:

| Icon | What it does |
|---|---|
| Four arrows | one step |
| Key | opens the doors beside the hero |
| Sword and helmet | attacks a monster that you choose on the map |
| Bag | potions, artefacts, weapons, armour and spells |
| Eye | searches the room for traps and doors, or for treasure |
| Map | what the heroes have seen |
| Lantern | ends the turn |

A hero has one action in each turn. Moves before it are fine, but the action takes the rest of them. Gold buys weapons and armour between the quests. To leave a quest, walk to the stairs.

The page of characters saves a hero to a file of 26 bytes with the hero's name and the ending `.HQ`, in the folder of the NEX, and loads it again.

## Build

You need Docker, git, GNU make and Python 3.9 or later.

```
git submodule update --init
make release        build/release/HeroQuestReturnOfTheWitchLord.nex
make                build/debug/HeroQuestReturnOfTheWitchLord.nex
```

The build does not need the original. To change the pictures, put the disk image in `original/`. `tools/art/` paints them, and [gfx/README.md](gfx/README.md) describes the masks. [AGENTS.md](AGENTS.md) explains the program, [docs/map.md](docs/map.md) the original, and [test/README.md](test/README.md) the tests.

## Licence

The framework in the program, Git Init to Games Hit, is Copyright (c) 2026 Xalior/Stale Pixels, under the [MIT licence](https://github.com/StalePixels/gitinit2gameshit/blob/main/LICENSE).
