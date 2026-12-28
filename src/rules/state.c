/* The state of the game. In main memory: every bank reads it. */
#include "rules.h"

hero_t heroes[4];
monster_t monsters[MONSTERS];
uint8_t rooms[SQUARES], edges[SQUARES], things[SQUARES];
uint8_t finds[2 * ROOM_COUNT];
uint8_t visited[ROOM_COUNT];
uint8_t alive[4];
uint8_t gone, quest, won, hero, moves, done, over;
uint8_t view_x, view_y, view_room;
uint8_t deck[26];
uint8_t keys_found, skulls, shields, mist_way, turn_used;
uint8_t walk_square, target_monster, rule_arg;
uint16_t target_at;
