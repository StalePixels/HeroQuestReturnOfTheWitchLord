/* The room of the hero, from the state. */
#include "view.h"

void thing_change(uint8_t n, uint8_t pic);

/* The picture of each sprite number of the original. Some numbers share one. */
uint8_t sprite_picture(uint8_t n)
{
    static const uint8_t of_monster[16] = {
        PIC_MONSTER_0, PIC_MONSTER_1, PIC_MONSTER_2, PIC_MONSTER_3, PIC_MONSTER_4, PIC_MONSTER_5, PIC_MONSTER_6, PIC_MONSTER_7,
        PIC_MONSTER_4, PIC_MONSTER_7, PIC_MONSTER_7, PIC_MONSTER_7, PIC_MONSTER_3, PIC_MONSTER_7, PIC_MONSTER_7, PIC_MONSTER_1
    };

    return n < 16 ? of_monster[n] : PIC_BARBARIAN_16 + (n - 16);
}

/* The point of a square of the view. */
static int16_t square_x(uint8_t n)
{
    int16_t x = orig_byte(0xC05D + 2 * n);

    return x > 240 ? x - 256 : x;
}

static uint8_t square_y(uint8_t n)
{
    return orig_byte(0xC05C + 2 * n);
}

/* One place in the order for each thing: when it is taken, the one before, or the one after. */
static uint8_t taken[96];

static uint8_t order_of(uint8_t o)
{
    if (taken[o + 1]) {
        --o;
        if (taken[o + 1])
            o += 2;
    }
    taken[o + 1] = 1;
    return o + 1;
}

static uint8_t next;

static void thing_add(uint8_t n, uint8_t pic, int16_t x, int16_t y, uint8_t order)
{
    thing_t *t = scene + n;

    t->picture = pic;
    t->x = x;
    t->y = y;
    t->order = order_of(order);
    t->colours = 0;
}

/* Monsters that share a picture have colours of their own: a group of the sprite palette, or 0 for that of the picture. */
const uint8_t colours_of[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0xB0, 0xB0, 0xC0, 0xC0, 0x90, 0xC0, 0xA0, 0xB0 };

static void figure_add(uint8_t n, uint8_t sprite, uint8_t square)
{
    uint8_t w = orig_byte(0xBE80 + 4 * sprite), h = orig_byte(0xBE81 + 4 * sprite);

    thing_add(n, sprite_picture(sprite), square_x(square) + 24 - (w >> 1), square_y(square) + 15 - h, square * 3 + 1);
    if (sprite < 16)
        scene[n].colours = colours_of[sprite];
}

/* A door that stands free, from the original's table: y, x, picture. */
static void door_add(uint16_t a, uint8_t square, uint8_t order)
{
    uint16_t p = orig_word(a + 2);
    uint8_t n = 0;

    if (!p || next == THINGS)
        return;
    for (p -= 0xC5BF; p; p -= 150)
        ++n;
    thing_add(next++, PIC_ROOM_WALL0 + n, square_x(square) + orig_byte(a + 1) - 12, square_y(square) + orig_byte(a) - 50, order);
}

static void walls(uint16_t at, uint8_t n)
{
    uint8_t e = edges[at];
    int16_t x = square_x(n), y = square_y(n) - 39;
    uint8_t secret = (e & (SECRET | OPEN)) == SECRET;

    if (e & 1) {
        if (e & (DOOR_UP | DOOR_LEFT) && !secret)
            door_add(0xB3A4 + (e & 0x1C), n, n * 3);
        return;
    }
    if (e & WALL_UP || (e & DOOR_UP && secret))
        picture(PIC_ROOM_WALL1, x + 24, y);
    if (e & WALL_LEFT)
        picture(PIC_ROOM_WALL0, x, y);
    if (e & DOOR_UP) {
        if (!secret)
            picture(e & OPEN ? PIC_ROOM_WALL3 : PIC_ROOM_WALL2, x + 24, y);
    } else if (e & DOOR_LEFT)
        picture(secret ? PIC_ROOM_WALL0 : e & OPEN ? PIC_ROOM_WALL5 : PIC_ROOM_WALL4, x, y);
}

static void contents(uint16_t at, uint8_t n)
{
    uint8_t t = things[at], w, h;
    uint16_t a;

    if (!t || next == THINGS)
        return;
    if (t < RUBBLE)
        figure_add(next++, monsters[t - 1].name, n);
    else if (t == CHEST || t == THRONE)
        figure_add(next++, t, n);
    else if (t >= FURNITURE) {
        a = 0x87C4 + 6 * (t - FURNITURE);
        w = (orig_byte(a) + 1) * 8;
        h = orig_byte(a + 1);
        thing_add(next++, PIC_FURNITURE_75 + t - FURNITURE, square_x(n) + 24 - (w >> 1) + (int8_t)orig_byte(a + 2),
                  square_y(n) + 15 - h + (int8_t)orig_byte(a + 3), n * 3 + 1);
    }
}

/* The doors on the two near sides of a square. */
static void near_doors(uint16_t at, uint8_t n)
{
    uint8_t e = edges[at + 1];

    if (e & DOOR_LEFT && (e & (SECRET | OPEN)) != SECRET)
        door_add(0xB364 + ((e & 0x1C) | 0x20), n, n * 3 + 2);
    if (at + COLUMNS >= SQUARES)
        return;
    e = edges[at + COLUMNS];
    if (e & DOOR_UP && (e & (SECRET | OPEN)) != SECRET)
        door_add(0xB364 + ((e & 0x1C) | 0x20), n, n * 3 + 2);
}

/* The square of the view that x, y is. */
static uint8_t square_of(uint8_t x, uint8_t y)
{
    return orig_byte(0xB320 + (y - view_y) * 6 + (x - view_x));
}

static uint8_t tile_of(uint8_t t)
{
    if (t == RUBBLE || t == ROOF_FELL)
        return 6;
    if (t == PIT)
        return 5;
    if (t >= STAIRS && t < STAIRS + 4)
        return 1 + t - STAIRS;
    return 0;
}

static void panel_text(void);

/* The original gives each room a paper of its own. Here it is the tone of the stones: indexes 16 to 31. */
static void tint(void)
{
    uint8_t c = orig_byte(0xC0C6 + 4 * view_room) >> 3 & 7, i, full, part;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x10);     /* the first palette of Layer 2, to write and to show */
    ZXN_NEXTREG(REG_PALETTE_INDEX, 16);
    for (i = 0; i < 16; ++i) {
        full = i * 15 >> 5;
        part = i * 11 >> 5;
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, (c & 2 ? full : part) << 5 | (c & 4 ? full : part) << 2 | (c & 1 ? full : part) >> 1);
    }
}

void view_draw(void)
{
    uint8_t n, i;
    uint16_t at, corner;
    hero_t *h;

    copy_screen(PIC_SCREEN_FRAME);
    things_none();
    for (i = 0; i < 96; ++i)
        taken[i] = 0;
    for (i = 0, h = heroes; i < 4; ++i, ++h)
        if (h->here && h->room == view_room)
            figure_add(i, h->sprite, square_of(h->x, h->y));
    next = 4;
    corner = AT(view_x, view_y);
    for (n = 0; n < 30; ++n) {
        at = corner + orig_byte(0xB2E5 + n);
        if (at >= SQUARES || (rooms[at] & ROOM) != view_room)
            continue;
        floor_tile(tile_of(things[at]), square_x(n), square_y(n));
        walls(at, n);
        contents(at, n);
        near_doors(at, n);
    }
    things_ready();
        frame();
    text_clear();
    panel_text();
    things_send();
    tint();
    flip();
}

/* The name plate and the numbers, over the picture at the top left. */
static void panel_text(void)
{
    hero_t *h = HERO;

    text_from = FROM_GAME;
    text_style = MARKED;
    text_x = text_y = 0;
    text_print(orig_word(0xA1A7 + 2 * hero));
    text_style = CLEAR_PAPER;
    text_print(0x8F57);                         /* the signs, then the numbers at their places */
    text_print(0x8EFE);
    text_print(0x8F4D);
    text_colour = 2;
    text_x = 2;
    text_y = 1;
    text_put(0x30 + h->body);
    text_colour = 4;
    text_x = 7;
    text_put(0x30 + h->mind);
    text_colour = 6;
    text_x = 2;
    text_y = 2;
    text_number(h->gold, 4);
    text_colour = 5;
    text_x = 2;
    text_y = 3;
    text_put(moves > 9 ? 0x30 + moves / 10 : '_');
    text_put(0x30 + moves % 10);
}

void view_panel(void)
{
    if (scene[hero].picture != 0xFF)
        panel_text();
}

/* The hero walks from the last square to this one: 12 passes of the original, 48 frames. */
void view_step(void)
{
    static const int8_t way_x[4] = { -1, 1, 1, -1 }, way_y[4] = { -1, 1, -1, 1 };
    static const uint8_t first[4] = { 25, 16, 22, 19 }, walk[6] = { 0, 1, 2, 1, 0, 1 };
    uint8_t d = arg[0], i, sprite = first[d] + 12 * hero, square;
    thing_t *t = scene + hero;
    hero_t *h = HERO;
    int16_t x, y;

    square = square_of(h->x, h->y);
    /* its order is that of the new square at once */
    for (i = 0; i < 96; ++i)
        taken[i] = 0;
    for (i = 0; i < THINGS; ++i)
        if (scene[i].picture != 0xFF && i != hero)
            taken[scene[i].order] = 1;
    t->order = order_of(square * 3 + 1);
    x = square_x(square) + 12;
    y = square_y(square) + 15 - orig_byte(0xBE81 + 4 * h->sprite);
    for (i = 0; i < 48; ++i) {
        if (!(i & 7))
            thing_change(hero, sprite_picture(sprite + walk[i >> 3]));
        else
            frame();
        t->x = x - way_x[d] * ((47 - i) >> 1);
        t->y = y - way_y[d] * ((47 - i) >> 2);
        attributes();
        if ((i & 15) == 8)
            sound(0);
    }
}
