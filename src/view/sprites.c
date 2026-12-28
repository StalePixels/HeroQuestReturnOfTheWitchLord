/* Everything that stands in the room, as 4-bit hardware sprites. */
#include <arch/zxn.h>
#include <z80.h>
#include "view.h"

thing_t scene[THINGS];
static uint8_t patterns, shown;

#define FIRST_PATTERN 2                 /* 0 is the pointer */
#define FIRST_SPRITE 1

void things_none(void)
{
    uint8_t i;

    for (i = 0; i < THINGS; ++i)
        scene[i].picture = 0xFF;
}

static const uint8_t *from;
static uint8_t *to;

/* 16 pixels of a byte each to 8 bytes with two in each.
 * C: n = 8; do { *to = from[0] << 4 | (from[1] & 15); from += 2; ++to; } while (--n); */
static void pack16(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld hl,(_from)
    ld de,(_to)
    ld b,#8
pack16_loop:
    ld a,(hl)
    inc hl
    swapnib
    and a,#0xF0
    ld c,a
    ld a,(hl)
    inc hl
    and a,#0x0F
    or a,c
    ld (de),a
    inc de
    djnz pack16_loop
    ld (_from),hl
    ld (_to),de
    ret
__endasm;
}

static void blank16(void)
{
    uint8_t i;

    for (i = 8; i; --i)
        *to++ = 0x33;
}

/* The patterns of thing n, in the pages of patterns. */
void thing_pattern(uint8_t n)
{
    static pic_t pic;
    thing_t *t = scene + n;
    uint8_t c, r, y, line, wide, page, half;
    uint16_t offset;
    const uint8_t *p;

    pic_get(t->picture, &pic);
    ZXN_NEXTREGA(REG_MMU7, pic.page);
    p = SOURCE + pic.off;
    /* the palette group is that of its first colour */
    while (*p == SKIP)
        ++p;
    if (!t->colours)
        t->colours = *p & 0xF0;
    wide = pic.w;
    half = wide & 8;
    offset = (uint16_t)t->first * 128;
    for (r = 0; r < t->rows; ++r)
        for (c = 0; c < t->columns; ++c) {
            page = PAGE_TILES + (uint8_t)(offset >> 13);
            ZXN_NEXTREGA(REG_MMU3, page);
            to = TARGET + (offset & 0x1FFF);
            offset += 128;
            p = SOURCE + pic.off + (uint16_t)r * 16 * wide + c * 16;
            for (y = 0; y < 16; ++y, p += wide) {
                line = r * 16 + y;
                if (line >= pic.h)
                    blank16();
                else if (half && c == t->columns - 1) {
                    /* the last 8 pixels of a row, and 8 of nothing */
                    from = p;
                    pack16();
                    to -= 4;
                    *to++ = 0x33;
                    *to++ = 0x33;
                    *to++ = 0x33;
                    *to++ = 0x33;
                } else {
                    from = p;
                    pack16();
                }
            }
        }
}

void things_ready(void)
{
    static pic_t pic;
    uint8_t i;
    thing_t *t = scene;

    patterns = FIRST_PATTERN;
    for (i = 0; i < THINGS; ++i, ++t) {
        if (t->picture == 0xFF)
            continue;
        pic_get(t->picture, &pic);
        t->columns = ((uint8_t)pic.w + 15) >> 4;
        t->rows = ((uint8_t)pic.h + 15) >> 4;
        t->first = patterns;
        patterns += t->columns * t->rows;
        if (patterns > 128) {
            t->picture = 0xFF;
            patterns = t->first;
            continue;
        }
        thing_pattern(i);
    }
}

static void upload(uint8_t first, uint8_t n)
{
    uint16_t offset = (uint16_t)first * 128;

    z80_outp(0x303B, (first >> 1) | (first & 1 ? 0x80 : 0));
    for (; n; --n, offset += 128) {
        ZXN_NEXTREGA(REG_MMU3, PAGE_TILES + (uint8_t)(offset >> 13));
        z80_otir(TARGET + (offset & 0x1FFF), 0x5B, 128);
    }
}

/* A sprite at x, y is over the parchment. */
static uint8_t covered(int16_t x, int16_t y)
{
    int16_t left = cover_x * 8 + 32, top = cover_y * 8 + 32;

    return cover_w && x + 16 > left && x < left + cover_w * 8 && y + 16 > top && y < top + cover_h * 8;
}

/* All attributes, the nearest thing first: the lowest sprite is on top. */
void attributes(void)
{
    uint8_t i, best = 0, n = FIRST_SPRITE, c, r, pattern;
    int16_t x, y;
    thing_t *t;
    static uint8_t sent[THINGS];

    for (i = 0; i < THINGS; ++i)
        sent[i] = scene[i].picture == 0xFF;
    z80_outp(0x303B, FIRST_SPRITE);
    for (;;) {
        t = 0;
        for (i = 0, c = 0; i < THINGS; ++i)
            if (!sent[i] && scene[i].order >= c) {
                c = scene[i].order;
                best = i;
                t = scene + i;
            }
        if (!t)
            break;
        sent[best] = 1;
        pattern = t->first;
        for (r = 0, y = t->y + 32; r < t->rows; ++r, y += 16)
            for (c = 0, x = t->x + 32; c < t->columns; ++c, x += 16, ++pattern, ++n) {
                z80_outp(0x57, (uint8_t)x);
                z80_outp(0x57, (uint8_t)y);
                z80_outp(0x57, t->colours | (uint8_t)((uint16_t)x >> 8 & 1));
                z80_outp(0x57, (covered(x, y) ? 0x40 : 0xC0) | (pattern >> 1));
                z80_outp(0x57, 0x80 | (pattern & 1 ? 0x40 : 0));
            }
    }
    c = n;
    for (; n < shown; ++n) {
        z80_outp(0x57, 0);
        z80_outp(0x57, 0);
        z80_outp(0x57, 0);
        z80_outp(0x57, 0x40);
        z80_outp(0x57, 0);
    }
    shown = c;
}

void things_send(void)
{
    if (patterns > FIRST_PATTERN)
        upload(FIRST_PATTERN, patterns - FIRST_PATTERN);
    attributes();
}

/* One thing has another picture: made in memory, then sent. */
void thing_change(uint8_t n, uint8_t pic)
{
    scene[n].picture = pic;
    thing_pattern(n);
    frame();
    upload(scene[n].first, scene[n].columns * scene[n].rows);
}

/* ---- the pointer: the original's arrow, sprite 0 */
void pointer_make(void)
{
    uint8_t i, j, m, b, mask;

    z80_outp(0x303B, 0);
    for (i = 0; i < 16; ++i)
        for (j = 0; j < 2; ++j) {
            /* pairs of bytes: the picture, then what stays of the background */
            m = i < 8 ? orig_byte(0xC1A3 + 0x30 + i * 3 + j) : 0xFF;
            b = i < 8 ? orig_byte(0xC1A3 + i * 3 + j) : 0;
            for (mask = 0x80; mask; mask >>= 2) {
                uint8_t v = (b & mask ? 1 : m & mask ? 3 : 2) << 4;
                v |= b & (mask >> 1) ? 1 : m & (mask >> 1) ? 3 : 2;
                z80_outp(0x5B, v);
            }
        }
}

void pointer_show(void)
{
    int16_t x = pointer_x + 20, y = pointer_y + 24;

    z80_outp(0x303B, 0);
    z80_outp(0x57, (uint8_t)x);
    z80_outp(0x57, (uint8_t)y);
    z80_outp(0x57, (uint8_t)((uint16_t)x >> 8 & 1));
    z80_outp(0x57, 0xC0);
    z80_outp(0x57, 0x80);
}

void pointer_hide(void)
{
    z80_outp(0x303B, 0);
    z80_outp(0x57, 0);
    z80_outp(0x57, 0);
    z80_outp(0x57, 0);
    z80_outp(0x57, 0x40);
    z80_outp(0x57, 0);
}
