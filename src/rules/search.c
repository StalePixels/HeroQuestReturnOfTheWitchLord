/* Searching a room, and the finds. */
#include "rules.h"

static void deck_back(uint8_t n)
{
    uint8_t i;

    for (i = 0; deck[i] != 0xFF; ++i)
        ;
    deck[i] = n;
    deck[i + 1] = 0xFF;
}

static uint8_t deck_take(void)
{
    uint8_t i, n = deck[0];

    for (i = 0; i < 25; ++i)
        deck[i] = deck[i + 1];
    deck[25] = 0xFF;
    return n;
}

static void hero_hurt(void)
{
    if (!--HERO->body)
        hero_dies(hero);
    else
        ask_panel();
}

/* The finds that a quest puts in a room, 1 to 11, from the table at 8D9B. `at` is the place in finds[]. */
static void find_fixed(uint8_t n, uint8_t at)
{
    static const uint16_t text[11] = { 0xB77C, 0xB7CC, 0xB88D, 0xB8FA, 0xB934, 0xB96E, 0xB81C, 0xB7F4, 0xB7A4, 0xB845, 0xB8CA };
    hero_t *h = HERO;

    ask_find_text(text[n - 1]);
    if (n != 6)
        finds[at] = 0xFF;
    switch (n) {
    case 3:
        h->potions |= h->potions & HEALING ? HEALING2 : HEALING;
        break;
    case 4:
        finds[at + ROOM_COUNT] = 0xFF;
        hero_hurt();
        break;
    case 5:
        finds[at - ROOM_COUNT] = 0xFF;
        break;
    case 6:
        h->armour |= AGRAIN;
        if (++keys_found == 4)
            finds[at] = 0xFF;
        break;
    case 11:
        h->potions |= HEALING | HEALING2;
        break;
    }
    /* the original has each amount in the code of the find */
    if (n == 6)
        h->gold += orig_word(0x8E9D);
    else if (n < 4 || (n > 6 && n < 11))
        h->gold += orig_word(orig_word(0x8D99 + 2 * n) + 5);
    ask_panel();
}

/* ---- traps and doors */
static uint8_t found;

static void secret_door(uint16_t edge, uint8_t door, uint16_t beyond)
{
    if (edge < SQUARES && (edges[edge] & (SECRET | OPEN)) == SECRET && edges[edge] & door) {
        edges[edge] |= OPEN;
        room_show(beyond);
        found = 1;
    }
}

static void search_traps(void)
{
    uint8_t i, r = view_room, t;
    uint16_t at, corner;

    found = 0;
    room_corner(r);
    corner = AT(view_x, view_y);
    for (i = 0; i < 30; ++i) {
        at = corner + orig_byte(0xB2E5 + i);
        if (at >= SQUARES || room_at(at) != r)
            continue;
        if (edges[at] & DOOR_LEFT)
            secret_door(at, DOOR_LEFT, at - 1);
        else
            secret_door(at, 0xFF, at - COLUMNS);
        t = things[at];
        if (t == PIT_HIDDEN || t == ROOF || t == SPEAR) {
            if (t == PIT_HIDDEN)
                things[at] = PIT;
            else if (t == SPEAR)
                things[at] = 0;
            found = 1;
        }
        secret_door(at + 1, DOOR_LEFT, at + 1);
        secret_door(at + COLUMNS, DOOR_UP, at + COLUMNS);
    }
    i = r + ROOM_COUNT;
    if (finds[i] && finds[i] != 0xFF) {
        find_fixed(finds[i], i);
        return;
    }
    finds[i] = 0xFF;
    if (!found)
        ask_message(0xA93E);
}

/* ---- treasure */
static uint8_t monster_here(uint8_t r)
{
    uint8_t i, t;
    uint16_t at;

    for (i = 0; i < 30; ++i) {
        at = AT(view_x, view_y) + orig_byte(0xB2E5 + i);
        if (at >= SQUARES || room_at(at) != r)
            continue;
        t = things[at];
        if (t && t < RUBBLE && monsters[t - 1].flags & NORMAL)
            return 1;
    }
    return 0;
}

/* The monster of the quest comes to a free square beside the hero. */
static uint8_t monster_comes(void)
{
    monster_t *m = monsters;
    hero_t *h = HERO;
    uint8_t i, x, y;

    m->room = h->room;
    for (i = 0; i < 4; ++i) {
        x = h->x + orig_byte(0x8131 + 2 * i);
        y = h->y + orig_byte(0x8132 + 2 * i);
        if (x < COLUMNS && y < ROWS && !square_state(x, y, NOBODY, m->room))
            break;
    }
    if (i == 4)
        return 0;
    if (m->here)
        things[AT(m->x, m->y)] = 0;
    m->here = 1;
    m->x = x;
    m->y = y;
    m->flags |= NORMAL;
    m->body = (m->body & 15) | 16;
    things[AT(x, y)] = 1;
    redraw();
    ask_message(0xA97E);
    monster_fights(0, hero);
    return 1;
}

static void search_treasure(void)
{
    hero_t *h = HERO;
    uint8_t r = view_room, n;

    if (monster_here(r))
        return;
    if (finds[r] == 0xFF) {
        ask_message(0xAC47);
        return;
    }
    if (finds[r]) {
        find_fixed(finds[r], r);
        return;
    }
    finds[r] = 0xFF;
    for (;;) {
        n = deck_take();
        if (n == 16) {
            ask_message(0xA93E);
            return;
        }
        if (n < 9 || n > 16)
            deck_back(n);
        if (n < 9) {
            ask_find(n);
            h->gold += orig_byte(0xB2C4 + 4 * n);
        } else if (n < 14) {
            ask_find(n);
            h->potions |= orig_byte(0x8226 + n - 9);
        } else if (n < 16) {
            ask_find(n);
            h->potions |= n == 14 ? BREW : HOLY_WATER;
        } else if (n < 20) {
            ask_sound(3);
            ask_message(0xA954);
            hero_hurt();
        } else if (!monster_comes())
            continue;
        ask_panel();
        return;
    }
}

void do_search(void)
{
    uint8_t what;

    if (done & ACTED)
        return;
    act();
    ask_sound(6);
    what = ask_search();
    if (what) {
        ask_sound(6);
        if (what == 1)
            search_traps();
        else
            search_treasure();
    }
    redraw();
}
