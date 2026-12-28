/* The original's bytes, through the window at 0x6000. In main memory: every bank calls these. */
#include "game.h"

static uint8_t from(uint8_t page, uint16_t o)
{
    ZXN_NEXTREGA(REG_MMU3, page + (uint8_t)((uint8_t)(o >> 8) >> 5));
    return *SP_PTR(DATA_AT + (o & 0x1FFF));
}

uint8_t orig_byte(uint16_t a)
{
    return from(PAGE_GAME, a - 0x6400);
}

uint16_t orig_word(uint16_t a)
{
    uint8_t low = orig_byte(a);

    return low | (uint16_t)orig_byte(a + 1) << 8;
}

uint8_t orig_shop(uint16_t a)
{
    return from(PAGE_SHOP, a - 0xC000);
}

uint8_t orig_quest(uint16_t o)
{
    static uint8_t is = 0xFF;
    static uint16_t at;

    if (is != quest) {
        is = quest;
        at = MENU_TEXT(0x663C) + 2 * quest;
        at = orig_shop(at) | (uint16_t)orig_shop(at + 1) << 8;
    }
    return quest > 4 ? from(PAGE_LEV8, at + o - 0xC000) : from(PAGE_LEV1, at + o - 0xD000);
}

uint8_t text_byte(uint16_t a)
{
    return text_from == FROM_GAME ? orig_byte(a) : text_from == FROM_MENU ? orig_shop(a) : orig_quest(a);
}
