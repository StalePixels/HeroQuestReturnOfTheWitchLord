#!/usr/bin/env python3
"""Paints the frame, the walls, the doors, the furniture and the fights: art/<id>.png.
And the floor, which is all our own: data/floor.bin.

The original shades with patterns of dots. A weighted mean of 3 by 3 pixels takes such a
pattern to one flat tone and keeps the lines, so each pixel gets a tone from 0 to 1. The
material at its place gives the colours for the tones.
"""
import os
import common
from common import CLEAR, ROOT, areas, ink, rgb, save
import original as o

KERNEL = [(dx, dy, (2 - abs(dx)) * (2 - abs(dy))) for dy in (-1, 0, 1) for dx in (-1, 0, 1)]


def tones(bits, bright=True):
    h, w = len(bits), len(bits[0])
    out = []
    for y in range(h):
        row = []
        for x in range(w):
            t = n = 0
            for dx, dy, k in KERNEL:
                if 0 <= x + dx < w and 0 <= y + dy < h:
                    t += k * bits[y + dy][x + dx]
                    n += k
            row.append(t / n if bright else 1 - t / n)
        out.append(row)
    return out


def blend(stops, n):
    """n colours of the Next through some stops, from dark to light."""
    out = []
    for i in range(n):
        p = i * (len(stops) - 1) / (n - 1)
        k = min(int(p), len(stops) - 2)
        a, b = stops[k], stops[k + 1]
        out.append(rgb(*(round(int(a[c]) + (int(b[c]) - int(a[c])) * (p - k)) for c in range(3))))
    return out


def pick(tone, first, count):
    return first + min(count - 1, int(tone * count))


# ---- the room: the palette of Layer 2
ROOM = {}
TINTED, TINTS = 16, 16          # the program gives these the colour of each room
ROOM.update({TINTED + i: c for i, c in enumerate(blend(['000', '222', '444', '666', '777'], 16))})
RAMPS = {'cloth': ['000', '200', '500', '711', '754'], 'silver': ['000', '112', '334', '556', '777'], 'skin': ['100', '310', '532', '754', '776'],
         'gold': ['000', '210', '530', '751', '775'], 'bone': ['000', '112', '344', '665', '777'], 'steel': ['000', '012', '124', '247', '577'],
         'wood': ['000', '210', '320', '531', '753'], 'outside': ['000', '001', '112', '223', '334'], 'moss': ['000', '020', '141', '363', '675'], 'ember': ['000', '201', '513', '725', '767']}
AT = {}
for n, (name, stops) in enumerate(RAMPS.items()):
    AT[name] = 32 + 16 * n
    ROOM.update({AT[name] + i: c for i, c in enumerate(blend(stops, 16))})
SHEET = 12                      # 12 to 15: the ground of the diamond
ROOM.update({SHEET + i: c for i, c in enumerate(blend(['542', '764'], 4))})


def diamond():
    """The cells that get the colour of the room."""
    cells = set()
    for n in range(17):
        a = o.word('game', 0xC170 + 3 * n) - 0x5800
        for i in range(o.at('game', 0xC172 + 3 * n, 1)[0] + 1):
            cells.add(((a + i) % 32, (a + i) // 32))
    return cells


def frame():
    bits = ink('screen/frame')
    colours = o.at('shop', 0xD800, 768)
    inside = diamond()
    light = [[bits[y][x] if (x // 8, y // 8) not in inside else 0 for x in range(256)] for y in range(192)]
    t = tones(light)
    out = []
    for y in range(192):
        row = []
        for x in range(256):
            cell = (x // 8, y // 8)
            if cell in inside:
                near = sum(bits[b][a] for a, b in ((x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)) if 0 <= a < 256 and 0 <= b < 192 and (a // 8, b // 8) in inside)
                row.append(AT['outside'] + 1 if bits[y][x] else SHEET + (3 if not near else 1))
                continue
            c = colours[cell[1] * 32 + cell[0]] & 7
            if 24 <= cell[0] <= 30 and cell[1] < 2:
                c = 6
            name = {1: 'steel', 2: 'cloth', 5: 'bone', 6: 'skin' if y < 96 else 'gold', 7: 'silver'}.get(c, 'silver')
            # dark where the name and the numbers of the hero are
            tone = t[y][x] ** .85 * (.3 if cell[0] < 9 and cell[1] < 4 else 1)
            row.append(pick(tone, AT[name], 16))
        out.append(row)
    save('screen/frame', out, ROOM)


def outside(bits, corners):
    """What a wall or a thing does not cover: the clear areas at these edges."""
    of, found = areas(bits)
    h, w = len(bits), len(bits[0])
    out = set()
    for n, pixels in enumerate(found):
        for x, y in pixels:
            if x in (0, w - 1) and 'x' in corners or y in (0, h - 1) and 'y' in corners:
                out.add(n)
                break
    return of, out


def slope(x, y, up):
    """Whether a pixel is on the wall: a wall is a slanted strip, 24 wide, that goes 12 down or up."""
    k = x // 2
    return (12 - k <= y <= 50 - k) if up else (k <= y <= 38 + k)


def walls():
    for n in range(6):
        id = 'room/wall%d' % n
        bits = ink(id)
        up = n in (0, 4, 5)
        t = tones(bits, False)
        out = []
        for y in range(50):
            row = []
            for x in range(24):
                if not slope(x, y, up) and not bits[y][x]:
                    row.append(CLEAR)
                    continue
                wood = n in (2, 4) and (5 <= x <= 20 if n == 2 else 4 <= x <= 17) and y > 11 + (abs(x - 12) // 3)
                tone = t[y][x]
                # the left side is away from the light
                tone = tone * .7 + .08 if n in (0, 4, 5) else tone * .88
                row.append(pick(tone, AT['wood'] if wood else TINTED, 16))
            out.append(row)
        save(id, out, ROOM)


# ---- things: groups of the sprite palette. Index 3 of a group is transparent.
FIGURE = {}
WOOD_GROUP, STONE_GROUP, GOLD_GROUP = 13, 14, 15
LONG = [0, 1, 2, 4, 5, 6, 7, 8, 9]              # nine tones
SHORT = [10, 11, 12, 13, 14, 15]                # six of another material
for g, a, b in ((WOOD_GROUP, ['000', '210', '431', '642', '764'], ['111', '223', '445', '667', '777']),
                (STONE_GROUP, ['000', '112', '333', '555', '777'], ['200', '500', '720', '750', '776']),
                (GOLD_GROUP, ['000', '210', '530', '751', '776'], ['100', '300', '600', '731', '775'])):
    FIGURE.update({g * 16 + i: c for i, c in zip(LONG, blend(a, 9))})
    FIGURE.update({g * 16 + i: c for i, c in zip(SHORT, blend(b, 6))})
    FIGURE[g * 16 + 3] = (255, 0, 255)


def thing(id, group, second=lambda x, y: False, edges='xy', floor=.12, holes=()):
    bits = ink(id)
    of, out_ = outside(bits, edges)
    for p in holes:
        if of[p[1]][p[0]] is not None:
            out_.add(of[p[1]][p[0]])
    h, w = len(bits), len(bits[0])
    t = tones(bits, False)
    rows = []
    for y in range(h):
        row = []
        for x in range(w):
            if not bits[y][x] and of[y][x] in out_:
                row.append(CLEAR)
                continue
            solid = all(bits[b][a] for a in range(max(0, x - 1), min(w, x + 2)) for b in range(max(0, y - 1), min(h, y + 2)))
            # a solid black side is the material in shadow, and not a hole
            tone = .26 if solid else max(t[y][x], floor if bits[y][x] else .3)
            open_ = bits[y][x] and any(not (0 <= a < w and 0 <= b < h) or not bits[b][a] and of[b][a] in out_ for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)))
            if open_:
                tone = 0
            s = SHORT if second(x, y) else LONG
            row.append(group * 16 + s[min(len(s) - 1, int(tone * len(s)))])
        rows.append(row)
    from figures import PALETTE
    save(id, rows, {**FIGURE, **PALETTE})


def things():
    for n in (6, 7, 8, 9):
        def wood(x, y, n=n):
            return not (n in (6, 8) and 6 <= x <= 17 and y > 12)
        thing('room/wall%d' % n, WOOD_GROUP, wood, holes=[(12, 25)] if n in (7, 9) else ())
    for n in range(75, 92):
        group = STONE_GROUP if n in (82, 83, 87, 89) else WOOD_GROUP
        second = {87: lambda x, y: 14 < x < 28 and 24 < y < 42, 89: lambda x, y: 12 < x < 26 and 24 < y < 42,
                  86: lambda x, y: 13 < x < 36 and y > 36 - x / 2, 88: lambda x, y: 4 < x < 27 and y > 16 + x / 2,
                  85: lambda x, y: y < 34, 91: lambda x, y: y < 34}.get(n, lambda x, y: False)
        thing('furniture/%d' % n, group, second)
    thing('thing/64', GOLD_GROUP, lambda x, y: 6 < y < 9)
    thing('thing/65', GOLD_GROUP, lambda x, y: 9 < x < 14 and 5 < y < 16)


# ---- the fights: a palette of their own
FIGHT = {}
FIGHT_RAMPS = {'night': ['000', '001', '113', '225', '447'], 'blood': ['000', '200', '500', '720', '764'], 'violet': ['000', '101', '213', '435', '667'],
               'leaf': ['000', '010', '131', '352', '675'], 'water': ['000', '012', '135', '367', '777'], 'gold': ['000', '210', '530', '751', '776'],
               'white': ['000', '112', '334', '556', '777'], 'skin': ['100', '310', '532', '754', '776'], 'hair': ['100', '310', '520', '741', '774'],
               'beard': ['000', '200', '410', '631', '765'], 'robe': ['000', '003', '116', '347', '677'], 'wall': ['000', '111', '222', '433', '655']}
# the wall behind the pages has the same indexes and colours in both palettes
FIGHT_RAMPS = dict(list(FIGHT_RAMPS.items())[:8] + [('outside', RAMPS['outside'])] + list(FIGHT_RAMPS.items())[8:])
assert AT['outside'] == 16 * 9
FIGHT_AT = {}
for n, (name, stops) in enumerate(FIGHT_RAMPS.items()):
    first = 16 * (n + 1)
    FIGHT_AT[name] = first
    FIGHT.update({first + i: c for i, c in enumerate(blend(stops, 16))})
PLAIN = {0: 'wall', 1: 'night', 2: 'blood', 3: 'violet', 4: 'leaf', 5: 'water', 6: 'gold', 7: 'white'}
FIGHTS = {'fight/failed': {2: 'beard', 3: 'wall', 1: 'night'}, 'fight/wizard': {4: 'robe', 6: 'skin', 5: 'white', 3: 'wall', 1: 'robe'},
          'fight/dwarf': {6: 'skin', 7: 'beard', 5: 'water', 1: 'wall', 3: 'wall'}, 'fight/barbarian': {3: 'skin', 5: 'hair', 1: 'wall'},
          'blow/elf': {6: 'hair', 5: 'leaf', 3: 'wall', 1: 'leaf', 2: 'skin'}, 'blow/killed': {1: 'night', 3: 'wall'}}


def fights():
    for id, change in FIGHTS.items():
        p = common.PICTURES[id]
        colours = o.at(p['region'], int(p['address'], 16) + 1024, 128)
        t = tones(ink(id))
        rows = []
        for y in range(64):
            row = []
            for x in range(128):
                c = colours[y // 8 * 16 + x // 8] & 7
                name = change.get(c, PLAIN[c])
                row.append(pick(t[y][x] ** .85, FIGHT_AT[name], 16))
            rows.append(row)
        save(id, rows, FIGHT)


# ---- the floor. Nothing of it is from the original but its size: a square is 48 by 24.
def uv(x, y):
    """The place on the square, 0 to 1 along both of its sides: u to the lower right, v to the lower left."""
    a, b = (x + .5 - 24) / 24, (y + .5) / 12
    return (b + a) / 2, (b - a) / 2


def noise(a, b, seed=0):
    n = (a * 374761393 + b * 668265263 + seed * 69069) & 0xFFFFFFFF
    n = ((n ^ n >> 13) * 1274126177) & 0xFFFFFFFF
    return (n >> 16 & 255) / 255


def slab(u, v):
    edge = min(u, v, 1 - u, 1 - v)
    if edge < .035:
        return 4
    if min(u, v) < .085:
        return 13
    if max(u, v) > .92:
        return 8
    tone = 11 if noise(int(u * 6), int(v * 6), 5) > .22 else 10
    crack = abs((u - .55) * .9 + (v - .3) * .35)
    if crack < .022 and .12 < v < .5:
        tone = 7
    return tone


def stairs(u, v):
    """Two squares each way: steps go down along v, inside a rim."""
    if min(u, v, 2 - u, 2 - v) < .03:
        return 4
    if min(u, v) < .12 or max(u, v) > 1.88:
        return 12
    k = (v - .12) / 1.76 * 7
    n, part = int(k), k - int(k)
    deep = n + 1
    if u < .12 + deep * .035:
        return max(1, 9 - deep)
    if part > .8:
        return max(0, 5 - n // 2)
    return max(1, 12 - int(n * 1.5))


def pit(u, v):
    edge = min(u, v, 1 - u, 1 - v)
    if edge < .035:
        return 4
    if edge < .12:
        return 12 if min(u, v) < .12 else 9
    if u < .3 or v < .3:
        side = min(u, v)
        return 6 if u < v else 4 if side < .22 else 3
    return 1


STONES = [(.3, .3, .2), (.62, .25, .17), (.45, .55, .22), (.75, .55, .18), (.25, .68, .17), (.58, .8, .15), (.85, .8, .1)]


def rubble(u, v):
    best = slab(u, v)
    for a, b, r in STONES:
        d = ((u - a) ** 2 + (v - b) ** 2) ** .5
        if d < r:
            lit = 1 - ((u - a) + (v - b)) / r
            best = 2 if d > r * .86 else int(6 + 4 * lit)
    return min(15, best)


def floors():
    tiles = [slab, lambda u, v: stairs(u, v), lambda u, v: stairs(u, v + 1), lambda u, v: stairs(u + 1, v), lambda u, v: stairs(u + 1, v + 1), pit, rubble]
    data = bytearray()
    for f in tiles:
        for y in range(24):
            for x in range(48):
                u, v = uv(x, y)
                data.append(TINTED + max(0, min(15, f(u, v))) if 0 <= u < 1 and 0 <= v < 1 else CLEAR)
    os.makedirs(os.path.join(ROOT, 'data'), exist_ok=True)
    with open(os.path.join(ROOT, 'data', 'floor.bin'), 'wb') as f:
        f.write(data)


def backdrop():
    """The wall behind the menus and the fights: 128 by 64, and it joins with itself on each side. All our own."""
    first, data = AT['outside'], bytearray()
    course = 16
    for y in range(64):
        row = y // course
        # stones of different lengths in each course
        cuts = [(0, 38, 70, 104), (18, 54, 90, 116), (8, 40, 78, 110), (24, 60, 84, 122)][row]
        for x in range(128):
            left = max([c for c in cuts if c <= x] or [cuts[-1] - 128])
            right = min([c for c in cuts if c > x] or [cuts[0] + 128])
            stone = noise(left % 128, row, 7)
            v = y % course
            a, b = x - left, right - 1 - x
            tone = 5 + int(stone * 3)
            if v == 0 or a == 0:
                tone = 1
            elif v == 1 or a == 1:
                tone += 2
            elif v == course - 1 or b == 0:
                tone -= 2
            elif noise(x // 2, y // 2, 11) > .86:
                tone += 1 if noise(x // 2, y // 2, 12) > .5 else -1
            if (v < 3 or v > course - 3) and (a < 2 or b < 2) and tone > 2:
                tone = 2
            data.append(first + max(0, min(15, tone)))
    with open(os.path.join(ROOT, 'data', 'wall.bin'), 'wb') as f:
        f.write(data)


if __name__ == '__main__':
    backdrop()
    frame()
    walls()
    things()
    fights()
    floors()
