/* A hero's turn: the dice, the steps, doors and traps. */
#include "rules.h"

/* A door that the hero has gone through cannot be the next one. */
static uint16_t last_door;
static uint8_t trap, steps;

void stop_walk(void)
{
    steps = 0;
}

/* An action after moves takes the rest of them. */
void act(void)
{
    if (done & MOVED) {
        done |= NO_MOVES;
        moves = 0;
        ask_panel();
    }
    done |= ACTED;
}

static void teleport(void)
{
    hero_t *h = HERO;
    uint16_t a = 0x84F0 + 5 * die();

    h->room = orig_byte(a);
    h->x = orig_byte(a + 1);
    h->y = orig_byte(a + 2);
    last_door = orig_word(a + 3) - 0x6400;
}

void hero_leaves(void)
{
    ask_sound(7);
    stop_walk();
    gone |= 1 << hero;
    alive[hero] = 0xFF;
    HERO->here = 0;
    over = 1;
    room_enter();
    ask_view();
    ask_message(0xB9BA);
}

static void traps(void)
{
    uint8_t t = trap, o;
    hero_t *h = HERO;
    uint16_t at;
    uint16_t text = 0xA9BE;

    trap = 0;
    if (!t)
        return;
    if (t == 4) {
        ask_message(0xB9DE);
        at = AT(h->x, h->y) + 1;
        for (o = 0; o < 4; ++o)
            if (o != hero && heroes[o].here && heroes[o].x == h->x + 1 && heroes[o].y == h->y)
                break;
        if (o == 4)
            things[at] = ROOF_FELL;
        else {
            dice_skulls(3);                     /* for show: it is always one point */
            if (!--heroes[o].body) {
                things[at] = ROOF_FELL;
                hero_dies(o);
            }
        }
        redraw();
        return;
    }
    if (t != 1) {
        if (!orig_byte(0xA77D + die()))
            return;
        if (t == 3)
            text = 0xAA21;
    }
    ask_sound(3);
    ask_message(text);
    ask_wait(150);
    done |= NO_MOVES;
    moves = 0;
    if (!--h->body)
        hero_dies(hero);
    ask_panel();
}

/* The hero is at the end of the grid on this side. */
static uint8_t at_end(uint8_t d)
{
    hero_t *h = HERO;

    if (d == 0)
        return !h->x;
    if (d == 1)
        return h->x == COLUMNS - 1;
    if (d == 2)
        return !h->y;
    return h->y == ROWS - 1;
}

static uint8_t opens;

/* A wall or a door between two squares lets the hero through. `opens` is then what the door gets. */
static uint8_t edge_open(uint16_t edge, uint16_t to, uint8_t wall, uint8_t door)
{
    uint8_t e = edges[edge];

    opens = 0;
    if (e & wall && (!(HERO->under & THROUGH_ROCK) || !room_at(to)))
        return 0;
    if (!(e & door))
        return 1;
    if (!(e & OPEN)) {
        if (e & SECRET)
            return 0;
        opens = OPEN;
    }
    if (last_door == edge)
        return 0;
    last_door = edge;
    return 1;
}

/* What is on the square lets the hero in. A trap goes off. */
static uint8_t square_open(uint16_t to)
{
    uint8_t t = things[to];
    uint16_t a;

    if (!t)
        return 1;
    if (t < PIT_HIDDEN || t >= CHEST)
        return 0;
    if (t <= SPEAR) {
        a = 0x9FDF + 2 * (t - PIT_HIDDEN);
        things[to] = orig_byte(a);
        trap = orig_byte(a + 1);
        steps = 0;
    }
    return 1;
}

/* One step: 0 left, 1 right, 2 up, 3 down. */
static void step(uint8_t d)
{
    hero_t *h = HERO;
    uint16_t from = AT(h->x, h->y), to, edge;
    uint8_t t, old;

    if (done & NO_MOVES || !moves || at_end(d)) {
        steps = 0;
        return;
    }
    to = d < 2 ? 1 : COLUMNS;
    to = d & 1 ? from + to : from - to;
    edge = d & 1 ? to : from;
    t = things[to];
    if (!edge_open(edge, to, d < 2 ? WALL_LEFT : WALL_UP, d < 2 ? DOOR_LEFT : DOOR_UP) || !square_open(to)) {
        steps = 0;
        return;
    }
    edges[edge] |= opens;
    if (d == 0) --h->x;
    else if (d == 1) ++h->x;
    else if (d == 2) --h->y;
    else ++h->y;
    if (t >= STAIRS && t < STAIRS + 4) {
        hero_leaves();
        return;
    }
    /* three pictures each for right, down, up and left */
    h->sprite = 17 + 12 * hero + (d == 0 ? 9 : d == 1 ? 0 : d == 2 ? 6 : 3);
    done |= MOVED;
    --moves;
    ask_panel();
    old = h->room;
    if (room_at(to) == old) {
        look_around(h->x, h->y);
        ask_step(d);
        return;
    }
    if (old == 0x1F && quest == 1)
        teleport();
    redraw();
}

/* Steps towards a square of the view, along one line. */
static void walk(void)
{
    hero_t *h = HERO;
    int16_t at = AT(view_x, view_y);
    uint8_t x, y, d;

    if (walk_square < 45)
        at += orig_byte(0xB2E5 + walk_square);
    else
        at += (int16_t)orig_word(0xB312 + 2 * (walk_square - 45));
    if (at < 0)
        return;
    for (y = 0; at >= COLUMNS; ++y)
        at -= COLUMNS;
    x = at;
    if (x == h->x) {
        if (y == h->y)
            return;
        d = y < h->y ? 2 : 3;
        steps = y < h->y ? h->y - y : y - h->y;
    } else {
        if (y != h->y)
            return;
        d = x < h->x ? 0 : 1;
        steps = x < h->x ? h->x - x : x - h->x;
    }
    while (steps) {
        --steps;
        step(d);
    }
}

/* A shut door opens, and shows what is behind it. */
static void door_opens(uint16_t edge, uint8_t door, uint16_t beyond)
{
    uint8_t *e;

    if (edge >= SQUARES)
        return;
    e = edges + edge;
    if (!(*e & door) || *e & (OPEN | SECRET))
        return;
    *e |= OPEN;
    ask_sound(8);
    room_show(beyond);
}

/* The doors around the hero. */
static void doors(void)
{
    uint16_t at = AT(HERO->x, HERO->y);

    if (edges[at] & DOOR_LEFT)
        door_opens(at, DOOR_LEFT, at - 1);
    else
        door_opens(at, DOOR_UP, at - COLUMNS);
    door_opens(at + 1, DOOR_LEFT, at + 1);
    door_opens(at + COLUMNS, DOOR_UP, at + COLUMNS);
    redraw();
}

void hero_command(uint8_t c)
{
    hero_t *h = HERO;

    switch (c) {
    case DO_LEFT: case DO_RIGHT: case DO_UP: case DO_DOWN:
        steps = 0;
        step(c - DO_LEFT);
        traps();
        break;
    case DO_WALK:
        walk();
        traps();
        break;
    case DO_DOORS:
        doors();
        break;
    case DO_SEARCH:
        do_search();
        break;
    case DO_FIGHT:
        do_fight();
        break;
    case DO_THINGS:
        do_things();
        break;
    case DO_MAP:
        ask_sound(6);
        ask_map();
        redraw();
        break;
    case DO_END:
        h->under &= ~THROUGH_ROCK;
        if (h->under & THROUGH_NEXT)
            h->under = (h->under & ~THROUGH_NEXT) | THROUGH_ROCK;
        ask_sound(6);
        over = 1;
        break;
    }
}

/* 0: the hero loses the turn. */
static uint8_t turn_ready(void)
{
    hero_t *h = HERO;
    uint16_t text = 0xAC65;

    if (h->under & TEMPEST) {
        h->under &= ~TEMPEST;
        if (h->under & ASLEEP) {
            if (die() == 5)
                h->under &= ~ASLEEP;
            else
                text = 0xACBC;
        }
    } else if (h->under & ASLEEP) {
        if (die() == 5) {
            h->under &= ~ASLEEP;
            return 1;
        }
        text = 0xAC9C;
    } else
        return 1;
    ask_message(text);
    return 0;
}

static uint8_t dice_count(void)
{
    hero_t *h = HERO;
    uint8_t n = h->worn & PLATE || h->armour & AGRAIN ? 1 : 2;

    if (h->drunk & SPEED) {
        h->drunk &= ~SPEED;
        h->potions &= ~SPEED;
        n <<= 1;
    }
    if (h->under & SWIFT) {
        h->under &= ~SWIFT;
        n <<= 1;
        if (n == 8)
            n = 6;
    }
    return n;
}

static void hero_play(void)
{
    if (!HERO->here)
        return;
    turn_used = steps = trap = 0;
    last_door = 0xFFFF;
    ask_panel();
    if (!turn_ready())
        return;
    redraw();
    over = done = 0;
    ask_dice(dice_count());
    while (!over)
        hero_command(ask_command());
}

void round_play(void)
{
    while (gone != 15) {
        for (hero = 0; hero < 4; ++hero)
            hero_play();
        if (gone == 15)
            break;
        morcar_play();
    }
}

#ifdef HOST
uint8_t turn_ready_test(void) { trap = steps = 0; last_door = 0xFFFF; return turn_ready(); }
uint8_t dice_count_test(void) { return dice_count(); }
void stop_walk_test(void) { steps = 0; }
#endif
