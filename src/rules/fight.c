/* Blows, deaths, and Morcar's turn. */
#include "rules.h"

/* How many of n fight dice show a skull. */
uint8_t dice_skulls(uint8_t n)
{
    uint8_t e = 0;

    while (n--)
        if (!orig_byte(0xA77D + die()))
            ++e;
    return e;
}

static uint8_t dice_face(uint8_t n, uint8_t face)
{
    uint8_t e = 0;

    while (n--)
        if (orig_byte(0xA77D + die()) == face)
            ++e;
    return e;
}

void hero_dies(uint8_t h)
{
    heroes[h].body = heroes[h].here = 0;
    gone |= 1 << h;
    ask_death(h);
    if (h == hero)
        over = 1;
}

void monster_dies(uint8_t n)
{
    monster_t *m = monsters + n;
    uint8_t i;
    uint16_t code;

    m->body &= 15;
    m->here = 0;
    m->flags &= ~NORMAL;
    things[AT(m->x, m->y)] = 0;
    code = orig_word(0xA791 + 5 * m->type);
    if (code == 0x9842) {                       /* the way out of the last gate */
        things[AT(13, 7)] = things[AT(13, 8)] = 0;
        for (i = 0; i < 4; ++i)
            things[AT(14 + (i >> 1), 7 + (i & 1))] = STAIRS + i;
        redraw();
    } else if (code == 0x9860)
        won = 1;
}

/* ---- a monster attacks */
static uint8_t defence_dice(hero_t *h)
{
    uint8_t n = h->defence;

    if (h->armour & NO_DEFENCE)
        return 0;
    if (h->artefact & BORIN || h->worn & PLATE)
        n = 4;
    else if (h->worn & CHAIN)
        n = 3;
    if (h->worn & SHIELD)
        ++n;
    if (h->worn & HELMET)
        ++n;
    if (h->drunk & RESILIENCE) {
        h->drunk &= ~RESILIENCE;
        h->potions &= ~RESILIENCE;
        n += 2;
    }
    if (h->under & ROCK_SKIN) {
        h->under &= ~ROCK_SKIN;
        n += 2;
    }
    return n;
}

void monster_fights(uint8_t n, uint8_t o)
{
    hero_t *h = heroes + o;

    target_monster = n + 1;
    rule_arg = o;
    shields = dice_face(defence_dice(h), 1);
    skulls = dice_skulls(orig_byte(0xA78F + 5 * monsters[n].type));
    ask_fight(n, 1);
    if (skulls <= shields)
        return;
    n = skulls - shields;
    if (h->body <= n)
        hero_dies(o);
    else
        h->body -= n;
}

/* ---- a hero attacks */
static uint8_t weapon_dice, weapon_can;
#define CAN_THROW_LOSE 0x20
#define CAN_FAR 0x50
#define CAN_DIAGONAL 0x80

static void weapon_ready(monster_t *m)
{
    hero_t *h = HERO;
    uint8_t i, c = h->weapon;

    weapon_dice = h->attack;
    for (i = 0; i < 7; ++i)
        if (c & 1 << i) {
            weapon_can = orig_byte(0xA789 - i);
            if (weapon_can & 3)
                weapon_dice = (weapon_can & 3) + 1;
            return;
        }
    /* with no weapon and no artefact, weapon_can stays as the last attack left it: a fault of the original */
    if (h->artefact & ORCS_BANE) {
        weapon_can = 0;
        weapon_dice = 2;
    } else if (h->artefact & BLADE_OF_SPIRIT) {
        weapon_can = 0;
        weapon_dice = m->name >= SKELETON && m->name <= MUMMY ? 4 : 3;
    }
}

static void weapon_lost(void)
{
    hero_t *h = HERO;

    if (weapon_can & CAN_THROW_LOSE) {
        h->weapons ^= h->weapon;
        h->weapon = 0;
    }
}

/* 0, or the text that says why not. */
static uint16_t weapon_reaches(monster_t *m)
{
    hero_t *h = HERO;
    uint8_t i, beside = 0;

    if (!line_free(m->x, m->y)) {
        weapon_lost();
        return 0xB52C;
    }
    for (i = 0; i < 8; ++i)
        if ((uint8_t)(h->x + orig_byte(0x8131 + 2 * i)) == m->x && (uint8_t)(h->y + orig_byte(0x8132 + 2 * i)) == m->y)
            beside |= i < 4 ? 2 : 4;
    if (beside & 2 || (weapon_can & CAN_DIAGONAL && beside & 4))
        return h->weapon & CROSSBOW ? 0xB59E : 0;
    if (!(weapon_can & CAN_FAR))
        return 0xB57B;
    weapon_lost();
    return 0;
}

static void failed(void)
{
    ask_line(0xB549);
    ask_wait(150);
}

/* One blow. 1: the hero has another one. */
static uint8_t blow(uint8_t n)
{
    hero_t *h = HERO;
    monster_t *m = monsters + n;
    uint8_t dice, broke = 0;
    uint16_t why;

    ask_sound(2);
    weapon_ready(m);
    why = weapon_reaches(m);
    if (!(m->flags & NORMAL)) {
        if (m->flags & STATUE) {
            if (h->weapon) {
                h->weapons ^= h->weapon;
                h->weapon = 0;
                broke = 1;
            }
            if (h->artefact & (ORCS_BANE | BLADE_OF_SPIRIT)) {
                h->artefacts ^= h->artefact & (ORCS_BANE | BLADE_OF_SPIRIT);
                h->artefact &= ~(ORCS_BANE | BLADE_OF_SPIRIT);
                broke = 1;
            }
        }
        if (broke)
            ask_line(0xB560);
        failed();
        return 0;
    }
    if (why) {
        ask_line(why);
        ask_wait(150);
        return 0;
    }
    if (m->type == WITCH_LORD && !(h->artefact & BLADE_OF_SPIRIT))
        dice = 0;
    else {
        dice = weapon_dice;
        if (h->drunk & STRENGTH) {
            h->drunk &= ~STRENGTH;
            h->potions &= ~STRENGTH;
            dice += 2;
        }
        if (h->under & COURAGE) {
            h->under &= ~COURAGE;
            dice += 2;
        }
    }
    skulls = dice_skulls(dice);
    shields = dice_face(orig_byte(0xA790 + 5 * m->type), 2);
    ask_fight(n, 0);
    if (skulls > shields)
        monster_dies(n);
    if (h->drunk & BREW) {
        h->drunk &= ~BREW;
        h->potions &= ~BREW;
        return ask_again();
    }
    if (m->name == ORC && h->artefact & ORCS_BANE && !(turn_used & 1)) {
        turn_used |= 1;
        return ask_again();
    }
    return 0;
}

void do_fight(void)
{
    uint8_t n, old_done = done, old_moves = moves;

    if (done & ACTED)
        return;
    act();
    ask_sound(6);
    for (;;) {
        n = ask_monster();
        if (!n) {               /* also gives the action back when it is the second blow: a fault of the original */
            done = old_done;
            moves = old_moves;
            break;
        }
        if (!blow(n - 1))
            break;
    }
    redraw();
}

/* ---- Morcar's turn */
static uint8_t path[24], path_length, *path_at;

/* 0 free, 1 another hero, 2 something, 3 another room, 0xFF the hero h */
uint8_t square_state(uint8_t x, uint8_t y, uint8_t h, uint8_t room)
{
    uint8_t i;
    uint16_t at;

    if (h < 4 && heroes[h].here && heroes[h].x == x && heroes[h].y == y)
        return NOBODY;
    for (i = 0; i < 4; ++i)
        if (i != h && heroes[i].here && heroes[i].x == x && heroes[i].y == y)
            return 1;
    at = AT(x, y);
    if (things[at])
        return 2;
    return room_at(at) == room ? 0 : 3;
}

/* The way from the monster to a hero: 1 when it gets there. A step is 0 to 3 as in step().
 * The table gives each monster a number of moves, but the original's test of it never
 * ends a walk, so there is no limit. That is a fault of the original. */
static uint8_t way_to(monster_t *m, uint8_t o)
{
    hero_t *h = heroes + o;
    uint8_t x = m->x, y = m->y, s, k, across;
    uint8_t dx = h->x > x ? h->x - x : x - h->x, dy = h->y > y ? h->y - y : y - h->y;

    path_length = 0;
    path_at = path;
    across = dx >= dy;
    for (;;) {
        for (k = 0; k < 2; ++k) {
            if (across ^ k) {
                if (h->x == x)
                    continue;
                s = square_state(h->x > x ? x + 1 : x - 1, y, o, m->room);
                if (s == NOBODY)
                    return 1;
                if (s)
                    continue;
                *path_at++ = h->x > x ? 1 : 0;
                ++path_length;
                x = h->x > x ? x + 1 : x - 1;
                break;
            }
            if (h->y == y)
                continue;
            s = square_state(x, h->y > y ? y + 1 : y - 1, o, m->room);
            if (s == NOBODY)
                return 1;
            if (s)
                continue;
            *path_at++ = h->y > y ? 3 : 2;
            ++path_length;
            y = h->y > y ? y + 1 : y - 1;
            break;
        }
        if (k == 2)
            return 0;
    }
}

static void mist_step(monster_t *m)
{
    uint8_t end = 0;

    switch (mist_way) {
    case 0: case 3: --m->x; break;
    case 1: --m->y; break;
    case 2: case 5: ++m->x; break;
    case 4: ++m->y; break;
    }
    /* a way to the left or up ends at 0. The others have their end in the original's code */
    if (mist_way == 2 || mist_way > 3)
        end = orig_byte(orig_word(0x9CCB + 2 * mist_way) + 8);
    if ((mist_way == 1 || mist_way == 4 ? m->y : m->x) == end)
        mist_way = mist_way == 5 ? 0 : mist_way + 1;
}

static void mist_play(uint8_t n)
{
    monster_t *m = monsters + n;
    uint8_t i, o;

    if (quest != 2)
        return;
    for (i = 0; i < 6; ++i) {
        mist_step(m);
        look_around(m->x, m->y);
        for (o = 0; o < 4; ++o)
            if (heroes[o].here && heroes[o].x == m->x && heroes[o].y == m->y) {
                if (heroes[o].body <= 1)
                    hero_dies(o);
                else {
                    --heroes[o].body;
                    ask_line(0xB4EF);
                    ask_wait(100);
                }
                break;
            }
        ask_monster_step(n);
        ask_wait(30);
    }
}

static void monster_play(uint8_t n)
{
    monster_t *m = monsters + n;
    uint8_t o, i, d;

    if (!m->here || m->here & UNSEEN)
        return;
    if (!(m->flags & NORMAL)) {
        if (m->flags & MIST)
            mist_play(n);
        return;
    }
    if (m->flags & M_ASLEEP) {
        if (chance() != 5)
            return;
        m->flags &= ~M_ASLEEP;
    }
    if (m->flags & M_TEMPEST) {
        m->flags &= ~M_TEMPEST;
        return;
    }
    for (o = 0; o < 4; ++o) {
        if (!heroes[o].here || heroes[o].room != m->room || heroes[o].under & VEIL || !way_to(m, o))
            continue;
        path_at = path;
        for (i = 0; i < path_length; ++i) {
            d = things[AT(m->x, m->y)];
            things[AT(m->x, m->y)] = 0;
            switch (*path_at++) {
            case 0: --m->x; break;
            case 1: ++m->x; break;
            case 2: --m->y; break;
            case 3: ++m->y; break;
            }
            things[AT(m->x, m->y)] = d;
            ask_monster_step(n);
        }
        ask_wait(50);
        monster_fights(n, o);
        return;
    }
}

void morcar_play(void)
{
    uint8_t n;

    ask_morcar(0);
    for (n = 0; n < MONSTERS; ++n)
        monster_play(n);
    ask_morcar(1);
    for (n = 0; n < 4; ++n)
        heroes[n].under &= ~VEIL;
}
