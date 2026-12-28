#!/usr/bin/env python3
"""Decodes every item of map.json and writes pictures and texts to build/map/check/.

It stops when an item is outside the file, when two items overlap, or when a
pointer in a table leads to something that is not an item. Then it lists the
bytes of the disk image that are in no item.
"""
import json
import os
import sys
from PIL import Image
import original as o
import scr

OUT = os.path.join(o.ROOT, 'build', 'map', 'check')
with open(os.path.join(o.HERE, 'map.json')) as f:
    ITEMS = json.load(f)
disk, owner, starts = o.disk(), {}, {}


def fail(text):
    sys.exit('map.json: ' + text)


def bits(data, wb, h):
    im = Image.new('L', (wb * 8, h))
    im.putdata([255 * (data[y * wb + x // 8] >> 7 - x % 8 & 1) for y in range(h) for x in range(wb * 8)])
    return im


def floor(data):
    im, at = Image.new('L', (48, 24)), 0
    for y, n in enumerate(o.at('game', 0x8A78, 24)):
        for x in range(8 * n):
            im.putpixel((x, y), 255 * (data[at + x // 8] >> 7 - x % 8 & 1))
        at += n
    return im


def fight(d):
    im = Image.new('RGB', (128, 64))
    for y in range(64):
        for x in range(128):
            a = d[1024 + y // 8 * 16 + x // 8]
            v = 255 if a & 64 else 205
            c = a & 7 if d[y * 16 + x // 8] >> 7 - x % 8 & 1 else a >> 3 & 7
            im.putpixel((x, y), (v * (c >> 1 & 1), v * (c >> 2), v * (c & 1)))
    return im


def text(d):
    out, i = '', 0
    while i < len(d):
        c = d[i]
        i += 1
        if c == 0xFF:
            out += '\n%*s' % (d[i], '')
            i += 2
        elif c == 0xFB:
            i += 1
        elif c == 0xFC:
            i += 4
        elif c in (0, 0xFA):
            if i != len(d):
                fail('a text ends %d bytes before its item' % (len(d) - i))
        elif c != 0xFE:
            out += {'_': ' ', ':': '.', ';': ',', '=': "'", '>': '!'}.get(chr(c), chr(c))
    return out


os.makedirs(OUT, exist_ok=True)
for it in ITEMS:
    data = b''
    for p in it['pieces']:
        if p['offset'] + p['length'] > len(disk):
            fail(it['id'] + ' is outside the file')
        for a in range(p['offset'], p['offset'] + p['length']):
            if a in owner:
                fail('%s and %s share the byte at %d' % (it['id'], owner[a], a))
            owner[a] = it['id']
        data += disk[p['offset']:p['offset'] + p['length']]
    if len(data) != it['length'] or data != o.at(it['mem'], int(it['address'], 16), it['length']):
        fail(it['id'] + ': the pieces are not the bytes at its address')
    starts[it['mem'], int(it['address'], 16)] = it
    name, k = os.path.join(OUT, it['id'].replace('/', '-')), it['kind']
    if k == 'bitmap':
        bits(data, it['width_bytes'], it['height']).save(name + '.png')
    elif k == 'floor':
        floor(data).save(name + '.png')
    elif k == 'screen':
        scr.image(data).save(name + '.png')
    elif k == 'fight':
        fight(data).save(name + '.png')
    elif k == 'text':
        with open(name + '.txt', 'w') as f:
            f.write(text(data) + '\n')
    elif k in ('monsters', 'objects', 'grid'):
        n = {'monsters': 10, 'objects': 3, 'grid': 26}[k]
        with open(name + '.txt', 'w') as f:
            for i in range(0, len(data), n):
                f.write(' '.join('%02X' % c for c in data[i:i + n]) + '\n')
        if k == 'objects' and any(data[i] > 25 or data[i + 1] > 18 for i in range(0, len(data), 3)):
            fail(it['id'] + ' has an object outside the grid')
        if k == 'monsters' and any(data[i + 9] > 15 for i in range(0, len(data), 10)):
            fail(it['id'] + ' has an unknown monster')


def points(table, mem, address):
    if (mem, address) not in starts:
        fail('%s has a pointer to %s %04X, which is no item' % (table, mem, address))


for n in range(66):
    points('sprites', 'game', o.word('game', 0xBE82 + 4 * n))
for n in range(16):
    points('furniture', 'shop', o.word('game', 0x87C8 + 6 * n))
for t in (0xB364, 0xB3A4):
    for n in range(8 if t == 0xB3A4 else 16):
        a = o.word('game', t + 2 + 4 * n)
        if a:
            points('door_places', 'game', a)
for n in range(12):
    points('floor_tiles', 'game', o.word('game', 0xBF88 + 2 * n))
gap = start = None
print(len(ITEMS), 'items. In no item:')
for a in range(len(disk) + 1):
    free = a < len(disk) and a not in owner
    if free and start is None:
        start = a
    if not free and start is not None:
        if set(disk[start:a]) != {0xE5}:
            print('  %6d:%-5d %s' % (start, a - start, 'track header' if disk[start:start + 10] == b'Track-Info' else disk[start:start + 12].hex(' ')))
        start = None
