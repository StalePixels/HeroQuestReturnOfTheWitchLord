/* What the parts of the game share: the pages, the texts, and the calls between banks. */
#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include <arch/zxn.h>
#include "mem/mem.h"
#include "spooge.h"
#include "rules/rules.h"

/* ---- 8K pages. gfx/pictures.json has 48 to 88 */
#define PAGE_LAYER_A 18         /* 18 to 23: the first Layer 2 buffer */
#define BANK_RULES 12           /* 24, 25 */
#define PAGE_VIEW 31
#define PAGE_LAYER_B 32         /* 32 to 37: the second */
#define PAGE_UI 43
#define PAGE_MENU 44
#define PAGE_SND 45
#define PAGE_ART 46
#define PAGE_SIGHT 47
#define PAGE_GAME 48            /* the original's files */
#define PAGE_SHOP 53
#define PAGE_LEV1 55
#define PAGE_LEV8 57
#define PAGE_MUSIC 59
#define PAGE_PICS 61
#define PAGE_WALL 91
#define PAGE_TILES 89           /* 89, 90: the sprite patterns of the room, before the upload */

/* The window for the original's bytes, and for Layer 2. */
#define SLOT_DATA 3
#define DATA_AT 0x6000

/* Around a call of a page: MMU7 is put back, so the page can use it as a window. */
#define KEEPING(call) (window_keep(), (call), window_back())
void window_keep(void);
void window_back(void);
extern uint8_t arg[6];
extern uint16_t arg_text;

/* ---- time */
extern volatile uint8_t ticks;
void frame(void);
void frames(uint8_t n);

/* ---- keys: the original's bits */
#define KEY_RIGHT 1
#define KEY_LEFT 2
#define KEY_DOWN 4
#define KEY_UP 8
#define KEY_FIRE 16
extern uint8_t joystick;        /* 0: the keys */
uint8_t keys(void);
void keys_free(void);           /* until no key is down */
void fire_wait(void);

/* ---- texts, on the tilemap. x and y count characters of the 256x192 screen */
enum { FROM_GAME, FROM_MENU, FROM_QUEST };
enum { CLEAR_PAPER, PARCHMENT, MARKED };
extern uint8_t text_from, text_style, text_colour, text_x, text_y;
extern uint8_t font;            /* 0 gothic, 1 plain */
void text_setup(void);
void text_clear(void);
void text_put(uint8_t glyph);
void text_blank(uint8_t x, uint8_t y, uint8_t w, uint8_t h);
uint16_t text_print(uint16_t address);  /* the original's codes. Returns the address after it */
void text_number(uint16_t n, uint8_t digits);
uint8_t text_byte(uint16_t address);
#define MENU_TEXT(a) ((uint16_t)((a) - 0x5B00 + 0xDB58))

/* ---- sound */
extern uint8_t music_on;
void sound(uint8_t n);
void tune(uint8_t n);           /* 0 to 3, 0xFF silence */
extern volatile uint8_t effect_asked, tune_asked;

/* ---- page view */
void view_setup(void);
void view_draw(void);
void view_step(void);           /* arg[0]: the direction */
void view_panel(void);
void view_page(void);           /* an empty page: text and Layer 2 */
void view_map(void);
void view_map_marks(void);
void view_fight(void);          /* arg[0]: 0 failed, 1 to 4 a hero is hit, 5 a monster is killed */
void view_portraits(void);      /* arg[0] the hero's sprite, arg[1] the monster's */
void view_flip(void);
void pointer_show(void);
void pointer_hide(void);
/* A parchment that the arrow must be over: in characters. No figure shows there. Width 0: none. */
void view_cover(void);
extern uint8_t cover_x, cover_y, cover_w, cover_h;
extern uint8_t pointer_x, pointer_y;    /* as the original counts them */

/* ---- page ui */
void ui_command(void);          /* arg[0]: the command */
void ui_message(void);          /* arg_text */
void ui_find(void);
void ui_dice(void);
void ui_search(void);
void ui_monster(void);
void ui_target(void);
void ui_again(void);
void ui_things(void);
void ui_map(void);
void ui_fight(void);
void ui_morcar(void);
void ui_line(void);
void ui_death(void);

void *sight_call(void);         /* page sight: line_free(arg[0], arg[1]) to arg[0] */
void *thing_call(void);         /* bank rules: thing_use(arg[1], arg[2]) to arg[0] */

/* ---- page menu */
void menu_main(void);           /* returns when a quest is chosen */
void menu_story(void);
void menu_epilogue(void);

/* ---- main memory: page view for the other pages, and the rules of the page of things */
void show_pointer_hide(void);
void show_pointer_show(void);
void show_draw(void);
void show_fight(void);
void show_map(void);
void show_page(void);
void show_cover(void);
void show_panel(void);
void show_portraits(void);
void thing_choose(void);

#endif
