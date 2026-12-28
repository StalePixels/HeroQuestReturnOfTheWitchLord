/* The other pages: the map, the fight, and an empty one. And the set-up of the screen. */
#include <arch/zxn.h>
#include "sprite/sprite.h"
#include <z80.h>
#include "view.h"

void pointer_make(void);
static uint8_t second;          /* Layer 2 has the palette of the fights */

void view_setup(void)
{
    sp_spr_clip_set(0, 255, 0, 191);
    sp_spr_transparency_set(SKIP);
    /* the lowest sprite on top; the tilemap over the sprites, and they over Layer 2 */
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | 0x40 | RSLS_LAYER_PRIORITY_USL);
    pointer_make();
    pointer_hide();
    things_none();
    backdrop();
    flip();
    backdrop();
    ZXN_NEXTREG(REG_LAYER_2_CONTROL, 0x00);
    z80_outp(0x123B, 0x02);
}

void view_cover(void)
{
    frame();
    attributes();
    /* the sprites over the texts, for the arrow, or under them */
    if (cover_w)
        sp_spr_layers_set(RSLS_SPRITES_VISIBLE | 0x40 | RSLS_LAYER_PRIORITY_SUL);
    else
        sp_spr_layers_set(RSLS_SPRITES_VISIBLE | 0x40 | RSLS_LAYER_PRIORITY_USL);
}

void view_page(void)
{
    backdrop();
    frame();
    pointer_hide();
    things_none();
    attributes();
    text_clear();
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);
    flip();
}

void view_flip(void)
{
    frame();
    ZXN_NEXTREGA(REG_PALETTE_CONTROL, second ? 0x04 : 0x00);
    flip();
}

/* ---- the map */
/* Indexes of the palette `room`: ramps of 16 from tools/art/scenes.py */
#define MAP_PAPER 107           /* a room: bone */
#define MAP_HALL 15             /* a corridor: parchment */
#define MAP_INK 131             /* wood, dark */
#define MAP_EDGE 56             /* silver */
#define MAP_WOOD 135
#define MAP_FOE 40              /* cloth */
#define MAP_STONE 53

static void cell(uint8_t x, uint8_t y, uint16_t from, uint8_t paper, uint8_t ink)
{
    uint8_t i, b, m, *p;

    y = y * 8 + 8;
    ZXN_NEXTREGA(REG_MMU7, hidden + (y >> 5));
    p = SOURCE + (((uint16_t)(y & 31) << 8) | (24 + x * 8));
    for (i = 0; i < 8; ++i, p += 248) {
        b = orig_byte(from + i);
        for (m = 0x80; m; m >>= 1, ++p)
            if (b & m)
                *p = ink;
            else if (paper != SKIP)
                *p = paper;
    }
}

static void furniture(uint8_t x, uint8_t y, uint8_t t)
{
    uint16_t a = 0x9168 + 8 * (uint16_t)(t - FURNITURE), from = orig_word(a + 2);
    uint16_t o = 0x2020 + orig_word(a);         /* so that the row and the column stay positive */
    uint8_t w = orig_byte(a + 6), h = orig_byte(a + 7), i, j, b, m, *p;
    int8_t dx = (int8_t)((uint8_t)o & 31), dy;

    /* the offset counts bytes of a 32-byte row */
    dy = (int8_t)((o >> 5) - 0x101);
    if (dx > 15)
        dx -= 32, ++dy;
    y = y * 8 + 8 + dy;
    x = 24 + (x + dx) * 8;
    for (i = 0; i < h; ++i, ++y)
        for (j = 0; j < w; ++j, ++from) {
            b = orig_shop(from);
            ZXN_NEXTREGA(REG_MMU7, hidden + (y >> 5));
            p = SOURCE + (((uint16_t)(y & 31) << 8) | (uint8_t)(x + j * 8));
            for (m = 0x80; m; m >>= 1, ++p)
                if (b & m)
                    *p = MAP_WOOD;
        }
}

static void map_draw(void)
{
    uint8_t x, y, r, e, t;
    uint16_t at = 0, a;
    static const uint8_t mine[4] = { 38, 87, 167, 121 };

    for (y = 0; y < ROWS; ++y)
        for (x = 0; x < COLUMNS; ++x, ++at) {
            r = rooms[at];
            e = edges[at];
            if (!(r & SEEN)) {
                if (!(r & EDGE_SEEN) || !x) {
                    continue;
                }
                if (y && !(rooms[at - COLUMNS] & SEEN))
                    e &= ~(WALL_UP | DOOR_UP);
                if (!(rooms[at - 1] & SEEN))
                    e &= ~(WALL_LEFT | DOOR_LEFT);
                cell(x, y, 0xADCD + orig_byte(0xBFA0 + (e >> 2)), SKIP, MAP_EDGE);
                continue;
            }
            cell(x, y, 0xADCD + orig_byte(0xBFA0 + (e >> 2)), (r & ROOM) < 0x15 ? MAP_HALL : MAP_PAPER, MAP_INK);
            t = things[at];
            if (!t)
                continue;
            if (t < RUBBLE)
                cell(x, y, orig_word(0xBFF8 + 2 * monsters[t - 1].name), SKIP, MAP_FOE);
            else if (t < CHEST) {
                a = orig_word(0xBFE0 + 2 * (t - RUBBLE));
                if (a >> 8)
                    cell(x, y, a, SKIP, MAP_STONE);
            } else if (t < COVERED)
                cell(x, y, t == THRONE ? 0xAE5D : 0xAE65, SKIP, MAP_WOOD);
            else if (t >= FURNITURE)
                furniture(x, y, t);
        }
    for (t = 0; t < 4; ++t)
        if (heroes[t].here)
            cell(heroes[t].x, heroes[t].y, orig_word(0xC018 + 2 * t), SKIP, mine[t]);
    if (quest == 2)
        cell(monsters[1].x, monsters[1].y, 0xAECD, SKIP, 185);
}

void view_map(void)
{
    backdrop();
    map_draw();
    frame();
    things_none();
    attributes();
    text_clear();
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x00);
    second = 0;
    flip();
}

/* The map again, with its texts as they are. */
void view_map_marks(void)
{
    backdrop();
    map_draw();
    frame();
    flip();
}

/* ---- a fight: the picture in the middle at the top */
void view_fight(void)
{
    static const uint8_t of[6] = { PIC_FIGHT_FAILED, PIC_FIGHT_BARBARIAN, PIC_FIGHT_DWARF, PIC_BLOW_ELF, PIC_FIGHT_WIZARD, PIC_BLOW_KILLED };

    backdrop();
    picture(of[arg[0]], 64, 0);
    frame();
    ZXN_NEXTREG(REG_PALETTE_CONTROL, 0x04);
    flip();
}

/* The two who fight, at the sides. */
void view_portraits(void)
{
    uint8_t n, sprite, h;
    thing_t *t = scene;

    things_none();
    for (n = 0; n < 2; ++n, ++t) {
        sprite = arg[n];
        h = orig_byte(0xBE81 + 4 * sprite);
        t->picture = sprite_picture(sprite);
        t->x = n ? 184 : 48;
        t->y = 128 - h;
        t->order = 1 + n;
        t->colours = sprite < 16 ? colours_of[sprite] : 0;
    }
    things_ready();
    things_send();
}
