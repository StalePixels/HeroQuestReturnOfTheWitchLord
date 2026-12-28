# HeroQuestReturnOfTheWitchLord

A NEX program for the ZX Spectrum Next, written in C for z88dk with zsdcc. It uses
the framework at `lib/gitinit2gameshit` (the `sp_` functions).

## Where to read

- The framework's `README.md`, then `docs/tools.md` and `docs/getting-started.md`.
- One doc per library folder in the framework's `docs/`. Read a folder's doc
  before you call its functions: it gives each function's arguments, the MMU
  slots and registers it changes, the library functions it calls, and where it
  may be linked.

## How this project is built

- `Makefile` is the hand-written build. It includes `banks.mk`.
- `banks.mk` belongs to `sp.py`. Do not edit it; run `sp.py` to change it.
- `src/main.lst` lists the files compiled into main memory. Each bank has
  `src/<bank>/<bank>.lst`. Paths in a `.lst` are relative to the `.lst`.
  A line `@path.lst` takes in another list; `sp.py lib add` writes one for a
  library function with a list of its own (the framework's docs/tools.md).
- `make` builds `build/debug/HeroQuestReturnOfTheWitchLord.nex`. `make release` builds `build/release/HeroQuestReturnOfTheWitchLord.nex`,
  with zsdcc's slower, deeper register allocator search. Each type builds only
  what changed in its own folder: change type without `make clean`.

## Use sp.py, not hand edits

`sp.py` is `lib/gitinit2gameshit/tools/sp.py`. Run it from this directory.

- `sp.py bank add NAME NUMBER` makes a 16K bank and adds it to `banks.mk`.
  `sp.py bank add NAME PAGE --page` makes an 8K page instead.
- `sp.py bank list` shows main memory and the banks, with their files.
- `sp.py lib add FUNCTION BANK` adds a library function, and every library
  function it calls, to a list. `BANK` is a bank name, a bank number, a page
  name, or `main`. Read its warnings: they quote the doc rules about where the
  function may be linked.
- `sp.py core set VERSION` states the core version the project requires, for
  example 3.03.03. A framework folder that needs a newer core stops the build.
- `sp.py check` compiles every framework file.
- `sp.py size` lists the bytes that each bank and page uses and has free, after
  a build. With a bank or page name, or `main`, it lists what is in it.
- `sp.py trk compile SONG.spm --out FILE` compiles a song for the music player,
  the framework's `tracker` folder (`docs/tracker.md`).

Your own `.c` files go in the `.lst` of the bank, or of main memory, where they
belong. Code in a bank runs at 0xC000; call it from main memory with `sp_far16`
or `sp_far16_ptr`. Code in a page runs at 0xC000 too; call it with `sp_far8` or
`sp_far8_ptr` (see the framework's `docs/mem.md`).

## How this game works

A turn-based game. `docs/map.md` is the reference for every rule, format and address of the original. Read it before a change to the rules.

| Path | Where it runs | What it has |
|---|---|---|
| `src/main.c`, `orig.c`, `text.c`, `asks.c` | main memory | the course of a game, the interrupt, bytes of the original by their address, texts, keys, dice, and the calls between banks |
| `src/rules/` | bank 12, and `state.c` in main memory | the rules. They change the state and never the screen |
| `src/sight/` | page 47 | the line of sight, on a map of one bit for each pixel |
| `src/view/` | page 31 | Layer 2, the sprites, the map |
| `src/ui/` | page 43 | the arrow, the icons, the messages, the pages of a turn |
| `src/menu/` | page 44 | the menus before a quest |
| `src/snd/` | page 45 | the player for the original's tunes and effects |
| `src/art/`, `src/wall/` | pages 46 and 91 | our own pictures: the floor, `data/floor.bin`, and the wall behind the pages, `data/wall.bin` |

**Rules and screen.** The rules are blocking C. When the player must see or decide something, they call an `ask_` function of `src/rules/rules.h`. On the Next, `src/asks.c` passes it to a page. In `test/rules/compare.c`, the test answers it. A new rule needs both.

**Pages.** `src/game.h` has the table. `gfx/pictures.json` has pages 48 to 88: the original's files and the finished pictures. Pages 89 and 90 have the sprite patterns of the room before the upload. `make` does not compare the two tables.

**Windows.** MMU3 is the window for the original's bytes and for Layer 2. Every call of `orig_byte` changes it, so set it again after one. MMU7 is the window for pictures. `KEEPING` puts MMU7 back, because the rules are in MMU6 and MMU7. The interrupt changes MMU6 and MMU7 and puts them back.

**Picture.** Layer 2 has two buffers, pages 18 and 32. A room is drawn on the hidden one, once for each change, and then they flip. Everything that stands in the room is made of 4-bit sprites: figures, furniture, and doors that stand free. The nearest has the lowest sprite number. A thing's order is that of the original. Sprite 0 is the arrow. The texts are over the sprites, except when the arrow must be over a parchment: `view_cover`.

**Colours.** Layer 2 has the palette `room` in its first palette and `fight` in its second. Indexes 16 to 31 of `room` are the stones, and get the tone of each room from the original's table. A sprite picture uses one group of 16 indexes, and never index 3 of it. All figures have the same order of indexes in a group, so another group makes another monster of the same picture: `colours_of` in `src/view/room.c`.

**Painting.** `tools/art/figures.py` and `scenes.py` make the PNGs and the two files in `data/`, from the original in `original/`. After a change: run it, then `tools/masks.py palette` for the set, `tools/masks.py make` and `check`.

**Texts.** They are all read from the original, by address. No source file has one. They are on the tilemap, over everything. A tile is made when a letter is first used in a style, and `text_clear` starts again.

**Time.** A pass of the original is 4 frames. The arrow and the steps are spread over the frames of a pass. The interrupt runs the sound 50 times a second, at 60 Hz too.

**Sound.** The tune is on the first AY and the effects are on the second. The original plays one or the other.

**Faults of the original** are kept. A comment at each says that it is one.

## The original game

The program reads its graphics and data from the original files on the SD card.

**Nothing of the original goes into git, the NEX or a release zip**: no code, no
data, no picture made from it. `.gitignore` covers the original files and the
finished PNGs. Masks and palettes are tracked.

- `game.cfg` has the original files, their size and CRC32, the server, the
  start-up screen's text and colours, and the place of the loading screen.
  `tools/config.py` checks it and writes `src/config.h`.
- A `.z80` file is unpacked to RAM at start-up, from its `page` in `game.cfg` on.
  A place in it is a place in the unpacked memory, in every table, tool and call.
  `tools/originals.py` gives the tools those bytes.
- `src/spooge.h` has the memory plan, the results and the start-up.
- `src/disk/disk.h` is the interface for the game: load a group of pictures and
  its data, load a palette, find a picture, read any bytes of an original file.
- `gfx/pictures.json` has the tables of the pictures and the data.
  `tools/pack.py` writes `src/disk/pics.h` and `src/disk/regions.h` from it.
  `gfx/README.md` describes the tables, the masks and `tools/masks.py`.
- `spooge.mk` has the build rules for all of these. The `Makefile` includes it.

Do not edit `src/config.h`, `src/disk/pics.h` or `src/disk/regions.h`: `make`
writes them. A change to the tables can change the numbers in them.

The pages `boot` (40) and `disk` (41) run at 0xC000. Main memory calls them with
`sp_far8` and `sp_far8_ptr`, and a request or a file name for them is in main
memory. The start-up runs with interrupts off. `src/boot/net.lst` has the
network functions, and `make` leaves it out when no file has an `nbn_path`.

RAM from page 48 up is the game's. `gfx/pictures.json` gives out the pages that
the original's data and pictures use, and `game.cfg` those of a `.z80`.
`src/spooge.h` has the ones below.
