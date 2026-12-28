#!/usr/bin/env python3
"""Writes tools/map/map.json, the places of everything in the original.

Addresses are those of the running game. A block that its start moves has the
address after the move. Code is found by dis.py, by following it.
"""
import json
import os

import dis
from orig import MEM, MUSIC_SRC, ROOT, SRC, TZX

HERE = os.path.dirname(os.path.abspath(__file__))
items = []


def pieces(start, length, src=SRC):
    out = []
    for at in src[start:start + length]:
        if out and at == sum(out[-1][k] for k in ('offset', 'length')):
            out[-1]['length'] += 1
        else:
            out.append({'file': 1, 'offset': at, 'length': 1})
    return out


def item(name, kind, address, length, used_by, **more):
    items.append({'id': name, 'kind': kind, 'pieces': pieces(address, length), 'address': '0x%04X' % address,
                  **more, 'used_by': used_by})


def file_item(name, kind, offset, length, used_by):
    items.append({'id': name, 'kind': kind, 'pieces': [{'file': 1, 'offset': offset, 'length': length}], 'used_by': used_by})


# --- the tape ---------------------------------------------------------------
file_item('tape/start', 'tape', 0, 2163, 'the TZX header, the BASIC programs, and the tones and loader of Speedlock 1')
file_item('tape/end', 'tape', 49826, 2, 'the checksum of the long block and the end of its group')
item('loading/screen', 'screen', 0x4000, 6912, 'the loader', width_bytes=32, height=192)

# --- rooms --------------------------------------------------------------------
item('rooms/groups', 'groups', 0x5B00, 0xC3, 'the room builder')
item('rooms/unused', 'unused', 0x5BC3, 13, 'nothing: a piece of old code between the tables')
end = 0x5BD0
while MEM[end]:
    end += MEM[end] + 1
item('rooms/rooms', 'rooms', 0x5BD0, end + 1 - 0x5BD0, 'the room builder')
item('rooms/doors', 'table', 0x6A31, 8, 'flags of the two halves of a door for each side')
item('rooms/shapes', 'table', 0x6A4D, 32, 'min u, min v, max u, max v of each of 8 shapes')
item('rooms/types', 'table', 0x764C, 0xCC, 'picture, behaviour and flags of each type of thing')
item('rooms/walls', 'table', 0x7870, 16, 'the panels of each of 8 wall styles')
item('rooms/wall_order', 'table', 0x7880, 64, 'the order of the panels, 2 bits each, 8 bytes for a style')
item('rooms/items', 'table', 0x78C1, 41 * 7, 'the special things')
item('rooms/craft', 'table', 0x7A47, 28, 'the parts of the Batcraft in the first room')
item('rooms/item_counts', 'table', 0x7B8F, 12, 'what the special things add')
item('rooms/colours', 'table', 0x6738, 66, 'colours of the rooms and pages')

# --- animation -------------------------------------------------------------------
item('anim/pointers', 'table', 0x75A4, 42, 'animate')
item('anim/frames', 'table', 0x75CE, 0x7616 - 0x75CE, 'animate, through anim/pointers')
item('anim/acts', 'table', 0x7616, 54, 'the routine of each behaviour')
item('anim/hero', 'table', 0x8F3C, 26, 'frames of the hero')

# --- pictures ---------------------------------------------------------------------
for n in range(14):
    item('door/p%02x' % n, 'bitmap', 0xB2D0 + n * 336, 336, 'the plotter, code %d' % n, width_bytes=3, height=56, mask='after')
for n in range(0x10, 0x2D):
    item('thing/p%02x' % n, 'bitmap', 0xC530 + (n - 0x10) * 192, 192, 'the plotter', width_bytes=3, height=32, mask='after')
for n in range(0x30, 0x4F):
    item('thing/p%02x' % n, 'bitmap', 0xDAF0 + (n - 0x30) * 144, 144, 'the plotter', width_bytes=3, height=24, mask='after')
for n in range(0x50, 0x60):
    item('thing/p%02x' % n, 'bitmap', 0xEC60 + (n - 0x50) * 224, 224, 'the plotter', width_bytes=4, height=28, mask='after')
for n in range(24):
    item('wall/w%02d' % n, 'bitmap', 0xA850 + n * 112, 112, 'the wall plotter, through rooms/walls', width_bytes=2, height=56)
for n in range(8):
    item('floor/f%d' % n, 'bitmap', 0xFA60 + n * 48, 48, 'the floor plotter', width_bytes=2, height=24)
for n, name in enumerate(('left', 'right', 'corner')):
    item('floor/edge_' + name, 'bitmap', 0x8982 + n * 22, 22, 'the floor plotter: the front edge', width_bytes=2, height=11)
item('wall/post_top', 'bitmap', 0xFD48, 36, 'the wall plotter: under a raised door', width_bytes=2, height=18)
item('wall/post_mid', 'bitmap', 0xFD6C, 24, 'the wall plotter', width_bytes=2, height=12)
item('wall/post_low', 'bitmap', 0xFD84, 16, 'the wall plotter', width_bytes=2, height=8)
item('font/chars', 'font', 0xFBE0, 45 * 8, 'the text printer', width_bytes=1, height=8, count=45)

# --- text, menus -----------------------------------------------------------------
item('text/strings', 'strings', 0x7187, 0x74B9 - 0x7187, 'the text printer')
item('text/keys', 'table', 0x67ED, 45, 'the letter of each key')
item('text/keymap', 'table', 0x681A, 63, 'the keys of each control')
item('text/icons', 'table', 0x7E63, 21, 'places of the parts on their page')
item('text/powers', 'table', 0x7EA5, 12, 'places of the powers in the panel')

# --- sounds ------------------------------------------------------------------------
for name, start, length in (
        ('tunes', 0x0000, 0x12D), ('player', 0x12D, 0x1CA - 0x12D), ('tables', 0x1CA, 0x268 - 0x1CA), ('player2', 0x268, 0x394 - 0x268)):
    kind = 'tunes' if name == 'tunes' else 'table' if name == 'tables' else 'code'
    items.append({'id': 'sound/' + name, 'kind': kind, 'pieces': pieces(start, length, MUSIC_SRC),
                  'address': '0x%04X' % (0xC000 + start), 'used_by': 'the AY player, in RAM bank 1'})
item('sound/numbers', 'table', 0x8EE3, 20, 'the routine of each sound of the hero')

# --- larger blocks between the code -------------------------------------------------
item('code/joysticks', 'code', 0x688C, 44, 'the key reader: the Kempston and the Fuller joystick')
item('code/turns', 'code', 0x80F6, 148, 'the ways to turn, through pointers in the behaviours')
item('state/builder', 'variables', 0x6A06, 43, 'the room builder: offsets, the model of a thing, the open room')
item('state/saved', 'variables', 0x7BE1, 192, 'saved games, the place of a save stone, rooms that were visited')
item('state/hero', 'variables', 0x8F02, 58, 'the hero')
item('state/lists', 'variables', 0x9849, 78, 'the lists of things, and their first values')
item('code/ways', 'table', 0x9C11, 40, 'for each direction: a mask and its routines')
file_item('code/beeper', 'code', 19946, 301, 'the sound of a 48K Spectrum. A 128K start writes other code over the end of it')
item('state/beeper', 'sound48', 0x84F1, 0x8577 - 0x84F1, 'the tunes of a 48K Spectrum, which this game does not play')

# --- the rest: code, and the small variables between it ----------------------------
used = set()
for i in items:
    for p in i['pieces']:
        used.update(range(p['offset'], p['offset'] + p['length']))
code = dis.trace([dis.START] + dis.ENTRIES)[0]
is_code = set()
for pc, (n, _) in code.items():
    is_code.update(SRC[pc:pc + n])
at = 9075
while at < 49826:
    if at in used or at not in is_code:
        at += 1
        continue
    first = at
    while at in is_code and at not in used:
        at += 1
    a = SRC.index(first)
    items.append({'id': 'code/c%04x' % a, 'kind': 'code', 'pieces': [{'file': 1, 'offset': first, 'length': at - first}],
                  'address': '0x%04X' % a, 'used_by': 'the game'})
    used.update(range(first, at))
at = 9075
while at < 49826:
    if at in used:
        at += 1
        continue
    first = at
    while at < 49826 and at not in used:
        at += 1
    a = SRC.index(first) if first in SRC else 0x5B00 + first - 9075
    items.append({'id': 'state/s%04x' % a, 'kind': 'unknown' if at - first > 40 else 'variables',
                  'pieces': [{'file': 1, 'offset': first, 'length': at - first}], 'address': '0x%04X' % a,
                  'used_by': 'variables and small tables of the code beside it'})
items.sort(key=lambda i: i['pieces'][0]['offset'])
assert len(TZX) == 49828
with open(os.path.join(HERE, 'map.json'), 'w') as f:
    f.write('[\n' + ',\n'.join(' ' + json.dumps(i) for i in items) + '\n]\n')
for i in items:
    if i['kind'] == 'unknown':
        print(i['id'], i['pieces'])
print(len(items), 'items')
