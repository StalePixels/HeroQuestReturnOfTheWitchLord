/* Pictures on the hidden Layer 2 buffer. */
#include <arch/zxn.h>
#include "dma/dma.h"
#include "view.h"

uint8_t hidden = PAGE_LAYER_B;

static const uint8_t *from;
static uint8_t *to;
static uint8_t count;

/* Copies count bytes and leaves out the transparent ones.
 * C: do { if (*from != SKIP) *to = *from; ++from; ++to; } while (--count); */
static void row_copy(void) __naked __preserves_regs(iyl,iyh)
{
__asm
    ld hl,(_from)
    ld de,(_to)
    ld a,(_count)
    ld c,a
    ld b,#0
    ld a,#0xE3
    ldirx
    ret
__endasm;
}

static void draw(const uint8_t *p, uint8_t w, uint8_t h, int16_t x, int16_t y)
{
    uint8_t cut = 0, page = 0xFF, py;

    count = w;
    if (x < 0) {
        cut = -x;
        x = 0;
    }
    if (cut >= w)
        return;
    count -= cut;
    if (x + count > 256)
        count = 256 - x;
    for (; h; --h, ++y, p += w) {
        if (y < 0 || y > 191)
            continue;
        py = (uint8_t)y >> 5;
        if (py != page) {
            page = py;
            ZXN_NEXTREGA(REG_MMU3, hidden + page);
        }
        from = p + cut;
        to = TARGET + (((uint16_t)(y & 31) << 8) | (uint8_t)x);
        row_copy();
    }
}

void picture(uint8_t n, int16_t x, int16_t y)
{
    static pic_t pic;

    pic_get(n, &pic);
    ZXN_NEXTREGA(REG_MMU7, pic.page);
    draw(SOURCE + pic.off, pic.w, pic.h, x, y);
}

void floor_tile(uint8_t n, int16_t x, int16_t y)
{
    ZXN_NEXTREG(REG_MMU7, PAGE_ART);
    draw(SOURCE + (uint16_t)n * 48 * 24, 48, 24, x, y);
}

void copy_screen(uint8_t n)
{
    static pic_t pic;
    uint8_t i;

    pic_get(n, &pic);
    for (i = 0; i < 6; ++i) {
        ZXN_NEXTREGA(REG_MMU7, pic.page + i);
        ZXN_NEXTREGA(REG_MMU3, hidden + i);
        sp_dma_copy(SOURCE, TARGET, 8192);
    }
}

void fill(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t colour)
{
    for (; h; --h, ++y) {
        ZXN_NEXTREGA(REG_MMU3, hidden + (y >> 5));
        sp_dma_fill(TARGET + (((uint16_t)(y & 31) << 8) | x), w, colour);
    }
}

/* The wall behind the pages: a picture of 128 by 64, repeated. */
void backdrop(void)
{
    uint8_t i, y;
    const uint8_t *p;
    uint8_t *q;

    ZXN_NEXTREG(REG_MMU7, PAGE_WALL);
    for (i = 0; i < 6; ++i) {
        ZXN_NEXTREGA(REG_MMU3, hidden + i);
        p = SOURCE + (i & 1 ? 4096 : 0);
        q = TARGET;
        for (y = 0; y < 32; ++y, p += 128, q += 256) {
            sp_dma_copy(p, q, 128);
            sp_dma_copy(p, q + 128, 128);
        }
    }
}

/* Shows the hidden buffer. The other one is hidden then. */
void flip(void)
{
    ZXN_NEXTREGA(REG_LAYER_2_RAM_BANK, hidden >> 1);
    hidden = hidden == PAGE_LAYER_A ? PAGE_LAYER_B : PAGE_LAYER_A;
}
