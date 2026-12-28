/* A quest, from its place in the original's levels to the state. */
#include "rules.h"

static uint16_t head;

static uint16_t head_word(uint8_t n)
{
    return orig_quest(head + n) | (uint16_t)orig_quest(head + n + 1) << 8;
}

/* The finds of the quest: 25 numbers in a random order. The original swaps neighbours by
 * bits of the ROM from a random place; here the bits are random themselves. */
static void deck_mix(void)
{
    uint8_t i, n, t;

    for (i = 0; i < 25; ++i)
        deck[i] = i;
    deck[25] = 0xFF;
    for (n = 0; n < 80; ++n)
        for (i = 0; i < 24; ++i)
            if (chance() & 8) {
                t = deck[i];
                deck[i] = deck[i + 1];
                deck[i + 1] = t;
            }
}

void quest_start(void)
{
    uint16_t i, at;
    uint8_t n, k;
    hero_t *h = heroes;
    monster_t *m = monsters;

    for (i = 0; i < SQUARES; ++i) {
        rooms[i] = orig_quest(i);
        edges[i] = orig_quest(i + 512);
        things[i] = 0;
    }
    gone = won = 0;
    mist_way = 0;
    at = 1024;
    for (n = 0; n < 4; ++n, ++h) {
        h->here = alive[n];
        if (!alive[n])
            gone |= 1 << n;
        alive[n] = 0;
        h->x = orig_quest(at++);
        h->y = orig_quest(at++);
        h->sprite = orig_quest(at++);
        h->casting = h->drunk = h->under = 0;
        h->armour &= 0x8F;
        if (quest == 3)
            h->armour &= ~AGRAIN;
    }
    if (quest == 3)
        keys_found = 0;
    for (n = 0; n < 2 * ROOM_COUNT; ++n)
        finds[n] = orig_quest(at++);
    for (n = 0; n < ROOM_COUNT; ++n)
        visited[n] = 0;
    head = at;
    at = head + head_word(8);
    for (n = orig_quest(head + 10); n; --n, at += 3)
        things[AT(orig_quest(at), orig_quest(at + 1))] = orig_quest(at + 2);
    at = head + head_word(4);
    k = 0;
    /* The last quest has two more than the original ever places. */
    for (i = head_word(6); i && k < MONSTERS; i -= 10, ++k, ++m, at += 10) {
        m->here = orig_quest(at);
        m->x = orig_quest(at + 1);
        m->y = orig_quest(at + 2);
        m->flags = orig_quest(at + 6);
        m->body = orig_quest(at + 7);
        m->name = orig_quest(at + 8);
        m->type = orig_quest(at + 9);
        m->room = 0;
        if (m->here) {
            m->room = room_at(AT(m->x, m->y));
            if (!(m->flags & MIST))
                things[AT(m->x, m->y)] = k + 1;
        }
    }
    for (; k < MONSTERS; ++k, ++m)
        m->here = m->flags = 0;
    if (quest == 2)
        for (n = 0; n < 25; ++n)
            rooms[AT(n, 18)] |= SEEN | EDGE_SEEN;
    deck_mix();
}
