/* What a hero carries, and the spells. */
#include "rules.h"

/* The bit of the row'th thing in a list that shows only what the hero has, or 0. */
uint8_t thing_bit(uint16_t have, uint8_t row)
{
    uint8_t i;

    for (i = 1; i <= 16; ++i, have >>= 1)
        if (have & 1 && !row--)
            return i;
    return 0;
}

static uint8_t start_body(uint8_t h)
{
    return orig_byte(0x7DE4 + h);
}

static void heal(uint8_t h)
{
    hero_t *p = heroes + h;

    p->body += 4;
    if (p->body >= start_body(h))
        p->body = start_body(h);
}

/* The holy water looks for squares with the number of the room, but the squares that a
 * hero has seen have two more bits set, so it finds none. That is a fault of the original. */
static void holy_water(void)
{
    hero_t *h = HERO;
    uint8_t i, n = 0, t, r = room_at(AT(view_x, view_y));
    uint16_t at;
    monster_t *m;

    for (i = 0; i < 30; ++i) {
        at = AT(view_x, view_y) + orig_byte(0xB2E5 + i);
        if (at >= SQUARES || rooms[at] != r)
            continue;
        t = things[at];
        if (!t || t >= RUBBLE)
            continue;
        m = monsters + t - 1;
        if (m->name >= SKELETON && m->name <= MUMMY) {
            ++n;
            monster_dies(t - 1);
        }
    }
    h->drunk &= ~HOLY_WATER;
    h->potions &= ~HOLY_WATER;
    ask_undead(n);
}

/* The toolkit works on the hero's square and the four beside it. */
static void toolkit(void)
{
    hero_t *h = HERO;
    uint8_t i, x, y, r = room_at(AT(h->x, h->y));
    uint16_t at;

    for (i = 0; i < 5; ++i) {
        x = h->x + orig_byte(0x812F + 2 * i);
        y = h->y + orig_byte(0x8130 + 2 * i);
        if (x >= COLUMNS || y >= ROWS)
            continue;
        at = AT(x, y);
        if (room_at(at) != r || things[at] < ROOF_FELL || things[at] > SPEAR)
            continue;
        things[at] = 0;
        /* The original tests the random number and not the die, so it nearly always works. */
        if (hero == 1 || chance())
            ask_line(0xB5C8);
        else {
            ask_line(0xB5E2);
            ask_wait(150);
            if (!--h->body)
                hero_dies(hero);
            return;
        }
        ask_wait(150);
        return;
    }
}

uint8_t thing_use(uint8_t list, uint8_t row)
{
    hero_t *h = HERO;
    uint8_t n, e;

    n = thing_bit(list == LIST_POTIONS ? h->potions : list == LIST_ARTEFACTS ? h->artefacts : list == LIST_WEAPONS ? h->weapons
                  : list == LIST_ARMOUR ? h->armour & 15 : list == LIST_SPELLS ? h->spells : 0, row);
    if (list == LIST_TOOLKIT) {
        if (!(h->armour & TOOLKIT))
            return 0;
        ask_sound(6);
        toolkit();
        return 2;
    }
    if (!n && list != LIST_SPELLS)
        return 0;
    e = 1 << (n - 1);
    switch (list) {
    case LIST_POTIONS:
        if (e & HOLY_WATER) {
            holy_water();
            break;
        }
        if (e & (HEALING | HEALING2)) {
            heal(hero);
            h->potions &= ~e;
            h->drunk &= ~e;
            break;
        }
        h->drunk |= e;
        break;
    case LIST_ARTEFACTS:
        if (e & (WAND | TALISMAN))
            return 0;
        if (e & BORIN) {
            h->artefact ^= BORIN;
            h->worn &= SHIELD | HELMET;
        } else {
            h->artefact = (h->artefact & 7) | e;
            h->weapon = 0;
        }
        break;
    case LIST_WEAPONS:
        h->weapon = e;
        h->artefact &= 7;
        if (e & BATTLE_AXE && hero != 3)
            h->worn &= ~SHIELD;
        break;
    case LIST_ARMOUR:
        if (e & PLATE) {
            h->worn = (h->worn & 11) ^ e;
            h->artefact &= 0x1E;
        } else if (e & CHAIN) {
            h->worn = (h->worn & 7) ^ e;
            h->artefact &= 0x1E;
        } else if (!(e & SHIELD) || !(h->weapon & BATTLE_AXE))
            h->worn ^= e;
        else
            return 0;
        break;
    case LIST_SPELLS:
        /* One spell in a turn, or two with the wand of recall. */
        if (h->artefacts & WAND && done & ACTED) {
            if (turn_used & 2)
                return 0;
            turn_used |= 2;
            /* The original goes on with the wrong flags here, so a hero who has moved can move again. */
            done = turn_used & 1;
        } else if (done & ACTED)
            return 0;
        act();
        if (!n)                 /* a row with no spell uses up the action: a fault of the original */
            return 0;
        h->casting = n > 8 ? n - 2 : n;     /* six spells in each byte */
        ask_sound(6);
        return 2;
    }
    ask_sound(6);
    return 1;
}

/* ---- the spells */
#define TO_MONSTER 5
#define TO_DOOR 6

static void worked(void)
{
    ask_line(0xB69B);
    ask_wait(200);
}

static void deflected(void)
{
    ask_line(0xB6B1);
    ask_wait(200);
}

static uint8_t white(void)
{
    return orig_byte(0xA77D + die()) == 1;
}

static void hurts(uint8_t who, uint8_t n)
{
    ask_damage(who == TO_MONSTER ? 1 : n);
    ask_wait(200);
}

/* n hits on a hero. A monster dies from one. */
static void hits(uint8_t who, uint8_t n)
{
    hero_t *h = heroes + who;

    if (who == TO_MONSTER) {
        monster_dies(target_monster - 1);
        hurts(who, n);
    } else if (h->body <= n)
        hero_dies(who);
    else {
        h->body -= n;
        hurts(who, n);
    }
}

static void cast(void)
{
    hero_t *h = HERO;
    uint8_t spell = h->casting, who, n;
    monster_t *m;
    uint16_t bit;

    who = ask_target(orig_byte(0x7AA4 + spell - 1));
    m = monsters + target_monster - 1;
    h->casting = 0;
    if (who == TO_MONSTER && m->type == WITCH_LORD) {
        deflected();            /* and the spell is not used up: a fault of the original */
        return;
    }
    ask_sound(1);
    bit = (uint16_t)1 << (spell > 6 ? spell + 1 : spell - 1);
    h->spells ^= bit;
    if (spell != 6 && spell != 9 && who != hero) {
        /* a target in the hero's own room is always in sight */
        n = room_at(AT(h->x, h->y));
        if (n < 0x15 || room_at(target_at) != n) {
            if (who == TO_MONSTER ? !line_free(m->x, m->y) : !line_free(heroes[who].x, heroes[who].y)) {
                deflected();
                return;
            }
        }
    }
    switch (spell) {
    case 1:
        heroes[who].under |= VEIL;
        break;
    case 2: case 12:
        heal(who);
        break;
    case 3:
        if (white()) {
            deflected();
            return;
        }
        if (who == TO_MONSTER)
            m->flags |= M_ASLEEP;
        else
            heroes[who].under |= ASLEEP;
        break;
    case 4:
        if (who == TO_MONSTER)
            m->flags |= M_TEMPEST;
        else
            heroes[who].under |= TEMPEST;
        break;
    case 5:
        heroes[who].under |= SWIFT;
        break;
    case 6:
        if (who == TO_DOOR) {
            room_show(target_at);
            break;
        }
        n = dice_skulls(5);
        if (!n)
            deflected();
        else
            hits(who, n);
        return;
    case 7:
        heroes[who].under |= COURAGE;
        break;
    case 8:
        n = 2;
        if (white())
            --n;
        if (white())
            --n;
        if (!n)
            deflected();
        else
            hits(who, n);
        return;
    case 9:
        if (white())
            deflected();
        else
            hits(who, 1);
        return;
    case 10:
        /* A wizard who has moved gets it for the next turn. */
        if (hero == 3 && done & MOVED)
            h->under |= THROUGH_NEXT;
        else
            heroes[who].under |= THROUGH_ROCK;
        break;
    case 11:
        heroes[who].under |= ROCK_SKIN;
        break;
    }
    worked();
}

void do_things(void)
{
    HERO->casting = 0;
    ask_sound(6);
    ask_things();
    if (HERO->casting)
        cast();
    redraw();
}

#ifndef HOST
extern uint8_t arg[6];

/* From the page of things, in another bank. */
void *thing_call(void)
{
    arg[0] = thing_use(arg[1], arg[2]);
    return 0;
}
#endif
