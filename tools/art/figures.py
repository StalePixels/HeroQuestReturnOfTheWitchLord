#!/usr/bin/env python3
"""Paints the heroes, the monsters, the chest and the throne: art/<id>.png.

A figure is dark lines around clear areas. Each area gets a material by its place, and
three shades of it with the light from the upper left. A line has the dark shade of
what is beside it. All figures use one order of indexes in their group of 16, so that
a group with other colours makes another monster of the same picture:

    0 line   1 2 4 first material   5 6 7 second   8 9 10 third   11 12 13 fourth   14 shadow   15 light
    3 is transparent
"""
from common import CLEAR, areas, ink, ramp, rgb, save

SLOTS = [(1, 2, 4), (5, 6, 7), (8, 9, 10), (11, 12, 13)]
# materials as dark, middle, light
SKIN = ramp('421', '643', '765')
TAN = ramp('310', '532', '754')
HAIR = ramp('320', '641', '774')
FUR = ramp('210', '421', '643')
STEEL = ramp('223', '445', '777')
BEARD = ramp('310', '620', '752')
MAIL = ramp('113', '235', '467')
CLOTH = ramp('200', '511', '732')
GREEN = ramp('020', '142', '464')
BLUE = ramp('014', '137', '467')
WHITE = ramp('334', '556', '777')
ORC = ramp('120', '252', '574')
BONE = ramp('321', '654', '776')
RAG = ramp('211', '433', '655')
ROT = ramp('121', '343', '565')
CHAOS = ramp('102', '315', '637')
PURPLE = ramp('203', '416', '637')
GOLD = ramp('310', '640', '773')
RED = ramp('200', '600', '743')
BLACK = ramp('101', '212', '434')
GHOST = ramp('123', '356', '577')
WOOD = ramp('210', '431', '653')

GROUPS = {
    1: (SKIN, HAIR, FUR, STEEL), 2: (SKIN, BEARD, MAIL, STEEL), 3: (SKIN, HAIR, GREEN, STEEL), 4: (SKIN, WHITE, BLUE, WOOD),
    5: (ORC, FUR, CLOTH, STEEL), 6: (BONE, RAG, ROT, STEEL), 7: (CHAOS, RED, GOLD, STEEL), 8: (SKIN, PURPLE, GOLD, WOOD),
    9: (RED, BLACK, GOLD, STEEL), 10: (WHITE, BLACK, RED, GOLD), 11: (GHOST, GHOST, GHOST, GHOST), 12: (SKIN, RED, GOLD, STEEL),
}
PALETTE = {}
for g, four in GROUPS.items():
    PALETTE[g * 16] = rgb(0, 0, 0)
    for slots, colours in zip(SLOTS, four):
        for s, c in zip(slots, colours):
            PALETTE[g * 16 + s] = c
    PALETTE[g * 16 + 14] = rgb(2, 1, 1)
    PALETTE[g * 16 + 15] = rgb(7, 7, 7)
PALETTE.update({1: rgb(1, 0, 0), 2: rgb(7, 6, 1)})      # the pointer

HOLE = -1
# id prefix: group, and rules: x0, y0, x1, y1 (the middle of an area), slot. The first that fits. The last slot is for the rest.
MIRRORED = 3        # the second three of each six frames look the other way: x counts from the right


def hero(n):
    return (n - 16) % 12 // 6, (n - 16) % 6 >= MIRRORED


def rules(kind, n):
    if kind == 'barbarian':
        back, _ = hero(n)
        return 1, [(17, 0, 24, 16, 3), (0, 0, 24, 5 if not back else 12, 1), (5, 17, 19, 26, 2), (0, 29, 24, 36, 2)], 0
    if kind == 'dwarf':
        back, _ = hero(n)
        if back:
            return 2, [(0, 0, 24, 6, 3), (18, 12, 24, 24, 3), (0, 22, 24, 32, 1)], 2
        return 2, [(5, 0, 18, 4, 3), (8, 4, 17, 8, 0), (0, 8, 6, 14, 0), (18, 8, 24, 14, 0), (6, 8, 19, 19, 1), (0, 14, 9, 25, 3)], 2
    if kind == 'elf':
        back, _ = hero(n)
        return 3, [(18, 0, 24, 14, 3) if not back else (19, 0, 24, 8, 3), (0, 0, 6 if back else 0, 8, 3), (0, 14, 4, 20, 0), (20, 14, 24, 20, 0),
                   (8, 3, 17, 7, 1 if back else 0), (6, 0, 18, 3, 1), (0, 29, 24, 40, 3)], 2
    if kind == 'wizard':
        back, _ = hero(n)
        return 4, [(17, 3, 24, 34, 3) if not back else (0, 0, 6, 30, 3), (4, 0, 16, 3, 0 if not back else 1), (18, 0, 24, 6, 0), (0, 0, 5, 6, 0),
                   (5, 3, 17, 9, 1), (0, 29, 24, 40, 3)], 2
    return {
        '0': (5, [(5, 0, 24, 5, 3), (20, 7, 24, 18, 0), (5, 18, 19, 31, 1)], 0),
        '1': (5, [(9, 0, 24, 8, 3), (7, 15, 14, 24, 2), (4, 26, 24, 36, 1)], 0),
        '2': (5, [(0, 0, 9, 9, 3), (8, 20, 16, 40, 1)], 0),
        '3': (7, [(14, 0, 24, 8, 1), (8, 19, 22, 33, 3), (0, 5, 9, 13, 2)], 0),
        '4': (6, [(2, 0, 24, 6, 3), (19, 0, 24, 24, 3), (6, 13, 17, 24, 1)], 0),
        '5': (6, [(7, 0, 17, 6, 2), (15, 19, 24, 34, 3), (3, 6, 22, 14, 3), (0, 14, 7, 20, 2), (6, 20, 17, 28, 1)], 2),
        '6': (6, [(0, 0, 24, 40, 0)], 0),
        '7': (8, [(8, 2, 16, 6, 0), (8, 16, 17, 40, 2), (0, 18, 5, 23, 0), (18, 18, 24, 23, 0)], 1),
    }[str(n)]


def paint(id):
    kind, n = id.split('/')
    n = int(n)
    bits = ink(id)
    h, w = len(bits), len(bits[0])
    group, boxes, rest = rules(kind, n)
    mirrored = kind in ('barbarian', 'dwarf') and hero(n)[1]      # the others hold their things on the same side
    of, found = areas(bits)
    ground = max(y for y in range(h) for x in range(w) if bits[y][x])
    slot = []
    for pixels in found:
        xs, ys = [p[0] for p in pixels], [p[1] for p in pixels]
        cx, cy = sum(xs) / len(xs), sum(ys) / len(ys)
        if mirrored:
            cx = w - 1 - cx
        s = rest
        for x0, y0, x1, y1, m in boxes:
            if x0 <= cx < x1 and y0 <= cy < y1:
                s = m
                break
        # what goes out at the edges is behind the figure, and so is the ground between the legs: it has a wide flat foot
        edge = min(xs) == 0 or max(xs) == w - 1 or min(ys) == 0
        foot = sum(1 for x in set(xs) if max(b for a, b in pixels if a == x) >= ground - 7)
        if id == 'monster/3':
            edge = edge and (cy < 5 or cy > 26 and cx > 17)
        elif id == 'monster/7':
            edge, foot = edge and not 7 < cx < 17, 0
        if edge and len(pixels) > 6 or foot > 5 and len(pixels) > 12:
            s = HOLE
        slot.append(s)
    out = [[CLEAR] * w for _ in range(h)]

    def depth(x, y, dx, dy):
        k, a = 0, of[y][x]
        while 0 <= x + dx < w and 0 <= y + dy < h and of[y + dy][x + dx] == a and k < 4:
            x, y, k = x + dx, y + dy, k + 1
        return k
    for y in range(h):
        for x in range(w):
            a = of[y][x]
            if a is None or slot[a] == HOLE:
                continue
            up = depth(x, y, -1, 0) + depth(x, y, 0, -1)
            down = depth(x, y, 1, 0) + depth(x, y, 0, 1)
            shade = 2 if down > up else 0 if up > down + 1 else 1
            if len(found[a]) < 3:
                shade = 1
            out[y][x] = group * 16 + SLOTS[slot[a]][shade]
    for y in range(h):
        for x in range(w):
            if not bits[y][x]:
                continue
            near, open_ = {}, False
            for dy in (-1, 0, 1):
                for dx in (-1, 0, 1):
                    if not (0 <= x + dx < w and 0 <= y + dy < h):
                        open_ = True
                        continue
                    a = of[y + dy][x + dx]
                    if a is None:
                        continue
                    if slot[a] == HOLE:
                        open_ = True
                    else:
                        near[slot[a]] = near.get(slot[a], 0) + (2 if not (dx and dy) else 1)
            c = 0
            if near and not open_:
                c = SLOTS[max(near, key=lambda k: near[k])][0]
            elif not near and y > ground - 6:
                c = 14
            out[y][x] = group * 16 + c
    save(id, out, PALETTE)


if __name__ == '__main__':
    import common
    for id in common.PICTURES:
        if id.split('/')[0] in ('monster', 'barbarian', 'dwarf', 'elf', 'wizard'):
            paint(id)
