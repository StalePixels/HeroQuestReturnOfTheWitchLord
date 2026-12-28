/* The player: the pointer, the icons, the messages and the pages of a turn. */
#include "game.h"

/* ---- the pointer. The original moves it 4 pixels across and 2 down in a pass of 4
 * frames, and twice as fast from the seventh pass on. */
static uint8_t held_x, held_y, half;

/* The size of a turn of the pointer in this frame. */
static void pointer_move(void)
{
    uint8_t k = keys(), i;

    half ^= 1;
    if (k & (KEY_LEFT | KEY_RIGHT)) {
        if (held_x < 24)
            ++held_x;
        for (i = held_x < 24 ? 1 : 2; i; --i)
            if (k & KEY_RIGHT) {
                if (pointer_x < 0xFC)
                    ++pointer_x;
            } else if (pointer_x > 0x0C)
                --pointer_x;
    } else
        held_x = 0;
    if (k & (KEY_UP | KEY_DOWN)) {
        if (held_y < 24)
            ++held_y;
        if (half || held_y == 24) {
            if (k & KEY_UP) {
                if (pointer_y > 0x08)
                    --pointer_y;
            } else if (pointer_y < 0xAE)
                ++pointer_y;
        }
    } else
        held_y = 0;
    show_pointer_show();
}

/* The character square under the pointer. */
static uint8_t point_x(void) { return (uint8_t)(pointer_x - 12) >> 3; }
static uint8_t point_y(void) { return (uint8_t)(pointer_y - 2) >> 3; }

/* One frame. 1 when the player has fired. */
static uint8_t fired(void)
{
    frame();
    pointer_move();
    if (!(keys() & KEY_FIRE))
        return 0;
    keys_free();
    return 1;
}

static uint8_t inside(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t a = point_x(), b = point_y();

    return a >= x && a < x + w && b >= y && b < y + h;
}

/* ---- a command, from the icons around the room or a square of it */
void ui_command(void)
{
    static const uint8_t what[10] = { DO_LEFT, DO_DOWN, DO_UP, DO_RIGHT, DO_SEARCH, DO_END, DO_MAP, DO_THINGS, DO_FIGHT, DO_DOORS };
    uint8_t i, x, y, dx, dy, n = 0xFF;
    uint16_t a, sum;

    arg[0] = DO_NOTHING;
    while (!fired())
        ;
    x = point_x();
    y = point_y();
    for (i = 0, a = 0xB105; i < 10; ++i, a += 6)
        if (x >= orig_byte(a) && x < orig_byte(a + 1) && y >= orig_byte(a + 2) && y < orig_byte(a + 3)) {
            arg[0] = what[i];
            return;
        }
    if (moves && !(done & NO_MOVES)) {
        /* the nearest square of the view: half the way across and the way down, both halved */
        for (i = 0; i < 52; ++i) {
            dx = orig_byte(0xC05D + 2 * i) + 0x24;
            dy = orig_byte(0xC05C + 2 * i) + 0x0C;
            dx = dx > pointer_x ? dx - pointer_x : pointer_x - dx;
            dy = dy > pointer_y ? dy - pointer_y : pointer_y - dy;
            sum = ((dx >> 1) + dy) >> 1;
            if (sum <= n) {
                n = sum;
                walk_square = i;
            }
        }
        arg[0] = DO_WALK;
    }
}

/* ---- parchments */
static void parchment(uint16_t a, uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t i, j;

    text_style = PARCHMENT;
    text_colour = 7;
    for (j = 0; j < h + 2; ++j) {
        text_x = x;
        text_y = y + j;
        for (i = 0; i < w + 2; ++i)
            if (!j)
                text_put(!i ? 0x68 : i == w + 1 ? 0x6A : 0x69);
            else if (j == h + 1)
                text_put(!i ? 0x6D : i == w + 1 ? 0x6F : 0x6E);
            else if (!i)
                text_put(0x6B);
            else if (i == w + 1)
                text_put(0x6C);
            else
                text_put(text_byte(a++));
    }
    text_style = CLEAR_PAPER;
}

static void sheet(uint16_t a)
{
    text_from = FROM_GAME;
    parchment(a + 4, text_byte(a), text_byte(a + 1), text_byte(a + 2), text_byte(a + 3));
}

/* A parchment to choose from: the arrow is over it. */
static void sheet_choose(uint16_t a)
{
    sheet(a);
    cover_x = orig_byte(a);
    cover_y = orig_byte(a + 1);
    cover_w = orig_byte(a + 2) + 2;
    cover_h = orig_byte(a + 3) + 2;
    show_cover();
}

static void choose_end(void)
{
    show_pointer_hide();
    cover_w = 0;
    show_cover();
}

static void sheet_end(void)
{
    show_draw();
}

void ui_message(void)
{
    show_pointer_hide();
    sheet(arg_text);
    frames(200);
    sheet_end();
}

/* A find with words of its own: gold 0 to 8, a potion 9 to 13, the brew and the holy water. */
void ui_find(void)
{
    uint8_t n = arg[0], i;
    uint16_t a, b;

    show_pointer_hide();
    if (n < 9) {
        sheet(0xAA69);
        text_style = PARCHMENT;
        text_x = orig_byte(0xAA69) + 3;
        text_y = orig_byte(0xAA6A) + 2;
        a = 0xB2C1 + 4 * n;
        for (i = 0; i < 3; ++i)
            text_put(orig_byte(a + i));
        text_style = CLEAR_PAPER;
    } else if (n < 14) {
        sheet(0xAA8B);
        text_style = PARCHMENT;
        a = 0xAB8F + 4 * (n - 9);
        b = orig_word(a);
        text_x = orig_byte(0xAA8B) + 1 + (0xAAB0 - 0xAA8F) % 22;
        text_y = orig_byte(0xAA8C) + 1 + (0xAAB0 - 0xAA8F) / 22;
        for (i = 0; i < 10; ++i)
            text_put(orig_byte(b + i));
        b = orig_word(a + 2);
        text_x = orig_byte(0xAA8B) + 1 + (0xAAC8 - 0xAA8F) % 22;
        text_y = orig_byte(0xAA8C) + 1 + (0xAAC8 - 0xAA8F) / 22;
        for (i = 0; i < 31; ++i) {
            if (text_x == orig_byte(0xAA8B) + 23) {
                text_x -= 22;
                ++text_y;
            }
            text_put(orig_byte(b + i));
        }
        text_style = CLEAR_PAPER;
    } else
        sheet(n == 14 ? 0xAAE7 : 0xAB3F);
    frames(200);
    sheet_end();
}

/* ---- the dice of the moves: they roll, a throw in each pass, until a key */
void ui_dice(void)
{
    uint8_t n = arg[0], i, sum;

    keys_free();
    for (;;) {
        sum = 0;
        for (i = 0; i < n; ++i)
            sum += die() + 1;
        moves = sum;
        show_panel();
        sound(5);
        for (i = 0; i < 4; ++i) {
            frame();
            if (keys() & KEY_FIRE) {
                keys_free();
                frames(10);
                return;
            }
        }
    }
}

void ui_search(void)
{
    sheet_choose(0xAD04);
    for (;;)
        if (fired()) {
            if (inside(10, 13, 11, 1)) {
                arg[0] = 1;
                break;
            }
            if (inside(10, 14, 11, 1)) {
                arg[0] = 2;
                break;
            }
        }
    choose_end();
    sheet_end();
}

/* ---- the map */
#define NOTHING 0xFF
static uint8_t map_x, map_y;
static uint16_t map_at;

/* The square of the map under the pointer: 0 when it is none that the heroes have seen. */
static uint8_t map_square(void)
{
    map_x = (uint8_t)(pointer_x - 0x24) >> 3;
    map_y = (uint8_t)(pointer_y - 0x0C) >> 3;
    if (pointer_x < 0x24 || pointer_y < 0x0C || map_x >= COLUMNS || map_y >= ROWS)
        return 0;
    map_at = AT(map_x, map_y);
    return rooms[map_at] & SEEN;
}

static uint8_t named;

static void name_print(uint16_t a)
{
    text_colour = 7;
    text_x = 3;
    text_y = 21;
    text_print(a);
}

/* The name of what is under the pointer, on the bottom line. */
static void map_name(void)
{
    uint8_t t, i, n;
    uint16_t a = 0xB235;

    if (map_square()) {
        t = things[map_at];
        if (t && t < RUBBLE)
            a = orig_word(0xB142 + 2 * monsters[t - 1].name);
        else if (t && (t < PIT_HIDDEN || t >= STAIRS)) {
            n = orig_byte(0xB206 + t - RUBBLE);
            a = 0xB235 + 10 * n;
        } else
            for (i = 0; i < 4; ++i)
                if (heroes[i].here && heroes[i].x == map_x && heroes[i].y == map_y) {
                    a = orig_word(0x7776 + 2 * i);
                    break;
                }
    }
    t = (uint8_t)a ^ (uint8_t)(a >> 8);
    if (t != named) {
        named = t;
        text_from = FROM_GAME;
        text_style = CLEAR_PAPER;
        name_print(a);
    }
}

static void map_open(void)
{
    show_pointer_hide();
    show_map();
    named = 0;
}

void ui_map(void)
{
    map_open();
    while (!fired())
        map_name();
    show_pointer_hide();
}

static void things_page(uint8_t mask);

void ui_monster(void)
{
    uint8_t t;

    for (;;) {
        map_open();
        text_print(0xB471);
        for (;;) {
            map_name();
            if (!fired())
                continue;
            if (point_y() == 21) {
                if (point_x() >= 23 && point_x() < 29) {
                    arg[0] = 0;
                    goto end;
                }
                if (point_x() >= 14 && point_x() < 20) {
                    things_page(orig_byte(0x7F71 + hero) & 0x57);
                    break;
                }
                continue;
            }
            if (map_square()) {
                t = things[map_at];
                if (t && t < RUBBLE) {
                    arg[0] = t;
                    goto end;
                }
            }
        }
    }
end:
    show_pointer_hide();
}

void ui_target(void)
{
    uint8_t who = arg[0], t, i;

    map_open();
    for (;;) {
        map_name();
        if (!fired())
            continue;
        if (map_square()) {
            target_at = map_at;
            t = things[map_at];
            if (t && t < RUBBLE) {
                if (who & 2) {
                    target_monster = t;
                    arg[0] = 5;
                    break;
                }
                continue;
            }
            if (who & 1 && (!t || (t >= PIT_HIDDEN && t < STAIRS))) {
                for (i = 0; i < 4; ++i)
                    if (heroes[i].here && heroes[i].x == map_x && heroes[i].y == map_y)
                        break;
                if (i < 4) {
                    arg[0] = i;
                    break;
                }
            }
        } else if (who & 4 && pointer_x >= 0x24 && map_x < COLUMNS && map_y < ROWS) {
            target_at = AT(map_x, map_y);
            arg[0] = 6;
            break;
        }
    }
    show_pointer_hide();
}

void ui_again(void)
{
    sheet_choose(0xAD36);
    for (;;)
        if (fired()) {
            if (inside(10, 5, 2, 1)) {
                arg[0] = 0;
                break;
            }
            if (inside(19, 5, 3, 1)) {
                arg[0] = 1;
                break;
            }
        }
    choose_end();
}

/* ---- the page of things */
static void list(uint16_t names, uint8_t count, uint16_t have, uint16_t in_use, uint8_t x, uint8_t y)
{
    text_x = x;
    text_y = y;
    for (; count; --count, names += 2, have >>= 1, in_use >>= 1)
        if (have & 1) {
            text_style = in_use & 1 ? MARKED : CLEAR_PAPER;
            text_x = x;
            text_print(orig_word(names));
            ++text_y;
        }
    text_style = CLEAR_PAPER;
}

static void things_draw(uint8_t mask)
{
    hero_t *h = HERO;
    uint8_t i, spells = 0, c;

    text_clear();
    text_print(0xB456);
    if (h->armour & AGRAIN)
        text_print(0xB461);
    for (i = 0; i < 8; ++i) {
        if (!(mask & 1 << i))
            continue;
        if (i == 7) {
            if (h->armour & TOOLKIT)
                text_print(0xB445);
            continue;
        }
        text_print(orig_word(0x9315 + 4 * i));
        text_colour = 7;
        switch (i) {
        case 0: list(0x9424, 7, h->potions, h->drunk, 1, 1); break;
        case 1: list(0x946B, 5, h->artefacts, h->artefact, 15, 1); break;
        case 2: case 6: list(0x94BA, 7, h->weapons, h->weapon, 1, 10); break;
        case 4: list(0x9509, 4, h->armour & 15, h->worn, 15, 13); break;
        case 3: case 5:
            list(0x9531, 6, h->spells & 0x3F, 0, 15, 8);
            for (c = 1, spells = 0; c & 0x3F; c <<= 1)
                if (h->spells & c)
                    ++spells;
            list(0x957A, 6, h->spells >> 8, 0, 15, 8 + spells);
            break;
        }
    }
}

/* The list of thing_use in each section. The place of a section is in the table at 7F31: x, end, y, end. */
static const uint8_t lists[8] = { LIST_POTIONS, LIST_ARTEFACTS, LIST_WEAPONS, LIST_SPELLS, LIST_ARMOUR, LIST_SPELLS, LIST_WEAPONS, LIST_TOOLKIT };

static void things_page(uint8_t mask)
{
    uint8_t i, x, y;
    uint16_t p;

    show_pointer_hide();
    show_page();
    things_draw(mask);
    for (;;) {
        if (!fired())
            continue;
        x = point_x();
        y = point_y();
        if (inside(15, 18, 4, 1))
            break;
        for (i = 0, p = 0x7F31; i < 8; ++i, p += 6)
            if (mask & 1 << i && x >= orig_byte(p) && x < orig_byte(p + 1) && y >= orig_byte(p + 2) && y < orig_byte(p + 3)) {
                arg[1] = lists[i];
                arg[2] = y - orig_byte(p + 2);
                thing_choose();
                if (arg[0] == 2)
                    goto end;
                if (arg[0])
                    things_draw(mask);
                break;
            }
    }
end:
    show_pointer_hide();
}

void ui_things(void)
{
    things_page(orig_byte(0x7F6D + hero));
}

/* ---- pages with lines of text */
void ui_line(void)
{
    uint8_t n = arg[0];

    show_pointer_hide();
    if (arg_text != 0xB549 || !text_x)
        show_page();
    text_print(arg_text);
    if (arg_text == 0xB641) {
        text_x = orig_byte(0xB65F);
        text_y = orig_byte(0xB660);
        text_x = 1;
        text_y = 21;
        text_colour = 3;
        if (n > 9)
            text_put(0x31);
        text_put(0x30 + n % 10);
    } else if (arg_text == 0xB6F3 && n != 2) {
        text_x = 20;
        text_y = 21;
        text_colour = 3;
        text_put(0x30 + n);
    }
    if (arg_text == 0xB641 || arg_text == 0xB679)
        frames(150);
}

void ui_death(void)
{
    show_pointer_hide();
    show_page();
    text_colour = 6;
    text_print(orig_word(0xB719 + 2 * arg[0]));
    frames(200);
}

/* ---- the page of a fight */
static void body_mind(uint8_t x, uint8_t body, uint8_t mind)
{
    text_x = x + 5;
    text_y = 18;
    text_colour = 2;
    text_put(0x30 + body);
    text_x = x + 5;
    text_y = 19;
    text_colour = 4;
    text_put(0x30 + mind);
}

static void dice_signs(uint8_t x, uint8_t n, uint8_t sign, uint8_t colour)
{
    text_x = x;
    text_y = 20;
    text_colour = colour;
    while (n--) {
        text_put(sign);
        sound(5);
        frames(8);
    }
}

void ui_fight(void)
{
    uint8_t n = arg[0], by_monster = arg[1], who = by_monster ? rule_arg : hero;
    hero_t *h = heroes + who;
    monster_t *m = monsters + n;

    show_pointer_hide();
    show_page();
    arg[0] = h->sprite;
    arg[1] = m->name;
    show_portraits();
    text_style = MARKED;
    text_x = 3;
    text_y = 16;
    text_print(orig_word(0xA1A7 + 2 * who));
    text_colour = 6;
    text_x = 20;
    text_y = 16;
    text_put(0x72);
    text_print(orig_word(0xB142 + 2 * m->name));
    text_put(0x73);
    text_style = CLEAR_PAPER;
    text_print(0xAD71);
    body_mind(4, h->body, h->mind);
    body_mind(22, m->body >> 4, m->body & 15);
    frames(25);
    dice_signs(4, by_monster ? shields : skulls, by_monster ? 0x71 : 0x70, 5);
    dice_signs(22, by_monster ? skulls : shields, by_monster ? 0x70 : 0x71, 3);
    frames(25);
    if (skulls > shields) {
        arg[0] = by_monster ? 1 + who : 5;
        arg_text = by_monster ? 0xB486 : 0xB4BD;
    } else {
        arg[0] = 0;
        arg_text = by_monster ? 0xB4A0 : 0xB4D7;
    }
    show_fight();
    text_print(arg_text);
    sound(skulls > shields ? 3 : 2);
    if (skulls > shields)
        body_mind(by_monster ? 4 : 22, by_monster ? (h->body > skulls - shields ? h->body - (skulls - shields) : 0) : 0, by_monster ? h->mind : m->body & 15);
    frames(150);
}

void ui_morcar(void)
{
    show_pointer_hide();
    if (!arg[0]) {
        show_map();
        text_print(0xA177);
        frames(150);
        return;
    }
    show_map();
    text_print(0xA18F);
    frames(100);
}
