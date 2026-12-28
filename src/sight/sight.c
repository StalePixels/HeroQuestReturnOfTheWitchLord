/* The map of what the heroes have seen, one bit for each pixel, as the original
 * draws it. The line of sight runs over it. 32 bytes to a row, as on its screen. */
#include <string.h>
#include "rules/rules.h"

#define TOP 0x100                               /* a row of squares above the map */
static uint8_t bits[TOP + 0x1300 + 0x100];

static void tile_put(uint16_t o, uint16_t from, uint8_t add)
{
    uint8_t i, b;

    for (i = 0; i < 8; ++i, o += 32, ++from) {
        b = orig_byte(from);
        bits[o] = add ? bits[o] | b : b;
    }
}

static void furniture_put(uint16_t o, uint8_t t)
{
    uint16_t a = 0x9168 + (uint16_t)(t - FURNITURE) * 8, from;
    uint8_t w = orig_byte(a + 6), h = orig_byte(a + 7), i;

    o += orig_word(a);
    from = orig_word(a + 2);
    for (; h; --h, o += 32)
        for (i = 0; i < w; ++i, ++from)
            bits[o + i] |= orig_shop(from);
}

#define BLOB 0xB0FD

static void map_make(void)
{
    uint8_t x, y, r, e, t;
    uint16_t at = 0, o, a;

    memset(bits, 0, sizeof bits);
    for (y = 0; y < ROWS; ++y)
        for (x = 0; x < COLUMNS; ++x, ++at) {
            r = rooms[at];
            e = edges[at];
            o = TOP + y * 256 + 3 + x;
            if (!(r & SEEN)) {
                if (!(r & EDGE_SEEN) || !x)
                    continue;
                if (y && !(rooms[at - COLUMNS] & SEEN))
                    e &= ~(WALL_UP | DOOR_UP);
                if (!(rooms[at - 1] & SEEN))
                    e &= ~(WALL_LEFT | DOOR_LEFT);
                tile_put(o, 0xADCD + orig_byte(0xBFA0 + (e >> 2)), 0);
                continue;
            }
            tile_put(o, 0xADCD + orig_byte(0xBFA0 + (e >> 2)), 0);
            t = things[at];
            if (!t)
                continue;
            if (t < RUBBLE)
                tile_put(o, BLOB, 1);
            else if (t < CHEST) {
                if (t < PIT_HIDDEN) {
                    a = orig_word(0xBFE0 + 2 * (t - RUBBLE));
                    if (a >> 8)
                        tile_put(o, a, 1);
                }
            } else if (t < COVERED)
                tile_put(o, t == THRONE ? 0xAE5D : 0xAE65, 1);
            else if (t >= FURNITURE)
                furniture_put(o, t);
        }
    for (x = 0; x < 4; ++x)
        if (heroes[x].here && x != hero)
            tile_put(TOP + heroes[x].y * 256 + 3 + heroes[x].x, BLOB, 1);
    if (quest == 2)
        tile_put(TOP + monsters[1].y * 256 + 3 + monsters[1].x, BLOB, 1);
}

/* From the hero to a square. The sum is a byte, as in the original, so a very long line can bend. */
static uint8_t sight_free(uint8_t tx, uint8_t ty)
{
    uint8_t x = HERO->x * 8 + 4, y = HERO->y * 8 + 4, dx, dy, sum = 0, n, bit, steep;
    int8_t sx, sy;
    uint16_t o;

    map_make();
    tx = tx * 8 + 4;
    ty = ty * 8 + 4;
    sx = tx > x ? 1 : tx < x ? -1 : 0;
    sy = ty > y ? 1 : ty < y ? -1 : 0;
    dx = tx > x ? tx - x : x - tx;
    dy = ty > y ? ty - y : y - ty;
    if (!dx && !dy)
        return 0;           /* the hero's own square is never in sight: a fault of the original */
    steep = dy >= dx;
    for (n = steep ? dy : dx; n; --n) {
        if (steep) {
            sum += dx;
            if (sum >= dy) {
                sum -= dy;
                x += sx;
            }
            y += sy;
        } else {
            sum += dy;
            if (sum >= dx) {
                sum -= dx;
                y += sy;
            }
            x += sx;
        }
        o = TOP + (uint16_t)y * 32 + 3 + (x >> 3);
        bit = 0x80 >> (x & 7);
        if (bits[o] & bit && n >= 4)
            return 0;
        bits[o] |= bit;
    }
    return 1;
}

#ifndef HOST
extern uint8_t arg[6];

/* From the rules, in another bank. */
void *sight_call(void)
{
    arg[0] = sight_free(arg[0], arg[1]);
    return 0;
}
#else
uint8_t line_free(uint8_t x, uint8_t y) { return sight_free(x, y); }
#endif
