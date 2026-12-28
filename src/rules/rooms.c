/* What the heroes see: rooms, doors, and the lines along the corridors. */
#include "rules.h"

uint8_t room_at(uint16_t at)
{
    return rooms[at] & ROOM;
}

/* The corner of the view of a room. */
void room_corner(uint8_t r)
{
    uint16_t a = 0xC0C4 + r * 4;

    view_x = orig_byte(a);
    view_y = orig_byte(a + 1);
}

/* The square n of the view, 0 to 29, as an offset from the corner. */
static void square_seen(uint16_t at)
{
    rooms[at] |= SEEN | EDGE_SEEN;
    if (at + 1 < SQUARES)
        rooms[at + 1] |= EDGE_SEEN;
    if (at + COLUMNS < SQUARES)
        rooms[at + COLUMNS] |= EDGE_SEEN;
}

static void room_seen(uint8_t r)
{
    uint8_t n;
    uint16_t at, corner;

    room_corner(r);
    corner = AT(view_x, view_y);
    for (n = 0; n < 30; ++n) {
        at = corner + orig_byte(0xB2E5 + n);
        if (at < SQUARES && room_at(at) == r)
            square_seen(at);
    }
}

static void room_wakes(uint8_t r)
{
    uint8_t n;

    for (n = 0; n < MONSTERS; ++n)
        if (monsters[n].here && monsters[n].room == r)
            monsters[n].here &= ~UNSEEN;
}

/* A square in a line of sight. */
static void line_square(uint8_t x, uint8_t y)
{
    uint16_t at = AT(x, y);

    rooms[at] |= SEEN;
    if (x < COLUMNS - 1)
        rooms[at + 1] |= EDGE_SEEN;
    if (y < ROWS - 1)
        rooms[at + COLUMNS] |= EDGE_SEEN;
}

static uint8_t shut(uint16_t at, uint8_t wall, uint8_t door)
{
    uint8_t e = edges[at];

    return e & wall || (e & door && !(e & OPEN));
}

static void line_monster(uint16_t at)
{
    uint8_t t = things[at];

    if (t && t < RUBBLE)
        monsters[t - 1].here = 1;
}

static void look_from(uint8_t x0, uint8_t y0)
{
    uint8_t x = x0, y = y0, d;

    for (d = 0; d < 4; ++d) {
        x = x0;
        y = y0;
        for (;;) {
            line_square(x, y);
            if (d == 0) {
                if (!y || shut(AT(x, y), WALL_UP, DOOR_UP))
                    break;
                --y;
            } else if (d == 1) {
                if (y == ROWS - 1 || shut(AT(x, y + 1), WALL_UP, DOOR_UP))
                    break;
                ++y;
            } else if (d == 2) {
                if (!x || shut(AT(x, y), WALL_LEFT, DOOR_LEFT))
                    break;
                --x;
            } else {
                if (x == COLUMNS - 1 || shut(AT(x + 1, y), WALL_LEFT, DOOR_LEFT))
                    break;
                ++x;
            }
            line_monster(AT(x, y));
        }
    }
}

/* The corridor in the middle is two squares wide: a hero sees along both. */
void look_around(uint8_t x, uint8_t y)
{
    look_from(x, y);
    if (x == 12)
        look_from(13, y);
    else if (x == 13)
        look_from(12, y);
}

/* The hero is in a room: it becomes the view. */
void room_enter(void)
{
    hero_t *h = HERO;
    uint8_t n, r = room_at(AT(h->x, h->y));

    h->room = r;
    view_room = r;
    room_seen(r);
    look_around(HERO->x, HERO->y);
    if (!visited[r]) {
        visited[r] = 1;
        room_wakes(r);
    }
    for (n = 0; n < 4; ++n)
        if (heroes[n].here)
            heroes[n].room = room_at(AT(heroes[n].x, heroes[n].y));
}

/* A door opens on the room of this square. */
void room_show(uint16_t at)
{
    uint8_t r = room_at(at);

    room_seen(r);
    look_around(HERO->x, HERO->y);
    room_wakes(r);
    visited[r] = 1;
    room_corner(view_room);
}

void redraw(void)
{
    room_enter();
    ask_view();
}
