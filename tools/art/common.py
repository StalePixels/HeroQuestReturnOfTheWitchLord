"""What the painters share: the original's pixels, palettes, and PNGs with the right indexes.

A painter reads the shapes from the original at run time. It holds none of them.
"""
import json
import os
import sys
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
import original as o  # noqa: E402

CLEAR = 227
with open(os.path.join(ROOT, 'gfx', 'pictures.json')) as f:
    PICTURES = {p['id']: p for p in json.load(f)['pictures']}


def ink(id):
    """The set bits of a picture, as rows of 0 and 1."""
    p = PICTURES[id]
    wb, h, a = p['width_bytes'], p['height'], int(p['address'], 16)
    d = o.at(p['region'], a, 6144 if p['kind'] == 'screen' else wb * h)

    def row(y):
        return ((y & 0xC0) << 5 | (y & 7) << 8 | (y & 0x38) << 2) if p['kind'] == 'screen' else y * wb
    return [[d[row(y) + x // 8] >> 7 - x % 8 & 1 for x in range(wb * 8)] for y in range(h)]


def rgb(r, g, b):
    """A colour of the Next, each part 0 to 7."""
    return tuple(v * 255 // 7 for v in (r, g, b))


def ramp(*steps):
    return [rgb(*(int(c) for c in s)) for s in steps]


def save(id, rows, palette):
    im = Image.new('P', (len(rows[0]), len(rows)))
    flat = []
    for i in range(256):
        flat += palette.get(i, (0, 0, 0)) if i != CLEAR else (255, 0, 255)
    im.putpalette(flat)
    im.putdata([c for r in rows for c in r])
    path = os.path.join(ROOT, 'art', id + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)


def areas(bits):
    """The clear areas of a picture: a number for each clear pixel, and the pixels of each area."""
    h, w = len(bits), len(bits[0])
    of, found = [[None] * w for _ in range(h)], []
    for y in range(h):
        for x in range(w):
            if bits[y][x] or of[y][x] is not None:
                continue
            todo, pixels = [(x, y)], []
            of[y][x] = len(found)
            while todo:
                a, b = todo.pop()
                pixels.append((a, b))
                for c, d in ((a + 1, b), (a - 1, b), (a, b + 1), (a, b - 1)):
                    if 0 <= c < w and 0 <= d < h and not bits[d][c] and of[d][c] is None:
                        of[d][c] = len(found)
                        todo.append((c, d))
            found.append(pixels)
    return of, found
