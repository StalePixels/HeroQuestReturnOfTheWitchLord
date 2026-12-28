#!/usr/bin/env python3
"""Makes gfx/pictures.json from map.json. It stops when a region does not hold an item's bytes."""
import json
import os
import sys
import original as o

# region: first page, and the pages of the finished pictures of its group
REGIONS = [('game', 48), ('shop', 53), ('lev1', 55), ('lev8', 57), ('music', 59), ('pics', 61)]
GROUPS = [('figures', 'game', 62, 10, ['monster', 'barbarian', 'dwarf', 'elf', 'wizard', 'thing', 'room']),
          ('house', 'shop', 72, 11, ['screen', 'furniture']), ('fights', 'music', 83, 4, ['fight']), ('blows', 'pics', 87, 2, ['blow']),
          ('quests1', 'lev1', 55, 0, []), ('quests2', 'lev8', 57, 0, [])]
SETS = ['room', 'figure', 'fight']
SET_OF = {'room': 'room', 'screen': 'room', 'fight': 'fight', 'blow': 'fight'}

with open(os.path.join(o.HERE, 'map.json')) as f:
    items = json.load(f)
pictures = []
for i in items:
    group, name = i['id'].split('/')
    if group not in sum((g[4] for g in GROUPS), []) and group != 'fight':
        continue
    if group == 'fight' and i['mem'] == 'pics':
        group = 'blow'
    p = {'id': group + '/' + name, 'region': i['mem'], 'address': i['address'], 'ink': 'black', 'sets': [SET_OF.get(group, 'figure')]}
    if i['kind'] == 'screen':
        p.update(kind='screen', width_bytes=32, height=192)
        length = 6144
    elif i['kind'] == 'fight':
        p.update(kind='bitmap', width_bytes=16, height=64)
        length = 1024
    else:
        p.update(kind='bitmap', width_bytes=i['width_bytes'], height=i['height'])
        length = i['length']
    if group in ('screen', 'fight', 'blow'):
        del p['ink']
    if group == 'room' and int(name[4:]) > 5:
        p['sets'] = ['figure']
    where = o.pieces(i['mem'], int(i['address'], 16), length)
    if sum(n for _, n in where) != length or where[0][0] != i['pieces'][0]['offset']:
        sys.exit('%s: the map and the region disagree' % i['id'])
    pictures.append(p)
out = {
    'regions': [{'name': n, 'page': p, 'first': '0x%04X' % o.first(n),
                 'pieces': [{'file': 1, 'offset': a, 'length': k} for a, k in o.pieces(n, o.first(n), len(o.mem(n)))]} for n, p in REGIONS],
    'groups': [{'name': n, 'region': r, 'page': p, 'pages': k, 'pictures': g} for n, r, p, k, g in GROUPS],
    'sets': [{'name': n, 'first': 0, 'count': 256} for n in SETS],
    'pictures': pictures,
    'data': [],
}
with open(os.path.join(o.ROOT, 'gfx', 'pictures.json'), 'w') as f:
    f.write('{\n' + ',\n'.join(' "%s": [\n%s\n ]' % (k, ',\n'.join('  ' + json.dumps(x) for x in v)) for k, v in out.items()) + '\n}\n')
print(len(pictures), 'pictures')
