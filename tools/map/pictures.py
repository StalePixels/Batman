#!/usr/bin/env python3
"""Writes gfx/pictures.json from map.json. Change the tables here, not there.

The region is one piece of the file, from the loading screen on, so 0x4000 to
0x7FFF is at the original's own addresses in its pages. From 0xA838 up the
game runs 0x374 higher than the loader puts things: `address` is the loader's.
"""
import json
import os
import sys

from orig import GAME, ROOT, SCREEN

HERE = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(HERE, 'map.json')) as f:
    ITEMS = {i['id']: i for i in json.load(f)}
FIRST, OFFSET, LENGTH = 0x4000, SCREEN[0], SCREEN[1] + GAME[1]
pictures = []


def add(name, sets, id_=None):
    i = ITEMS[name]
    if len(i['pieces']) != 1:
        sys.exit(name + ': it is not in one piece')
    p = {'id': id_ or name, 'region': 'game', 'address': '0x%04X' % (FIRST + i['pieces'][0]['offset'] - OFFSET),
         'kind': i['kind'], 'width_bytes': i['width_bytes'], 'height': i['height']}
    if 'count' in i:
        p['count'] = i['count']
    pictures.append(dict(p, sets=sets))


# Each group of pictures has the first part of its id. Doors belong to the
# scene, everything else that stands on the floor to `common`.
for n in list(range(0x10, 0x2D)) + list(range(0x30, 0x4F)) + list(range(0x50, 0x60)):
    add('thing/p%02x' % n, ['common'])
add('thing/p17', ['common'], 'thing/blink')
for n in range(14):
    add('door/p%02x' % n, ['common', 'scene0'])
for n in range(24):
    add('wall/w%02d' % n, ['scene0'])
for name in ('post_top', 'post_mid', 'post_low'):
    add('wall/' + name, ['scene0'])
for n in range(8):
    add('floor/f%d' % n, ['scene0'])
for name in ('left', 'right', 'corner'):
    add('floor/edge_' + name, ['scene0'])
add('font/chars', ['common'])

table = {
    'regions': [{'name': 'game', 'page': 48, 'first': '0x%04X' % FIRST, 'pieces': [{'file': 1, 'offset': OFFSET, 'length': LENGTH}]}],
    'groups': [{'name': 'all', 'region': 'game', 'page': 54, 'pages': 15, 'pictures': ['thing', 'door', 'wall', 'floor', 'font']}],
    'sets': [{'name': 'common', 'first': 0, 'count': 160}, *({'name': 'scene%d' % n, 'first': 160, 'count': 80} for n in range(8))],
    'pictures': pictures,
    'data': [{'id': 'low', 'region': 'game', 'address': '0x4000', 'length': 0x4000}],
}
with open(os.path.join(ROOT, 'gfx', 'pictures.json'), 'w') as f:
    f.write('{\n' + ',\n'.join(' "%s": [\n%s\n ]' % (k, ',\n'.join('  ' + json.dumps(i) for i in v)) for k, v in table.items()) + '\n}\n')
print(len(pictures), 'pictures')
