/* The texts: a tilemap over everything, with 4-bit tiles that are made when a letter is first used. */
#include <string.h>
#include "game.h"

#define MAP SP_PTR(0x4000)              /* 40 x 32 cells of 2 bytes */
#define TILES SP_PTR(0x4A00)            /* 112 tiles of 32 bytes */
#define TILE_COUNT 112
#define GLYPHS 0x46

uint8_t text_from, text_style, text_colour, text_x, text_y, font;
static uint8_t tile_of[3][GLYPHS], used;

/* Indexes in each group of 16. text_setup gives them colours. */
#define INDEX_SHEET 0
#define INDEX_RAMP 1                    /* 4 shades, from the top of the letter to its foot */
#define INDEX_SHADOW 5
#define INDEX_INK 6
#define INDEX_BAR 7
#define INDEX_NONE 15

static uint8_t bar_ink = 8;

static uint8_t pixel(uint8_t style, uint8_t row, uint8_t bits, uint8_t above, uint8_t mask)
{
    if (bits & mask)
        return style == PARCHMENT ? INDEX_INK : style == MARKED ? bar_ink : INDEX_RAMP + (row >> 1);
    if (style == PARCHMENT)
        return INDEX_SHEET;
    if (style == MARKED)
        return INDEX_BAR;
    return above & mask ? INDEX_SHADOW : INDEX_NONE;
}

static uint8_t tile_make(uint8_t glyph)
{
    uint8_t row, i, bits, above = 0, mask, *to;
    uint16_t a;

    if (used == TILE_COUNT)
        return 0;
    to = TILES + (uint16_t)used * 32;
    for (row = 0; row < 8; ++row) {
        if (glyph < 0x44) {
            a = 0x220 * font + glyph * 8 + row;
            ZXN_NEXTREG(REG_MMU3, PAGE_PICS);
            bits = *SP_PTR(DATA_AT + a);
        } else
            bits = orig_byte(0xAED5 + glyph * 8 + row);
        for (i = 0, mask = 0x80; i < 4; ++i) {
            *to = pixel(text_style, row, bits, above, mask) << 4;
            mask >>= 1;
            *to++ |= pixel(text_style, row, bits, above, mask);
            mask >>= 1;
        }
        above = bits >> 1;
    }
    return used++;
}

static uint8_t *cell(uint8_t x, uint8_t y)
{
    return MAP + ((uint16_t)(y + 4) * 40 + x + 4) * 2;
}

/* One character, by its code in the original from 0x30 on. */
void text_put(uint8_t glyph)
{
    uint8_t *p, t;

    glyph -= 0x30;
    if (glyph >= GLYPHS || text_x > 31 || text_y > 23)
        return;
    p = cell(text_x++, text_y);
    if (glyph == '_' - 0x30 && text_style == CLEAR_PAPER)
        t = 0;
    else {
        t = tile_of[text_style][glyph];
        if (!t) {
            t = tile_make(glyph);
            tile_of[text_style][glyph] = t;
        }
    }
    p[0] = t;
    p[1] = text_colour << 4;
}

void text_blank(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    for (; h; --h, ++y)
        memset(cell(x, y), 0, w * 2);
}

void text_clear(void)
{
    memset(MAP, 0, 2560);
    memset(tile_of, 0, sizeof tile_of);
    memset(TILES, 0xFF, 32);
    used = 1;
    text_style = CLEAR_PAPER;
    text_colour = 7;
    text_from = FROM_GAME;
}

static void box(uint8_t x, uint8_t y, uint8_t w, uint8_t h)
{
    uint8_t i, j;

    for (j = 0; j < h; ++j) {
        text_x = x;
        text_y = y + j;
        for (i = 0; i < w; ++i)
            if (!j)
                text_put(!i ? 0x60 : i == w - 1 ? 0x62 : 0x61);
            else if (j == h - 1)
                text_put(!i ? 0x65 : i == w - 1 ? 0x67 : 0x66);
            else if (!i || i == w - 1)
                text_put(i ? 0x64 : 0x63);
            else
                ++text_x;
    }
}

uint16_t text_print(uint16_t a)
{
    uint8_t c;

    for (;;) {
        c = text_byte(a++);
        switch (c) {
        case 0: case 0xFA:
            return a;
        case 0xFF:
            text_x = text_byte(a);
            text_y = text_byte(a + 1);
            a += 2;
            break;
        case 0xFC:
            box(text_byte(a), text_byte(a + 1), text_byte(a + 2), text_byte(a + 3));
            a += 4;
            break;
        case 0xFB:
            text_colour = text_byte(a++) & 7;
            break;
        case 0xFE:
            break;
        default:
            text_put(c);
        }
    }
}

void text_number(uint16_t n, uint8_t digits)
{
    static const uint16_t tens[] = { 1, 10, 100, 1000 };
    uint8_t d;

    while (digits--) {
        for (d = 0x30; n >= tens[digits]; ++d)
            n -= tens[digits];
        text_put(d);
    }
}

/* Eight colours as the Spectrum has them, each as a ramp. RRRGGGBB. */
static const uint8_t ramps[8][4] = {
    { 0x49, 0x49, 0x24, 0x24 }, { 0x97, 0x57, 0x2F, 0x07 }, { 0xF6, 0xED, 0xE4, 0xC0 }, { 0xF7, 0xEF, 0xE7, 0xC2 },
    { 0xDD, 0x9D, 0x5C, 0x38 }, { 0xDF, 0x9F, 0x5B, 0x36 }, { 0xFE, 0xFC, 0xF4, 0xD0 }, { 0xFF, 0xFF, 0xDB, 0x92 }
};

void text_setup(void)
{
    uint8_t c, i;

    ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_TILEMAP_PALETTE_0);
    for (c = 0; c < 8; ++c) {
        ZXN_NEXTREGA(REG_PALETTE_INDEX, c << 4);
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0xF9);     /* the parchment */
        for (i = 0; i < 4; ++i)
            ZXN_NEXTREGA(REG_PALETTE_VALUE_8, ramps[c][i]);
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0x00);
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0x40);     /* ink */
        ZXN_NEXTREGA(REG_PALETTE_VALUE_8, ramps[c][2]);
        ZXN_NEXTREG(REG_PALETTE_VALUE_8, 0x00);
    }
    text_clear();
    ZXN_NEXTREG(REG_TILEMAP_BASE_ADDRESS, 0x00);
    ZXN_NEXTREG(REG_TILE_DEFINITIONS_BASE_ADDRESS, 0x0A);
    ZXN_NEXTREG(REG_TILEMAP_TRANSPARENCY_INDEX, 15);
    ZXN_NEXTREG(REG_TILEMAP_CONTROL, 0x81);      /* on, 40 x 32, over the ULA */
}
