/* The menus before a quest. Their texts are in the original's menu program. */
#include <arch/zxn.h>
#include <arch/zxn/esxdos.h>
#include <errno.h>
#include <z80.h>
#include "game.h"

static uint8_t at;

static void page(void)
{
    show_page();
    text_from = FROM_MENU;
}

static uint8_t press(void)
{
    uint8_t k;

    do {
        frame();
        k = keys();
    } while (!k);
    sound(6);
    keys_free();
    return k;
}

/* Entry n of a text, again: marked, or as it was. An entry starts with its place. */
static void entry(uint16_t a, uint8_t n, uint8_t marked)
{
    uint8_t c;

    text_style = marked ? MARKED : CLEAR_PAPER;
    for (;;) {
        c = text_byte(a++);
        if (c == 0xFB)
            text_colour = text_byte(a++) & 7;
        else if (c == 0xFC)
            a += 4;
        else if (c == 0xFF) {
            if (!n--)
                break;
            a += 2;
        }
    }
    text_x = text_byte(a++);
    text_y = text_byte(a++);
    while ((c = text_byte(a++)) >= 0x20 && c < 0x80)
        text_put(c);
    text_style = CLEAR_PAPER;
}

/* A list with a bar: up, down, fire. */
static uint8_t choose(uint16_t a, uint8_t count)
{
    uint8_t k;

    at = 0;
    for (;;) {
        entry(a, at, 1);
        k = press();
        if (k & KEY_FIRE)
            return at;
        entry(a, at, 0);
        if (k & KEY_UP)
            at = at ? at - 1 : count - 1;
        else if (k & KEY_DOWN)
            at = at == count - 1 ? 0 : at + 1;
    }
}

static void titled(uint16_t a)
{
    page();
    text_print(MENU_TEXT(0x6650));
    text_print(a);
}

/* ---- the spells */
#define ELF 1
#define WIZARD 2
static uint8_t owner[4];

static void sets_draw(void)
{
    static const uint16_t set[4] = { MENU_TEXT(0x66EC), MENU_TEXT(0x66FE), MENU_TEXT(0x6711), MENU_TEXT(0x6724) };
    uint8_t i;

    for (i = 0; i < 4; ++i) {
        text_style = i == at ? MARKED : CLEAR_PAPER;
        text_print(set[i]);
        text_style = CLEAR_PAPER;
        if (owner[i])
            text_print(owner[i] == ELF ? MENU_TEXT(0x673D) : MENU_TEXT(0x6741));
    }

}

static void sets_choose(uint8_t who, uint8_t count)
{
    uint8_t k;

    while (count--)
        for (;;) {
            sets_draw();
            k = press();
            if (k & KEY_RIGHT)
                at = (at + 1) & 3;
            else if (k & KEY_LEFT)
                at = (at + 3) & 3;
            else if (k & KEY_FIRE && !owner[at]) {
                owner[at] = who;
                sets_draw();
                break;
            }
        }
}

static void spells(void)
{
    uint8_t elf = alive[2], wizard = alive[3], i;
    hero_t *h;

    heroes[2].spells = heroes[3].spells = 0;
    if (!elf && !wizard)
        return;
    page();
    for (at = 0; at < 4; ++at)
        owner[at] = 0;
    at = 0;
    text_print(MENU_TEXT(0x6748));
    if (wizard) {
        text_print(elf ? MENU_TEXT(0x6815) : MENU_TEXT(0x6843));
        sets_choose(WIZARD, elf ? 1 : 3);
    }
    if (elf) {
        text_print(MENU_TEXT(0x67E7));
        sets_choose(ELF, 1);
    }
    for (i = 0; i < 4; ++i) {
        if (!owner[i] && elf && wizard)
            owner[i] = WIZARD;
        if (!owner[i])
            continue;
        h = heroes + 1 + owner[i];
        h->spells |= text_byte(MENU_TEXT(0x65FC) + 2 * i) | (uint16_t)text_byte(MENU_TEXT(0x65FD) + 2 * i) << 8;
    }
    frames(25);
}

/* ---- the shop */
static void names(uint16_t a, uint8_t count, uint8_t have, uint8_t gap, uint8_t x, uint8_t y, uint8_t marked)
{
    uint8_t i;

    text_from = FROM_GAME;
    for (i = 0; i < count; ++i, a += 2)
        if (have & 1 << i) {
            text_x = x;
            text_y = y;
            text_style = i == marked ? MARKED : CLEAR_PAPER;
            text_print(orig_word(a));
            ++y;
        } else if (gap)
            ++y;
    text_style = CLEAR_PAPER;
    text_from = FROM_MENU;
}

#define NO_MARK 0xFF

static void goods(uint8_t n)
{
    text_colour = 4;
    names(0x94BA, 7, 0x7F, 1, 1, 13, n);
    names(0x9509, 4, 15, 1, 17, 13, n - 7);
    text_style = n == 11 ? MARKED : CLEAR_PAPER;
    text_print(MENU_TEXT(0x69EC));
    text_style = n == 12 ? MARKED : CLEAR_PAPER;
    text_print(MENU_TEXT(0x69E3));
    text_style = CLEAR_PAPER;
}

static void owned(hero_t *h)
{
    text_blank(10, 2, 22, 7);
    text_colour = 3;
    names(0x94BA, 7, h->weapons, 0, 10, 2, NO_MARK);
    names(0x9509, 4, h->armour & 15, 0, 22, 2, NO_MARK);
    if (h->armour & TOOLKIT)
        text_print(MENU_TEXT(0x69F9));
    text_print(MENU_TEXT(0x6A06));
    text_x -= 4;
    text_number(h->gold, 4);
}

static void buy(uint8_t who)
{
    hero_t *h = heroes + who;
    uint8_t n = 0, k, armour, weapon;
    uint16_t a, price;

    owned(h);
    for (;;) {
        goods(n);
        k = press();
        if (k & KEY_FIRE) {
            if (n == 12)
                break;
            a = MENU_TEXT(0x6608) + 4 * n;
            armour = text_byte(a);
            weapon = text_byte(a + 1);
            price = text_byte(a + 2) | (uint16_t)text_byte(a + 3) << 8;
            if (h->weapons & weapon || h->armour & armour || h->gold < price)
                continue;
            h->gold -= price;
            h->weapons |= weapon;
            h->armour |= armour;
            owned(h);
        } else if (k & KEY_UP)
            n = who == 3 ? (n == 0 ? 12 : n == 11 ? 0 : 11) : n ? n - 1 : 12;
        else if (k & KEY_DOWN)
            n = who == 3 ? (n == 0 ? 11 : n == 11 ? 12 : 0) : n == 12 ? 0 : n + 1;
    }
}

static void shop(void)
{
    uint8_t n;

    for (;;) {
        page();
        text_print(MENU_TEXT(0x6650));
        text_print(MENU_TEXT(0x6946));
        goods(NO_MARK);
        n = choose(MENU_TEXT(0x6946), 5);
        if (n == 4)
            return;
        if (alive[n])
            buy(n);
    }
}

/* ---- the characters. Their names are in the plates of the original, which is in RAM. */
#define NAME_LETTERS 6

static uint8_t *name_at(uint8_t who)
{
    uint16_t o = orig_word(0xA1A7 + 2 * who) + 3 - 0x6400;

    ZXN_NEXTREGA(REG_MMU3, PAGE_GAME + (uint8_t)(o >> 13));
    return SP_PTR(DATA_AT + (o & 0x1FFF));
}

static void born(uint8_t who)
{
    hero_t *h = heroes + who;

    h->body = orig_byte(0x7DE4 + who);
    h->gold = 0;
    h->weapons = h->artefacts = h->weapon = h->artefact = h->worn = 0;
    h->armour = who == 1 ? TOOLKIT : 0;
}

/* A character on the card is one of the original's records, with the name of the player as the name of the file. */
static uint8_t record[26];
static char file_name[NAME_LETTERS + 4];

static void file_named(uint8_t who)
{
    uint8_t *p = name_at(who), i, n = 0;

    for (i = 0; i < NAME_LETTERS; ++i)
        if (p[i] >= 'A' && p[i] <= 'Z')
            file_name[n++] = p[i];
    file_name[n++] = '.';
    file_name[n++] = 'H';
    file_name[n++] = 'Q';
    file_name[n] = 0;
}

static uint8_t card(uint8_t who, uint8_t saves)
{
    uint8_t f, ok;

    file_named(who);
    errno = 0;
    f = esx_f_open(file_name, saves ? ESX_MODE_OPEN_CREAT_TRUNC | ESX_MODE_W : ESX_MODE_OPEN_EXIST | ESX_MODE_R);
    if (errno)
        return 0;
    ok = (saves ? esx_f_write(f, record, 26) : esx_f_read(f, record, 26)) == 26;
    esx_f_close(f);
    return ok;
}

static void card_failed(void)
{
    page();
    text_print(MENU_TEXT(0x6A94));
    frames(200);
}

static void save(uint8_t who)
{
    hero_t *h = heroes + who;

    record[6] = h->body;
    record[7] = h->mind;
    record[9] = (uint8_t)h->gold;
    record[10] = (uint8_t)(h->gold >> 8);
    record[13] = h->artefacts;
    record[14] = h->weapons;
    record[15] = h->armour;
    record[16] = h->potions;
    record[17] = h->weapon;
    record[18] = h->artefact;
    record[19] = h->worn;
    record[20] = h->attack;
    record[21] = h->defence;
    record[25] = who;
    if (!card(who, 1))
        card_failed();
}

static void load(uint8_t who)
{
    hero_t *h = heroes + who;

    if (!card(who, 0)) {
        card_failed();
        return;
    }
    if (record[25] != who) {
        page();
        text_print(MENU_TEXT(0x6AEC));
        text_from = FROM_GAME;
        text_print(orig_word(0x7776 + 2 * (record[25] & 3)));
        frames(200);
        return;
    }
    h->body = record[6];
    h->mind = record[7];
    h->gold = record[9] | (uint16_t)record[10] << 8;
    h->artefacts = record[13];
    h->weapons = record[14];
    h->armour = record[15];
    h->potions = record[16];
    h->weapon = record[17];
    h->artefact = record[18];
    h->worn = record[19];
    h->attack = record[20];
    h->defence = record[21];
    alive[who] = 0xFF;
}

static void name_letters(uint8_t n)
{
    uint8_t i;

    text_x = 0;
    text_y = 21;
    text_colour = 2;
    for (i = 0; i < 26; ++i) {
        text_style = i == n ? MARKED : CLEAR_PAPER;
        text_put('A' + i);
    }
    entry(MENU_TEXT(0x6B03), 1, n == 26);
}

static void rename(uint8_t who)
{
    uint8_t name[NAME_LETTERS], n = 0, i, k, letter = 0, *p;

    for (i = 0; i < NAME_LETTERS; ++i)
        name[i] = '_';
    text_blank(0, 21, 32, 1);
    for (;;) {
        name_letters(letter);
        text_x = 13;
        text_y = 19;
        text_colour = 7;
        for (i = 0; i < NAME_LETTERS; ++i)
            text_put(name[i]);
        k = press();
        if (k & KEY_LEFT)
            letter = letter ? letter - 1 : 26;
        else if (k & KEY_RIGHT)
            letter = letter == 26 ? 0 : letter + 1;
        else if (k & KEY_FIRE) {
            if (letter == 26)
                break;
            if (n < NAME_LETTERS)
                name[n++] = 'A' + letter;
        }
    }
    p = name_at(who);
    for (i = 0; i < NAME_LETTERS; ++i)
        p[i] = name[i];
    alive[who] = 0xFF;
}

static void characters_draw(uint8_t n)
{
    static const uint16_t kind[5] = { MENU_TEXT(0x6A25), MENU_TEXT(0x6A34), MENU_TEXT(0x6A3F), MENU_TEXT(0x6A48), MENU_TEXT(0x6A54) };
    uint8_t i;

    for (i = 0; i < 5; ++i) {
        text_style = i == n ? MARKED : CLEAR_PAPER;
        text_print(kind[i]);
        text_style = CLEAR_PAPER;
        if (i == 4)
            break;
        text_x = 16;
        text_y = 4 + 3 * i;
        if (alive[i]) {
            text_from = FROM_GAME;
            text_style = MARKED;
            text_print(orig_word(0xA1A7 + 2 * i));
            text_style = CLEAR_PAPER;
            text_from = FROM_MENU;
        } else
            text_print(MENU_TEXT(0x6A69));
    }
}

static void characters(void)
{
    uint8_t n = 0, k, what;

    for (;;) {
        page();
        text_print(MENU_TEXT(0x6A12));
        for (;;) {
            characters_draw(n);
            k = press();
            if (k & KEY_DOWN)
                n = n == 4 ? 0 : n + 1;
            else if (k & KEY_UP)
                n = n ? n - 1 : 4;
            else if (k & KEY_RIGHT && n < 4) {
                alive[n] = ~alive[n];
                if (alive[n])
                    born(n);
            } else if (k & KEY_FIRE)
                break;
        }
        if (n == 4)
            return;
        what = 0;
        for (;;) {
            entry(MENU_TEXT(0x6ACA), 0, what == 0);
            entry(MENU_TEXT(0x6ACA), 1, what == 1);
            if (alive[n])
                entry(MENU_TEXT(0x6AE2), 0, what == 2);
            k = press();
            if (k & KEY_RIGHT)
                what = what == (alive[n] ? 2 : 1) ? 0 : what + 1;
            else if (k & KEY_LEFT)
                what = what ? what - 1 : alive[n] ? 2 : 1;
            else if (k & KEY_FIRE)
                break;
        }
        if (what == 0)
            rename(n);
        else if (what == 1)
            load(n);
        else
            save(n);
    }
}

/* ---- the controls. The page takes the figures 1, 2, 3 and 0. */
static void on_off(uint8_t y, uint8_t on, uint8_t x)
{
    /* the original writes over the end of its own line: ON_ or OFF */
    text_x = x;
    text_y = y;
    text_put('O');
    text_put(on ? 'N' : 'F');
    text_put(on ? '_' : 'F');
}

static void controls(void)
{
    uint8_t k;

    page();
    for (;;) {
        text_print(MENU_TEXT(0x6B29));
        text_colour = 3;
        on_off(5, joystick, 19);
        text_colour = 4;
        on_off(6, music_on, 16);
        do {
            frame();
            k = ~z80_inp(0xF7FE);
        } while (!(k & 7) && z80_inp(0xEFFE) & 1);
        sound(6);
        if (!(z80_inp(0xEFFE) & 1))
            break;
        if (k & 1)
            joystick ^= 1;
        else if (k & 2) {
            music_on ^= 1;
            tune(music_on ? 2 : 0xFF);
        } else {
            font ^= 1;
            text_clear();
            text_from = FROM_MENU;
        }
        while (~z80_inp(0xF7FE) & 7)
            frame();
    }
    while (!(z80_inp(0xEFFE) & 1))
        frame();
}

/* ---- */
void menu_main(void)
{
    if (music_on)
        tune(2);
    for (;;) {
        titled(MENU_TEXT(0x667B));
        switch (choose(MENU_TEXT(0x667B), 4)) {
        case 0:
            if (!alive[0] && !alive[1] && !alive[2] && !alive[3]) {
                page();
                text_print(MENU_TEXT(0x66BC));
                frames(200);
                break;
            }
            spells();
            titled(MENU_TEXT(0x6872));
            quest = choose(MENU_TEXT(0x6872), 10);
            return;
        case 1:
            shop();
            break;
        case 2:
            characters();
            break;
        case 3:
            controls();
            break;
        }
    }
}

void menu_story(void)
{
    uint16_t a = 1024 + 12 + 86;

    page();
    text_from = FROM_QUEST;
    a += text_byte(a) | (uint16_t)text_byte(a + 1) << 8;
    text_print(a);
    fire_wait();
    if (music_on)
        tune(1);

}

void menu_epilogue(void)
{
    page();
    text_from = FROM_GAME;
    text_print(0xBA19);
    fire_wait();
    page();
    text_from = FROM_GAME;
    text_print(0xBC23);
    fire_wait();
}
