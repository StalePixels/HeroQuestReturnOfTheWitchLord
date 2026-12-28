/* The start, the clock, and the course of a game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "irq/irq.h"
#include "game.h"
#include "snd/snd.h"

volatile uint8_t ticks;
uint8_t arg[6];
uint16_t arg_text;

static uint8_t vectors[32 + 31];
static uint8_t sixty, sixth;

static void frame_interrupt(void)
{
    uint8_t seven;

    ++ticks;
    /* The sound has 50 steps a second at 60 Hz too. */
    if (sixty && ++sixth == 6) {
        sixth = 0;
        return;
    }
    seven = ZXN_READ_REG(REG_MMU7);
    ZXN_NEXTREG(REG_MMU7, PAGE_MUSIC);
    sp_far8((sp_far8_fn_t)snd_frame, PAGE_SND);
    ZXN_NEXTREGA(REG_MMU7, seven);
}

void frame(void)
{
    uint8_t n = ticks;

    while (n == ticks)
        intrinsic_halt();
}

void frames(uint8_t n)
{
    while (n--)
        frame();
}

/* What MMU7 had before each call of a page that has not come back yet. */
static uint8_t kept[8], kept_count;

void window_keep(void)
{
    kept[kept_count++] = sp_mmu_slot_get(7);
}

void window_back(void)
{
    sp_mmu_slot_map(7, kept[--kept_count]);
}

static void failed(void)
{
    ZXN_NEXTREG(REG_FALLBACK_COLOR, 0xE0);
    for (;;)
        ;
}

/* A new party, as the original's tables have it. */
static void party(void)
{
    uint8_t n;
    uint16_t a = 0xA701;
    hero_t *h = heroes;

    for (n = 0; n < 4; ++n, ++h, a += 26) {
        h->body = orig_byte(a + 6);
        h->mind = orig_byte(a + 7);
        h->gold = orig_word(a + 9);
        h->armour = orig_byte(a + 15);
        h->attack = orig_byte(a + 20);
        h->defence = orig_byte(a + 21);
        alive[n] = 0xFF;
    }
}

int main(void)
{
    uint8_t n;

    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    for (n = 0; n < GROUP_LOADING; ++n)
        if (load_group(n) != SPO_OK)
            failed();
    load_palette(SET_ROOM, RPC_SELECT_LAYER_2_PALETTE_0);
    load_palette(SET_FIGHT, RPC_SELECT_LAYER_2_PALETTE_1);
    load_palette(SET_FIGURE, RPC_SELECT_SPRITES_PALETTE_0);
    party();
    text_setup();
    KEEPING(sp_far8((sp_far8_fn_t)view_setup, PAGE_VIEW));
    KEEPING(sp_far8((sp_far8_fn_t)snd_setup, PAGE_SND));
    sixty = sp_video_is_60hz();
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), frame_interrupt);
    for (;;) {
        KEEPING(sp_far8((sp_far8_fn_t)menu_main, PAGE_MENU));
        sp_far16((sp_far16_fn_t)quest_start, SP_BANK16(BANK_RULES));
        KEEPING(sp_far8((sp_far8_fn_t)menu_story, PAGE_MENU));
        sp_far16((sp_far16_fn_t)round_play, SP_BANK16(BANK_RULES));
        if (won)
            KEEPING(sp_far8((sp_far8_fn_t)menu_epilogue, PAGE_MENU));
    }
}
