/* What the rules ask for, passed on to the pages that do it. In main memory: the rules call from their bank. */
#include <z80.h>
#include "game.h"

uint8_t joystick, music_on = 1;
uint8_t pointer_x = 0x80, pointer_y = 0x78;
uint8_t cover_x, cover_y, cover_w, cover_h;
volatile uint8_t effect_asked = 0xFF, tune_asked = 0xFE;

void sound(uint8_t n)
{
    effect_asked = n;
}

void tune(uint8_t n)
{
    tune_asked = n;
}

/* ---- keys */
static uint8_t row(uint16_t port)
{
    return ~z80_inp(port);
}

uint8_t keys(void)
{
    uint8_t k = 0;

    if (joystick)
        return z80_inp(0x1F) & 0x1F;
    if (row(0x7FFE) & 1) k |= KEY_FIRE;
    if (row(0xFEFE) & 2) k |= KEY_LEFT;
    if (row(0xFEFE) & 4) k |= KEY_RIGHT;
    if (row(0xDFFE) & 2) k |= KEY_UP;
    if (row(0xBFFE) & 4) k |= KEY_DOWN;
    return k;
}

void keys_free(void)
{
    do
        frame();
    while (keys());
}

void fire_wait(void)
{
    do
        frame();
    while (!(keys() & KEY_FIRE));
    keys_free();
}

/* ---- dice: the original takes R, 0 to 127, and works a die out of it */
uint8_t chance(void)
{
    static uint16_t seed = 0xACE1;
    uint8_t bit = (uint8_t)seed & 1;

    seed >>= 1;
    if (bit)
        seed ^= 0xB400;
    return ((uint8_t)seed ^ (uint8_t)(seed >> 8) ^ ticks ^ ZXN_READ_REG(REG_ACTIVE_VIDEO_LINE_L)) & 127;
}

uint8_t die(void)
{
    uint8_t n = chance() >> 1, c = 3;

    /* n steps down from 3, from 1 to 6. No steps are 256. */
    n = n ? n % 6 : 4;
    while (n--)
        if (!--c)
            c = 6;
    return c - 1;
}

uint8_t line_free(uint8_t x, uint8_t y) { arg[0] = x; arg[1] = y; KEEPING(sp_far8((sp_far8_fn_t)sight_call, PAGE_SIGHT)); return arg[0]; }

/* ---- the screen */
uint8_t ask_command(void) { KEEPING(sp_far8((sp_far8_fn_t)ui_command, PAGE_UI)); return arg[0]; }
void ask_view(void) { KEEPING(sp_far8((sp_far8_fn_t)view_draw, PAGE_VIEW)); }
void ask_step(uint8_t d) { arg[0] = d; KEEPING(sp_far8((sp_far8_fn_t)view_step, PAGE_VIEW)); }
void ask_panel(void) { KEEPING(sp_far8((sp_far8_fn_t)view_panel, PAGE_VIEW)); }
void ask_message(uint16_t a) { arg_text = a; KEEPING(sp_far8((sp_far8_fn_t)ui_message, PAGE_UI)); }
void ask_find(uint8_t n) { arg[0] = n; KEEPING(sp_far8((sp_far8_fn_t)ui_find, PAGE_UI)); }
void ask_find_text(uint16_t a) { arg_text = a; KEEPING(sp_far8((sp_far8_fn_t)ui_message, PAGE_UI)); }
void ask_line(uint16_t a) { arg_text = a; arg[0] = 0; KEEPING(sp_far8((sp_far8_fn_t)ui_line, PAGE_UI)); }
void ask_damage(uint8_t n) { arg[0] = n; arg_text = n == 1 ? 0xB6CE : 0xB6F3; KEEPING(sp_far8((sp_far8_fn_t)ui_line, PAGE_UI)); }
void ask_undead(uint8_t n) { arg[0] = n; arg_text = n ? 0xB641 : 0xB679; KEEPING(sp_far8((sp_far8_fn_t)ui_line, PAGE_UI)); }
void ask_death(uint8_t h) { arg[0] = h; KEEPING(sp_far8((sp_far8_fn_t)ui_death, PAGE_UI)); }
void ask_sound(uint8_t n) { sound(n); }
void ask_wait(uint8_t n) { frames(n); }
void ask_dice(uint8_t n) { arg[0] = n; KEEPING(sp_far8((sp_far8_fn_t)ui_dice, PAGE_UI)); }
uint8_t ask_search(void) { KEEPING(sp_far8((sp_far8_fn_t)ui_search, PAGE_UI)); return arg[0]; }
uint8_t ask_monster(void) { KEEPING(sp_far8((sp_far8_fn_t)ui_monster, PAGE_UI)); return arg[0]; }
uint8_t ask_target(uint8_t who) { arg[0] = who; KEEPING(sp_far8((sp_far8_fn_t)ui_target, PAGE_UI)); return arg[0]; }
uint8_t ask_again(void) { KEEPING(sp_far8((sp_far8_fn_t)ui_again, PAGE_UI)); return arg[0]; }
void ask_things(void) { KEEPING(sp_far8((sp_far8_fn_t)ui_things, PAGE_UI)); }
void ask_map(void) { KEEPING(sp_far8((sp_far8_fn_t)ui_map, PAGE_UI)); }
void ask_fight(uint8_t n, uint8_t m) { arg[0] = n; arg[1] = m; KEEPING(sp_far8((sp_far8_fn_t)ui_fight, PAGE_UI)); }
void ask_morcar(uint8_t e) { arg[0] = e; KEEPING(sp_far8((sp_far8_fn_t)ui_morcar, PAGE_UI)); }
void ask_monster_step(uint8_t n) { (void)n; KEEPING(sp_far8((sp_far8_fn_t)view_map_marks, PAGE_VIEW)); frames(6); }

/* ---- the same way from one page to another */
void show_pointer_hide(void) { KEEPING(sp_far8((sp_far8_fn_t)pointer_hide, PAGE_VIEW)); }
void show_pointer_show(void) { KEEPING(sp_far8((sp_far8_fn_t)pointer_show, PAGE_VIEW)); }
void show_draw(void) { KEEPING(sp_far8((sp_far8_fn_t)view_draw, PAGE_VIEW)); }
void show_fight(void) { KEEPING(sp_far8((sp_far8_fn_t)view_fight, PAGE_VIEW)); }
void show_map(void) { KEEPING(sp_far8((sp_far8_fn_t)view_map, PAGE_VIEW)); }
void show_cover(void) { KEEPING(sp_far8((sp_far8_fn_t)view_cover, PAGE_VIEW)); }
void show_page(void) { KEEPING(sp_far8((sp_far8_fn_t)view_page, PAGE_VIEW)); }
void show_panel(void) { KEEPING(sp_far8((sp_far8_fn_t)view_panel, PAGE_VIEW)); }
void show_portraits(void) { KEEPING(sp_far8((sp_far8_fn_t)view_portraits, PAGE_VIEW)); }
void thing_choose(void) { sp_far16(thing_call, SP_BANK16(BANK_RULES)); }
