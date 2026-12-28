/* The rules of the game: the state, and what the rules ask of the screen.
 *
 * The rules change the state and never the picture. They call the ask_ functions
 * when the player must see or decide something. docs/map.md has every rule. */
#ifndef RULES_H
#define RULES_H

#include <stdint.h>

#define COLUMNS 26
#define ROWS 19
#define SQUARES (COLUMNS * ROWS)
#define AT(x, y) ((uint16_t)(y) * COLUMNS + (x))

/* rooms[]: the room, and what the heroes have seen of the square */
#define ROOM 0x3F
#define SEEN 0x40
#define EDGE_SEEN 0x80

/* edges[] */
#define WALL_UP 0x80
#define WALL_LEFT 0x40
#define DOOR_UP 0x20
#define DOOR_LEFT 0x10
#define SECRET 0x08
#define OPEN 0x04

/* things[]: 1 to 32 a monster */
#define RUBBLE 0x30
#define ROOF_FELL 0x31
#define PIT_HIDDEN 0x32
#define PIT 0x33
#define ROOF 0x34
#define SPEAR 0x36
#define STAIRS 0x38
#define CHEST 0x40
#define THRONE 0x41
#define COVERED 0x42
#define FURNITURE 0x4B

typedef struct {
    uint8_t here, x, y, room;
    uint8_t body, mind, sprite;
    uint16_t gold, spells;                  /* spells 1 to 6 in the low byte, 7 to 12 in the high one */
    uint8_t artefacts, weapons, armour, potions;
    uint8_t weapon, artefact, worn;         /* in use */
    uint8_t attack, defence;
    uint8_t casting, drunk, under;          /* the spell to cast from 1, potions in use, spells on the hero */
} hero_t;

/* hero_t.armour */
#define SHIELD 1
#define HELMET 2
#define CHAIN 4
#define PLATE 8
#define NO_DEFENCE 0x20
#define AGRAIN 0x40
#define TOOLKIT 0x80
/* hero_t.weapons */
#define STAFF 1
#define SHORT_SWORD 2
#define BROAD_SWORD 4
#define BATTLE_AXE 8
#define CROSSBOW 0x10
#define HAND_AXE 0x20
#define A_SPEAR 0x40
/* hero_t.artefacts */
#define BORIN 1
#define WAND 2
#define TALISMAN 4
#define ORCS_BANE 8
#define BLADE_OF_SPIRIT 0x10
/* hero_t.potions */
#define STRENGTH 1
#define RESILIENCE 2
#define HEALING 4
#define HEALING2 8
#define HOLY_WATER 0x10
#define SPEED 0x20
#define BREW 0x40
/* hero_t.under */
#define VEIL 1
#define ASLEEP 2
#define TEMPEST 4
#define SWIFT 8
#define COURAGE 0x10
#define THROUGH_ROCK 0x20
#define ROCK_SKIN 0x40
#define THROUGH_NEXT 0x80

typedef struct {
    uint8_t here, x, y, room, flags, body, name, type;
} monster_t;

/* monster_t.here */
#define UNSEEN 0x80
/* monster_t.flags */
#define NORMAL 1
#define M_TEMPEST 2
#define M_ASLEEP 4
#define STATUE 0x40
#define MIST 0x80
/* monster_t.name */
#define ORC 1
#define SKELETON 4
#define MUMMY 6
#define WITCH_LORD 14

#define MONSTERS 32
#define ROOM_COUNT 43
#define NOBODY 0xFF

/* ---- the state, in main memory */
extern hero_t heroes[4];
extern monster_t monsters[MONSTERS];
extern uint8_t rooms[SQUARES], edges[SQUARES], things[SQUARES];
extern uint8_t finds[2 * ROOM_COUNT];       /* treasure, then traps */
extern uint8_t visited[ROOM_COUNT];
extern uint8_t alive[4];                    /* 0xFF: can play the next quest */
extern uint8_t gone;                        /* a bit for each hero who is dead or out */
extern uint8_t quest, won;
extern uint8_t hero;                        /* whose turn it is */
extern uint8_t moves, done, over;           /* of the turn */
#define MOVED 1
#define ACTED 2
#define NO_MOVES 4
extern uint8_t view_x, view_y, view_room;   /* the room that the player sees */
extern uint8_t deck[26];                    /* the finds to come, 0xFF ends them */
extern uint8_t keys_found;
extern uint8_t skulls, shields;             /* of the last fight */
extern uint8_t mist_way;

/* what a rule calls with an argument from another bank */
extern uint8_t rule_arg;

/* ---- the original's tables: a byte or a word of GAME.BIN, by its address */
uint8_t orig_byte(uint16_t address);
uint16_t orig_word(uint16_t address);
uint8_t orig_shop(uint16_t address);        /* a byte of SHOP.BIN */
uint8_t orig_quest(uint16_t offset);       /* a byte of the quest */

/* ---- commands of the player */
enum {
    DO_NOTHING, DO_LEFT, DO_RIGHT, DO_UP, DO_DOWN,
    DO_WALK,                    /* to walk_square */
    DO_DOORS, DO_SEARCH, DO_FIGHT, DO_THINGS, DO_MAP, DO_END
};
extern uint8_t walk_square;     /* 0 to 51, from the table at B2E5 */

/* ---- what the rules ask for */
uint8_t chance(void);           /* 0 to 127, the original's R */
uint8_t die(void);              /* 0 to 5 */
uint8_t ask_command(void);
void ask_view(void);            /* the room of view_room has changed */
void ask_step(uint8_t direction);       /* the hero walks one square: from there to here */
void ask_panel(void);           /* body, gold and moves have changed */
void ask_message(uint16_t address);     /* a parchment with the text at this address */
void ask_find(uint8_t n);       /* the parchment of a find with its own words: gold 0 to 8, potion 9 to 15 */
void ask_find_text(uint16_t address);    /* the parchment of a find in a chest */
void ask_line(uint16_t address);        /* a whole page with a line of text */
void ask_damage(uint8_t n);     /* the spell inflicts n */
void ask_undead(uint8_t n);     /* n monsters went with the holy water */
void ask_death(uint8_t h);
void ask_sound(uint8_t n);
void ask_wait(uint8_t frames);
void ask_dice(uint8_t count);   /* rolls until the player stops them, sets moves */
uint8_t ask_search(void);       /* 0 nothing, 1 traps and doors, 2 treasure */
uint8_t ask_monster(void);      /* a monster on the map from 1, or 0 */
uint8_t ask_target(uint8_t who);        /* bits of 7AA4. A hero 0 to 3, 5 a monster, 6 a door. target_at has the square */
uint8_t ask_again(void);
void ask_things(void);          /* the page of the hero's things. It can choose a spell: heroes[hero].casting */
void ask_map(void);
void ask_fight(uint8_t n, uint8_t by_monster);  /* the page of a fight: monster n */
void ask_morcar(uint8_t end);
void ask_monster_step(uint8_t n);
extern uint8_t target_monster;  /* from 1 */
extern uint16_t target_at;

/* ---- the rules */
void quest_start(void);         /* after the quest is in its arrays */
void round_play(void);          /* until every hero is dead or out */
void hero_command(uint8_t command);
void morcar_play(void);

/* inside */
void stop_walk(void);
void room_enter(void);
void room_show(uint16_t at);
void look_around(uint8_t x, uint8_t y);
void redraw(void);
uint8_t room_at(uint16_t at);
void room_corner(uint8_t r);
uint8_t dice_skulls(uint8_t n);
void hero_dies(uint8_t h);
void hero_leaves(void);
void monster_dies(uint8_t n);
void monster_fights(uint8_t n, uint8_t h);
uint8_t line_free(uint8_t x, uint8_t y);
void do_fight(void);
void do_things(void);
void do_search(void);
uint8_t square_state(uint8_t x, uint8_t y, uint8_t h, uint8_t room);
void act(void);
/* the page of things: a row of a list. Each gives 1 when something changed */
enum { LIST_POTIONS, LIST_ARTEFACTS, LIST_WEAPONS, LIST_SPELLS, LIST_ARMOUR, LIST_TOOLKIT };
uint8_t thing_use(uint8_t list, uint8_t row);
uint8_t thing_bit(uint16_t have, uint8_t row);
extern uint8_t turn_used;       /* bit 0 the second blow of orcs bane, bit 1 the second spell of the wand */

#define HERO (heroes + hero)
#endif
