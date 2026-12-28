#!/usr/bin/env python3
"""Writes tools/map/map.json: every item of the original, with its pieces in the disk image.

A line is: id, kind, file, address, length, and what the decoder needs.
"""
import json
import os
import original as o

I = []


def item(id, kind, name, address, length, **more):
    I.append(dict(id=id, kind=kind, mem=name, address='0x%04X' % address, length=length,
                  pieces=[{'file': 1, 'offset': a, 'length': n} for a, n in o.pieces(name, address, length)], **more))


def bitmap(id, name, address, wb, h, **more):
    item(id, 'bitmap', name, address, wb * h, width_bytes=wb, height=h, **more)


def span(id, kind, name, first, last, **more):
    item(id, kind, name, first, last - first + 1, **more)


# ---- main program
CODE = [(0x6400, 0x6440), (0x6D81, 0x6FD2), (0x6FD7, 0x715E), (0x7161, 0x71DC), (0x71DE, 0x7775), (0x77A6, 0x7AA3), (0x7B26, 0x7DE3),
        (0x7DE8, 0x7F30), (0x7F75, 0x812E), (0x8143, 0x8225), (0x822B, 0x8451), (0x845A, 0x84EF), (0x850E, 0x87C3), (0x882A, 0x8A77),
        (0x8A90, 0x8BB5), (0x8BBF, 0x8D04), (0x8D0B, 0x8D96), (0x8DB1, 0x8EBD), (0x8EBF, 0x8EFD), (0x8F0A, 0x8F4C), (0x8F68, 0x9167),
        (0x91F0, 0x928A), (0x92A5, 0x9310), (0x9341, 0x9423), (0x95CD, 0x9791), (0x97CE, 0x9CCA), (0x9CD7, 0x9D32), (0x9D34, 0x9FDE),
        (0x9FE9, 0xA132), (0xA137, 0xA176), (0xA221, 0xA295), (0xA2A2, 0xA3B2), (0xA3C1, 0xA591), (0xA59E, 0xA63B), (0xA648, 0xA69C), (0xFD60, 0xFDE7)]
for a, b in CODE:
    span('code/%04x' % a, 'code', 'game', a, b)
VARS = [(0x6441, 0x6D80), (0x6FD3, 0x6FD6), (0x715F, 0x7160), (0x71DD, 0x71DD), (0x7AD0, 0x7B25), (0x8D97, 0x8D9A), (0x8EBE, 0x8EBE), (0x928B, 0x92A4),
        (0x9D33, 0x9D33), (0xA69D, 0xA700), (0xE700, 0xFD5F)]
for a, b in VARS:
    span('vars/%04x' % a, 'variables', 'game', a, b)
TABLES = [('hero_names', 0x7776, 0x77A5), ('spell_targets', 0x7AA4, 0x7AAF), ('spell_code', 0x7AB0, 0x7AC7), ('hero_pointers', 0x7AC8, 0x7ACF),
          ('body_max', 0x7DE4, 0x7DE7), ('things_icons', 0x7F31, 0x7F74), ('sides', 0x812F, 0x8142), ('potion_bits', 0x8226, 0x822A),
          ('facing', 0x8452, 0x8459), ('teleport', 0x84F0, 0x850D), ('furniture', 0x87C4, 0x8829), ('floor_widths', 0x8A78, 0x8A8F),
          ('frame_parts', 0x8BB6, 0x8BBE), ('scroll_parts', 0x8D05, 0x8D0A), ('find_code', 0x8D9B, 0x8DB0), ('text_gold', 0x8EFE, 0x8F09),
          ('text_moves', 0x8F4D, 0x8F56), ('text_dice', 0x8F57, 0x8F67), ('map_furniture', 0x9168, 0x91EF), ('things_boxes', 0x9311, 0x9340),
          ('things_names', 0x9424, 0x95CC), ('fight_pictures', 0x9792, 0x97CD), ('mist_code', 0x9CCB, 0x9CD6), ('trap_effects', 0x9FDF, 0x9FE8),
          ('text_name_plates', 0xA133, 0xA136), ('text_morcar', 0xA177, 0xA220), ('plot_code', 0xA296, 0xA2A1), ('shift_code', 0xA3B3, 0xA3C0),
          ('save_code', 0xA592, 0xA59D), ('heroes', 0xA701, 0xA768), ('pointer', 0xA769, 0xA77C), ('dice', 0xA77D, 0xA782), ('weapons', 0xA783, 0xA789),
          ('monster_types', 0xA78A, 0xA7DD), ('screen_lines', 0xA7DE, 0xA93D), ('messages', 0xA93E, 0xAED4), ('icons', 0xB105, 0xB141),
          ('monster_names', 0xB142, 0xB205), ('content_names', 0xB206, 0xB2C0), ('gold_finds', 0xB2C1, 0xB2E4), ('view', 0xB2E5, 0xB33D),
          ('grid_rows', 0xB33E, 0xB363), ('door_places', 0xB364, 0xB3C3), ('texts', 0xB3C4, 0xBDFB), ('walk', 0xBDFC, 0xBE7F),
          ('sprites', 0xBE80, 0xBF87), ('floor_tiles', 0xBF88, 0xBF9F), ('map_tiles', 0xBFA0, 0xBFDF), ('map_contents', 0xBFE0, 0xC01F),
          ('tile_places', 0xC020, 0xC05B), ('points', 0xC05C, 0xC0C3), ('rooms', 0xC0C4, 0xC16F), ('diamond', 0xC170, 0xC1A2)]
for n, a, b in TABLES:
    span('table/' + n, 'data', 'game', a, b)
bitmap('font/play', 'game', 0xAED5, 1, 560, first_code=0x30, used_by='8D0B')
for n in range(2):
    item('pointer/%d' % n, 'masked_pointer', 'game', 0xC1A3 + 0x60 * n, 0x60, width_bytes=3, height=16, used_by='A2A2')
span('game/spare', 'data', 'game', 0xC263, 0xC5BE)
for n in range(10):
    bitmap('room/wall%d' % n, 'game', 0xC5BF + 150 * n, 3, 50, used_by='89E8, B364, B3A4')
seen = {}
for n in range(66):
    wd, h, a = o.at('game', 0xBE80 + 4 * n, 1)[0], o.at('game', 0xBE81 + 4 * n, 1)[0], o.word('game', 0xBE82 + 4 * n)
    if a not in seen:
        seen[a] = n
        group = 'monster' if n < 16 else ('barbarian', 'dwarf', 'elf', 'wizard')[(n - 16) // 12] if n < 64 else 'thing'
        bitmap('%s/%d' % (group, n), 'game', a, wd // 8, h, used_by='the table at BE80, record %d' % n)
for n, a in enumerate((0xE4A8, 0xE520, 0xE598, 0xE610, 0xE688, 0xFF01, 0xFF79)):
    item('floor/%d' % n, 'floor', 'game', a, 120, used_by='8A20, BF88')

# ---- menus and furniture
item('screen/frame', 'screen', 'shop', 0xC000, 6912, used_by='98F4')
span('shop/filler1', 'data', 'shop', 0xDB00, 0xDB57)
span('menu/program', 'code', 'shop', 0xDB58, 0xECFF, note='runs at 5B00')
for n in range(17):
    e = o.at('game', 0x87C4 + 6 * n, 6)
    bitmap('furniture/%d' % (75 + n), 'shop', e[4] | e[5] << 8, e[0] + 1, e[1], used_by='8750')
seen = set()
for n in range(17):
    e = o.at('game', 0x9168 + 8 * n, 8)
    a = e[2] | e[3] << 8
    if a not in seen:
        seen.add(a)
        bitmap('mapthing/%d' % (75 + n), 'shop', a, e[6], e[7] * 1, used_by='90E7')

# ---- quests
for q in range(10):
    name = 'lev8' if q > 4 else 'lev1'
    a = o.word('shop', 0x663C + 2 * q - 0x5B00 + 0xDB58)
    head = a + 0x400 + 12 + 86
    h = o.at(name, head, 11)
    v = [h[2 * i] | h[2 * i + 1] << 8 for i in range(5)] + [h[10]]
    g = 'quest%d/' % q
    item(g + 'grid', 'grid', name, a, 512)
    item(g + 'edges', 'grid', name, a + 512, 512)
    item(g + 'start', 'data', name, a + 1024, 12)
    item(g + 'finds', 'data', name, a + 1036, 86)
    item(g + 'index', 'data', name, head, 11)
    if v[2] != 11:
        item(g + 'gap', 'data', name, head + 11, v[2] - 11)
    item(g + 'monsters', 'monsters', name, head + v[2], v[3])
    if v[4] > v[2] + v[3]:
        item(g + 'gap2', 'data', name, head + v[2] + v[3], v[4] - v[2] - v[3])
    item(g + 'objects', 'objects', name, head + v[4], 3 * v[5])
    item(g + 'text', 'text', name, head + v[0], v[1])

# ---- sound
span('sound/index', 'data', 'music', 0xC000, 0xD387)
span('sound/player', 'code', 'music', 0xD388, 0xDC07)
span('sound/notes', 'data', 'music', 0xDC08, 0xDE9D)
span('sound/effect_player', 'code', 'music', 0xDE9E, 0xE267)
span('sound/effect_vars', 'variables', 'music', 0xE268, 0xE303)
for n, (name, a) in {'failed': ('music', 0xED00), 'wizard': ('music', 0xF180), 'dwarf': ('music', 0xF600), 'barbarian': ('music', 0xFA80),
                     'elf': ('pics', 0xC440), 'killed': ('pics', 0xC8C0)}.items():
    item('fight/' + n, 'fight', name, a, 1152, used_by='9724, 96FD')
bitmap('font/gothic', 'pics', 0xC000, 1, 544, first_code=0x30, used_by='5D3D')
bitmap('font/plain', 'pics', 0xC220, 1, 544, first_code=0x30, used_by='5D3D')
item('loader/program', 'code', 'newone', 0x4000, 2048)

if __name__ == '__main__':
    with open(os.path.join(o.HERE, 'map.json'), 'w') as f:
        f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in I) + '\n]\n')
    print(len(I), 'items')
