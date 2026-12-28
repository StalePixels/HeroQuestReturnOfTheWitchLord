# Map of the original

Where each thing is in `Hero Quest - Return Of The Witchlord.dsk`, how to decode it, and what the game does with it. `tools/map/map.json` has every item with its place in the file, `tools/map/check.py` decodes them all, and `tools/map/original.py` turns an address into a place. Addresses are hexadecimal, and are those of the running game.

## The disk

An extended DSK with one side of nine 512-byte sectors in each track. Track 0 is blank. The +3DOS directory starts on track 1, with blocks of 1K. Every file has a +3DOS header of 128 bytes.

| File | Bytes | Address | Bank of the 128K | What |
|---|---|---|---|---|
| `NEWONE.BIN` | 2048 | 4000 | | the loader: +3DOS calls that load the other files |
| `GAME.BIN` | 39934 | 6400 | main | program, texts, tables, small pictures. Starts at 6400 |
| `LEV1.BIN` | 12286 | D000 | 1 | quests 0 to 4 |
| `LEV8.BIN` | 16382 | C000 | 3 | quests 5 to 9 |
| `MUSIC.BIN` | 16382 | C000 | 4 | player, tunes, effects, four fight pictures |
| `SHOP.BIN` | 16382 | C000 | 6 | screen frame, menu program, furniture |
| `PICS.BIN` | 3392 | C000 | 7 | two fonts, two fight pictures |

The disk has no BASIC loader and no loading screen. Nothing is packed or scrambled.

`SHOP.BIN` has a program that the game copies from DB58 to 5B00 before each quest. Its addresses here are those after the copy. The last bytes of it, from 6CA8, are the start of the furniture.

## The screen

The play area is an isometric room of at most 30 squares. The game draws in a buffer at E700, 32 bytes by 176 lines, and copies it to the screen in each pass. Lines 176 to 191 are not in the buffer.

- **Frame:** `SHOP` C000, a whole screen with its attributes. The white diamond in the middle has black ink on bright white. Everything in the room is dark lines on white.
- **Squares of the view:** 30, in five rows along each axis. B2E5 has the offset of each square in the quest's grid from the corner of the view, back to front. C020 has the place of its floor tile in the buffer, C05C the point (y, x) that things stand on.
- **Rooms:** C0C4, four bytes for each number: the view's corner x and y, the colours of the room's cells (black ink on a paper of its own), and a flag that the game sets when the hero first enters.
- **Diamond:** C170 has 17 runs of attributes that get the colours of the room: address, length less 1. In these cells a set bit of the frame is the dark outside.
- **Floor tiles:** seven, five from E4A8 and two at FF01 (open pit) and FF79 (rubble), 120 bytes and 24 lines each. Line n has as many bytes as 8A78 says (4 to 6 and back to 4), so a tile is a diamond. BF88 has the tile of contents 30 to 3B: rubble for 30 and 31, plain floor for hidden traps, the open pit for 33, and the four parts of the stairs. The view's square 10 loses the first byte of each line, because it is at the left edge.
- **Walls and doors:** ten pictures of 24x50 from C5BF: the left wall, the upper wall, the upper door shut and open, the left door shut and open, and then the two free doors, each shut and open. The walls are drawn with OR.
- **Places:** the top left of a square's tile is its point in C05C: y, then x, with a sign (square 10 is at -8). A wall picture is 39 lines above it, at the same x for the left side and 24 to the right for the upper side. A figure is in the middle, 24 to the right, with its lowest line 14 below. Furniture is there too, moved by its own x and y.
- **Door pictures as objects:** B364 and B3A4, by bits 2 to 4 of an edge: y, x, address. The picture's top left is 50 lines above y and 12 to the left of x. The doors on the two near sides of a square come from B364, with bit 5 set in the index. B3A4 is for an edge with bit 0: it has no wall picture. A secret door that is not open is drawn as a wall.
- **Sprites:** BE80, 66 records of width in pixels, height, address. 0 to 15 are the monsters by type, 16 to 27 the barbarian, 28 to 39 the dwarf, 40 to 51 the elf, 52 to 63 the wizard, 64 the chest, 65 the throne of the last quest. A hero has two directions seen from the front and two from the back, three steps each.
- **Furniture:** 87C4, 17 records for contents 4B to 5B: kind (width is kind + 1 bytes), height, y and x to add, address in `SHOP`. `SHOP` FCDC to FF4B has the small pictures for the map, with 9168 as their table: offset on the screen, address, length, width, height.
- **Outline of a sprite:** nothing in the data says what is transparent. The game makes a mask at 6800: a pixel of the background stays when no pixel of the sprite is within two of it to the left or right in the same byte. So there is a white edge around each line.
- **Order:** walls first, then a list of 14 things (6AA2, 18 bytes each). Their second byte is three times the square, plus 1 for a thing on a square and plus 0 or 2 for a door. The lowest is drawn first. Two things with one place go to the next free place.
- **Pointer:** C1A3, 16x8, an arrow with a mask, in two positions of a byte.
- **Fonts:** `PICS` C000 (gothic) and C220 (plain), 68 characters of 8 lines from code 30. The game copies the one in use to AED5. A digit is its own code. `:` is a full stop, `;` a comma, `<` gold, `=` an apostrophe, `>` an exclamation mark, `@` an equals sign, `[` attack, `\` moves, `]` body, `^` mind, `_` a space, 60 to 67 a box, 68 to 6F a parchment, 70 and 71 the results of a fight, 72 and 73 the ends of a hero's name.
- **Fight pictures:** 128x64 with 128 attributes after the pixels. `MUSIC` ED00 a blow that failed, F180 the wizard hit, F600 the dwarf, FA80 the barbarian; `PICS` C440 the elf, C8C0 a monster killed. 9792 has the hero's picture: address, bank.

## Texts

A text for the routine at 8AB5 has these codes:

| Code | Meaning |
|---|---|
| FF x y | go to a character square |
| FC x y w h | a box |
| FB c | colour of what follows |
| FE | inverse |
| FA | end, colour off |
| 00 | end |

A message for 8C8D is x, y, width, height, then the letters. It has a border of parchment, so it is two larger each way.

B142 has the name of each type of monster, B206 the name of each content from 30 on by number in B235, A1A7 the plate of each hero, 7776 their names for the map. B2C1 has the gold finds: three digits as text, then the amount. The quest names are in the menu program at 6872, the equipment with its prices at 6946.

## A quest

663C, in the menu program, has the address of each quest. The first five are in bank 1, the others in bank 3.

| Offset | Bytes | What |
|---|---|---|
| 0 | 494 | the grid, 26 by 19: bits 0 to 5 the room of the square, 0 for solid rock. Bit 6: seen. Bit 7: its upper edge is seen |
| 512 | 494 | the edges: bit 7 a wall on the upper side, bit 6 a wall on the left side, bit 5 a door on the upper side, bit 4 a door on the left side, bits 2 and 3 the state of the door, bit 0 no wall there on the map |
| 1024 | 12 | for each hero: x, y, sprite |
| 1036 | 86 | what a search finds in each room: 43 bytes for treasure, 43 for traps. A number is an entry of 8D9B |
| 1122 | 11 | offsets from here and lengths: story text, monsters, objects, and the number of objects |
| 1133 | | the objects: x, y, content. The monsters: 10 bytes each. The text |

A door is closed with bits 2 and 3 clear, open with bit 2, secret with bit 3. A search makes a secret door an open one.

Contents of a square, in a grid of its own at 6600:

| Content | What |
|---|---|
| 01 to 20 | monster of that number |
| 30, 31 | blocked: rubble, and a roof that fell |
| 32, 33 | hidden pit, open pit |
| 34 | spear trap |
| 35, 36 | falling roof, and the trap of a chest or room |
| 38 to 3B | the stairs, four squares |
| 40, 41 | chest, throne |
| 42 to 4A | covered by furniture |
| 4B to 5B | furniture, on the square nearest to the player |

## Heroes

Four records of 26 bytes at A701: barbarian, dwarf, elf, wizard.

| Byte | What | Barbarian | Dwarf | Elf | Wizard |
|---|---|---|---|---|---|
| 0 | in the game | | | | |
| 1, 2, 3 | x, y, room | | | | |
| 4, 5 | address of its edges | | | | |
| 6 | body | 8 | 7 | 6 | 4 |
| 7 | mind | 2 | 3 | 4 | 6 |
| 8 | sprite | | | | |
| 9, 10 | gold | 0 | 0 | 0 | 0 |
| 11, 12 | spells: bits 0 to 5 of each byte, 1 to 6 and then 7 to 12 | | | 3 | 9 |
| 13 | artefacts | | | | |
| 14 | weapons, bit 0 staff, then short sword, broad sword, battle axe, crossbow, hand axe, spear | | | | |
| 15 | armour, bit 0 shield, helmet, chain mail, armour. Bit 5: no defence. Bit 6: a key of Agrain. Bit 7: toolkit | | bit 7 | | |
| 16 | potions, bit 0 strength, resilience, healing, healing, holy water, speed, heroic brew | | | | |
| 17, 18, 19 | the weapon, artefact and armour in use | | | | |
| 20 | attack dice with no weapon | 3 | 2 | 2 | 1 |
| 21 | defence dice | 2 | 2 | 2 | 2 |
| 22 | the spell to cast, from 1 | | | | |
| 23 | the potions in use | | | | |
| 24 | spells on the hero, below | | | | |
| 25 | number | 0 | 1 | 2 | 3 |

Byte 24: bit 0 veil of mist, bit 1 asleep, bit 2 tempest, bit 3 swift wind, bit 4 courage, bit 5 walks through rock in this turn, bit 6 rock skin, bit 7 walks through rock in the next turn.

## The turn

6DA9 is the round: each hero in turn (6DF2), then Morcar (99E2), until every hero is dead or out (6EC7).

1. The hero loses the turn when tempest is on (it goes away), or when asleep: a die, and 6 wakes the hero. A hero who wakes plays.
2. The dice for the moves: 2, or 1 with armour in use or a key of Agrain, doubled by a potion of speed and by swift wind, 6 at most. The dice roll on the screen until a key, a pass at a time. The sum is the number of moves.
3. The hero moves, and can do one action: attack, cast a spell, search for treasure, or search for traps and doors. Moves after an action are not possible when the hero moved before it. An action after moves takes away the moves that are left.
4. The turn ends with the icon.

Flags of a turn at A6A7: bit 0 the hero moved, bit 1 an action is done, bit 2 no more moves.

**A move** (8230 left, 82B6 right, 833C up, 83CB down) needs a move left, no wall, and nothing on the square, except contents 32 to 3F. A step through a closed door opens it. A step back through the door that the hero used last is not possible in the same turn. Walls stop nobody who walks through rock, but solid rock does.

A door shows the room behind it when the hero opens it (7216 with the icon, for each door of the hero's square; 8540).

A click on the floor (6FF3) finds the nearest square of the view: half the distance in x plus the distance in y, halved. The hero then walks along one line when the square is in line, and the walk stops at a trap or at something in the way.

**Traps**, on the step to their square (9EF3, 9F0D):

| Content | Becomes | What happens |
|---|---|---|
| 32 | 33 | the hero falls into the pit: 1 body point, and no more moves |
| 33 | 33 | a fight die: a skull is safe, any other falls as above |
| 34 | 34 | the roof falls: the square to the right of the hero gets rubble (31). A hero on that square rolls 3 dice for show, and loses 1 body point |
| 35 | 35 | nothing |
| 36 | 00 | a fight die: a skull is safe, any other is a spear: 1 body point, and no more moves |

The dwarf's toolkit (7DE8, 9DFC) disables a trap on the hero's square or beside it, and clears a fallen roof (31). It has a die that nobody sees: the game compares the wrong register, so it always works for the dwarf, and for another hero fails once in 128 times.

**Stairs:** a hero on content 38 to 3B is out of the dungeon and safe. Its record's byte 0 becomes 0 and the hero can play the next quest.

## Dice

98D5: R gives a value from 0 to 127. Half of it, or 256 for 0, is the number of times that a counter goes down from 3, from 1 it goes to 6. The result, less 1, is 0 to 5.

A77D, for a fight die: three skulls (0), two white shields (1), one black shield (2). A skull hits. A hero defends with white shields, a monster with black ones.

## Fights

**A hero attacks** (727A, 73F6, 9679). The player points at a monster on the map. A line of sight is drawn from the hero to the monster, and a wall or a closed door in it stops the attack. The weapon decides the rest:

| Weapon | Bit | Attack dice | Can hit |
|---|---|---|---|
| none | | byte 20 | beside |
| staff | 0 | 2 | beside and diagonal |
| short sword | 1 | 2 | beside and diagonal |
| broad sword | 2 | 3 | beside |
| battle axe | 3 | 4 | beside |
| crossbow | 4 | 3 | far only: beside and diagonal are too close |
| hand axe | 5 | 2 | beside, or far: then it is lost |
| spear | 6 | 2 | beside and diagonal, or far: then it is lost |

A783 has a byte for each weapon, the spear first: bits 0 and 1 the dice less 1, bit 5 lost when thrown, bits 4 and 6 far, bit 7 diagonal. A thrown weapon is also lost when the line of sight is not free. Orcs bane has 2 dice and gives a second attack on a monster with the name orc, once in a turn. The spirit blade has 3 dice, and 4 against the names skeleton, zombie and mummy. A potion of strength gives 2 dice more and courage 2 more, for one attack. A heroic brew gives a second attack.

The line of sight (7DF7) is a line of pixels between the middles of the two squares, drawn on the map of what the heroes have seen, with no figures on it. A pixel that is already set stops it, except in the last three steps.

The witch lord (type 14) can only be hurt with the spirit blade: any other attack has 0 dice. A statue (flag bit 6, bit 0 clear) cannot be hurt: the attack fails, and the weapon and the artefact in use break. The death mist (flag bit 7) cannot be hurt.

A monster dies from one hit more than its shields. Monsters have one body point.

**A monster attacks** (95F8, 9642, 7527). Defence dice of a hero: byte 21, or 4 with Borin's armour or armour, 3 with chain mail; 1 more for a shield, 1 more for a helmet; 2 more for resilience, for one attack; 2 more for rock skin, for one attack. The hits less the shields are lost from the body. A hero with 0 dies, and the gold and things are lost with the hero.

Types of monster, at A78E: moves, attack dice, defence dice, and what happens at the death.

| Type | Moves | Attack | Defence |
|---|---|---|---|
| 0 goblin | 10 | 2 | 1 |
| 1 orc | 8 | 3 | 2 |
| 2 fimir | 6 | 3 | 3 |
| 3 warrior of chaos | 6 | 3 | 4 |
| 4 skeleton | 6 | 2 | 2 |
| 5 zombie | 4 | 2 | 3 |
| 6 mummy | 4 | 3 | 4 |
| 7 sorcerer | 6 | 4 | 4 |
| 8 spirit | 8 | 4 | 3 |
| 9 death mist | 6 | 4 | 3 |
| 10 Bellthor | 6 | 6 | 4 |
| 11 Skulmar | 8 | 5 | 6 |
| 12 doomguard | 6 | 4 | 6 |
| 13 Kessandra | 6 | 4 | 6 |
| 14 witch lord | 10 | 5 | 6 |
| 15 statue | 8 | 3 | 2 |

The death of Bellthor makes stairs at (14, 7), (14, 8), (15, 7) and (15, 8), and clears (13, 7) and (13, 8). The death of the witch lord ends the game: the two pages of the epilogue follow the quest.

## Monsters

32 records of 10 bytes at 6BB6. Record 0 is the monster that a search can bring.

| Byte | What |
|---|---|
| 0 | 01 seen, 81 not seen yet, 00 dead |
| 1, 2, 3 | x, y, room |
| 4, 5 | address of its square in the grid |
| 6 | bit 0 a normal monster, bit 1 tempest, bit 2 asleep, bit 6 statue, bit 7 death mist |
| 7 | body in the high four bits, mind in the low |
| 8 | name and picture |
| 9 | type, for the table of dice. It can differ from the name |

A monster comes into play when a hero sees its room or its square.

**Morcar's turn** (99E2, 9A65), for each monster in play:

1. Asleep: it wakes when R is exactly 5, a fault of the game that makes sleep last about 128 turns, and does nothing in this turn otherwise. Tempest: it loses this turn.
2. The heroes in their order. A hero counts who is in the same room and has no veil of mist.
3. The monster walks to the hero, one square at a time, first along the longer distance, and along the other when something is there. It stops beside the hero and attacks. The number of moves of its type has no effect, because the test for it (9C3B) reads a flag that is never set.
4. When it cannot come to this hero, it tries the next.

A monster that cannot reach anybody stays where it is. Its path is worked out first (6A8E) and then shown.

The death mist walks 6 squares of its own way through everything: 9CCB has six directions, each with its end. It wounds a hero on the same square by 1 with no defence.

After Morcar, the veils of mist end.

The last quest has two monsters more than the 32 that the game places. They never appear.

## Spells

Twelve, with the number of 7AB0. 7AA4 says who can be the target: bit 0 a hero, bit 1 a monster, bit 2 a door.

| | Spell | Element | Effect |
|---|---|---|---|
| 1 | veil of mist | water | monsters do not see the hero until the end of Morcar's turn |
| 2 | water of healing | water | 4 body points, up to the start value |
| 3 | sleep | water | the target sleeps |
| 4 | tempest | air | the target loses its next turn |
| 5 | swift wind | air | twice the dice for the next moves |
| 6 | genie | air | opens a door, or attacks with 5 dice |
| 7 | courage | fire | 2 attack dice more |
| 8 | ball of flame | fire | 2 hits, one less for each of 2 dice that shows a white shield |
| 9 | fire of wrath | fire | 1 hit, not with a white shield on one die |
| 10 | pass through rock | earth | the hero walks through walls |
| 11 | rock skin | earth | 2 defence dice more |
| 12 | heal body | earth | 4 body points |

Sleep fails with a white shield on one die. A spell on a monster needs a line of sight. The witch lord deflects every spell. A spell is used up by the attempt, except on the witch lord.

Faults around the spells: a click on an empty row of the list uses up the action; a target on the hero's own square, other than the hero, is never in sight; the wand of recall gives a second spell in a turn, and with it the moves are possible again.

The elf has one of the four elements and the wizard three; the players choose before each quest.

## Search

**Traps and doors** (857C, 7AFB): marks the traps, opens the secret doors of the room and shows them. **Treasure** (855F, 7AD0): not while a monster is in the room. Each room once. A room with a chest or another fixed thing gives that (8D9B). Otherwise the game takes the next of 25 numbers, which it mixed before the quest (923A) by swaps of neighbours, with bits of the ROM from a random place:

| Number | Find | Goes back |
|---|---|---|
| 0 to 8 | gold, B2C1 | yes |
| 9 to 13 | a potion: two of healing, and one each of speed, resilience and strength, in the order of 8226 | |
| 14, 15 | heroic brew, holy water | |
| 16 | nothing | |
| 17 to 19 | a trap: 1 body point | yes |
| 20 to 24 | a monster comes and attacks at once | yes |

A number that goes back is put at the end of the row.

Fixed things: 200, 250, 300, 350 or 500 gold, two chests of 200, healing and 100 gold, two potions of healing, a trap in a chest and the same chest without it, a key of Agrain, which lies on a bench. There are four keys in quest 3, for 100 gold each.

## Menus

5B00: play, buy equipment, create characters, set controls. Up and down move the bar, fire chooses.

- **Create characters:** for each hero alive or dead, insert disk to load a character, a new name of six letters, save. A new hero has the start values.
- **Equipment:** twelve things: the weapons, the armour and the toolkit. 6608 has four bytes for each: the bit in byte 15, the bit in byte 14, and the price. The wizard can only buy the staff and the toolkit. Nobody can buy a thing twice.
- **Controls:** 1 joystick or keys, 2 music or effects, 3 the font, 0 back.
- **Quest:** ten names. Any quest can be played.

Keys: Z left, X right, O up, K down, SPACE fire. A joystick is a Kempston.

## Time

One pass of the play loop (6E65) is 283600 T-states and waits for the interrupt: 4 frames, 12.5 passes a second. The pointer moves 4 pixels across and 2 down in a pass. A step of a hero is 12 passes. In every second one the hero moves 4 pixels across and 2 down, because squares are 24 by 12 apart, and the pictures go 1, 2, 3, 2, 1, 2 (BDFC). So a step takes 0.96 seconds. Waits are in frames: 200 after a message, 150 after a page.

## Sound

`MUSIC` D388 is called with A: 0 each frame, 1 also each frame, 2 start tune D, 3 fade, 4 effect E, 5 silence. C000 has pointers to four tunes, C002 to nine effects, C004 to the instruments. Music and effects are never on together: 6FD3 chooses.

- **Tune:** speed and three channels. A channel is a list of patterns. Codes: 00 to 5F a note, 60 loop end, 61 loop start, 62 call, 63 jump, 64 transpose, 65 stop, 80 to BF length, C0 to DF instrument, E0 slide, E1 to EF volume, F0 and up speed, FF end of the pattern.
- **Instrument:** noise length and pitch, vibrato, two arpeggio tables, volume envelope as pairs of time and level.
- **Effect:** priority, then streams for tone, noise and volume of one channel.
- **Notes:** DC08, 96 periods.

| Effect | When |
|---|---|
| 0 | a door |
| 1 | a spell |
| 2, 3 | a blow that failed, a blow that hit |
| 5 | the dice |
| 6 | a choice |
| 7 | out of the dungeon |

## What no code uses

`check.py` lists the bytes that are in no item. They are the headers of the disk and its tracks, the +3DOS headers, the directory, and leftovers from the authors' tools: after the quests in `LEV1` and `LEV8`, from E304 to ECFF in `MUSIC`, and E5 filler at the ends of the files. C263 to C5BE in `GAME` is data with no pointer to it. Which program made the leftovers is unknown.
