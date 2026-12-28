# Tests

Each test names what is missing when a variable or a file is not there. The original is in `original/`. `python3 -B tools/map/extract.py` writes its files to `build/map/files/`, and the tests below read them there.

## The rules

`rules/compare.c` runs the original's own program in a small Z80 machine (`original.c`) beside our rules. Both get the same commands, and ours gets the dice of the original. After each command the whole state must be equal: heroes, monsters, rooms, doors, things, finds and flags.

```
mkdir -p build/test
cc -DHOST -O2 -w -Isrc -o build/test/compare test/rules/compare.c src/rules/*.c src/sight/*.c
build/test/compare build/map/files SEED QUEST COMMANDS [-v]
```

QUEST is 0 to 9. With an odd seed the heroes have potions, weapons, artefacts and spells. With bit 1 of the seed, each turn starts on a random square, often beside something that matters. Seed 99 kills a boss: Bellthor in quest 4, the witch lord in quest 9.

`original.c` also plays a script on its own, and writes screens and memory. Its first comment has the commands.

## The sound

`sound/sound.c` compares the registers of the AY in each frame, for each tune (0 to 3) and each effect (0 to 8).

```
cc -DHOST -O2 -w -o build/test/sound test/sound/sound.c src/snd/snd.c
build/test/sound build/map/files tune 1 20000
build/test/sound build/map/files effect 5 80
```

## On the Next

`next/next.py` starts the NEX from NextZXOS on a copy of an SD card image, with a Lua script that presses keys and reads memory. It needs MAME's `tbblue` driver, and two variables: `NEXT_HARNESS`, the folder of pinesy-harness, and `NEXT_IMAGES`, a folder for the copies of the card.

`next/play.lua` has the way through the menus to a quest. These run the release, or the debug build when `debug` comes last:

| Test | What must be true |
|---|---|
| `next/busy.py QUEST` | in the room with the most things, a step has 24 places in 47 frames |
| `next/whole.py exit` | four heroes leave a quest by the stairs, and the title is there again |
| `next/whole.py won` | the witch lord dies, and the two pages of the epilogue come |

`next/download.py` starts with no original on the card. The program must download it and go on. It needs the network and runs at real speed.

## Nothing of the original

`leaks.py` looks for the bytes and the texts of the original in the NEX and in every file that git would take.
