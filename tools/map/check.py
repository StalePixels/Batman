#!/usr/bin/env python3
"""Checks map.json against the original, and decodes everything that it names.

Pictures go to build/map/. It stops when an item is outside the file, when two
items have the same byte, when a room, a group, an animation or a tune leads to
something that is not there, or when the tables of gfx/pictures.json disagree
with the map. Then it lists the bytes that are in no item.
"""
import json
import os
import sys

from orig import MEM, MUSIC, OUT, ROOT, TZX, png

HERE = os.path.dirname(os.path.abspath(__file__))
with open(os.path.join(HERE, 'map.json')) as f:
    ITEMS = json.load(f)
BY_ID = {i['id']: i for i in ITEMS}


def fail(*text):
    sys.exit('check.py: ' + ' '.join(str(t) for t in text))


def data(item):
    return b''.join(TZX[p['offset']:p['offset'] + p['length']] for p in item['pieces'])


def table(name):
    return data(BY_ID[name])


def bytes_all():
    owner = {}
    for i in ITEMS:
        for p in i['pieces']:
            if p['offset'] < 0 or p['offset'] + p['length'] > len(TZX):
                fail(i['id'], 'is outside the file')
            for at in range(p['offset'], p['offset'] + p['length']):
                if at in owner:
                    fail(i['id'], 'and', owner[at], 'have the byte at', at)
                owner[at] = i['id']
    free = [n for n in range(len(TZX)) if n not in owner]
    return free


class Bits:
    def __init__(self, d):
        self.d, self.at = d, 0

    def __call__(self, n):
        v = 0
        for _ in range(n):
            if self.at >= 8 * len(self.d):
                fail('a room or a group goes on after its end')
            v = v << 1 | self.d[self.at >> 3] >> (7 - (self.at & 7)) & 1
            self.at += 1
        return v


def entries(name, head):
    d, at, out = table(name), 0, []
    while at < len(d) and d[at]:
        out.append(d[at + 1:at + 1 + d[at]])
        if at + 1 + d[at] > len(d):
            fail(name, 'goes on after its end')
        at += 1 + d[at]
    if at < len(d) - 1:
        fail(name, 'has', len(d) - 1 - at, 'bytes after its last entry')
    return out


def things(bits, groups, types, used):
    while (kind := bits(8)) != 0xFF:
        if kind >= 0xC0:
            if kind not in groups:
                fail('group %02x is not there' % kind)
            used.add(kind)
            bits(9)
            continue
        if kind >= types:
            fail('type %02x is not there' % kind)
        how = bits(2)
        if how & 2:
            bits(1)
        else:
            how = 1
        while True:
            if not how & 2:
                bits(1)
            place = bits(3), bits(3), bits(3)
            if not how & 1 or place == (7, 7, 0):
                break


def rooms():
    groups = {e[0]: e[1:] for e in entries('rooms/groups', 1)}
    types, used, names = len(table('rooms/types')) // 3, set(), set()
    for e in entries('rooms/rooms', 2):
        names.add(e[0] << 8 | e[1] & 0xF0)
        bits = Bits(e[1:])
        bits(4 + 3 + 3 + 3 + 3)
        for _ in range(4):
            bits(3)
        bits(3)
        things(bits, groups, types, used)
        if bits.at + 7 < 8 * (len(e) - 1) - 8:
            fail('room', e[:2].hex(), 'has bytes after its end')
    for g in groups.values():
        things(Bits(g), groups, types, used)
    items = table('rooms/items')
    for n in range(0, len(items), 7):
        if (items[n + 1] << 8 | items[n]) not in names:
            fail('the item', n // 7, 'is in no room')
    return len(names), len(groups), len(groups) - len(used), len(items) // 7


def animations():
    p, base = table('anim/pointers'), int(BY_ID['anim/frames']['address'], 16)
    d = table('anim/frames')
    for n in range(0, len(p), 2):
        at = (p[n] | p[n + 1] << 8) - base
        if not 0 <= at < len(d) or 0 not in d[at:at + 9]:
            fail('animation', n // 2 + 1, 'has no end')
        for v in d[at:d.index(0, at)]:
            if not picture_of(v & 0x7F):
                fail('animation', n // 2 + 1, 'has no picture %02x' % v)
    return len(p) // 2


def picture_of(code):
    return ('door/p%02x' if code < 0x10 else 'thing/p%02x') % code in BY_ID


def tunes():
    """Each tune starts after three bytes about it, with a 0."""
    starts = [0xC009, 0xC013, 0xC01D, 0xC029, 0xC033, 0xC03A, 0xC041, 0xC048, 0xC04F, 0xC056, 0xC05D, 0xC06A, 0xC077,
              0xC084, 0xC091, 0xC09E, 0xC0AB, 0xC0DE, 0xC0FD]
    for a in starts:
        at = a - 0xC000
        if MUSIC[at]:
            fail('the tune at %04x does not start with 0' % a)
        end = MUSIC.index(0xFF, at)
        if end >= 0x12D:
            fail('the tune at %04x has no end' % a)
        for v in MUSIC[at + 1:end]:
            if v >> 3 and (v >> 3) + MUSIC[at - 3] >= 64:
                fail('a note of the tune at %04x has no period' % a)
    return len(starts)


def pictures():
    n = 0
    for i in ITEMS:
        if i['kind'] not in ('bitmap', 'font', 'screen'):
            continue
        d, w, h = data(i), i['width_bytes'], i['height'] * i.get('count', 1)
        size = w * h
        if len(d) != size * (2 if i.get('mask') else 1) and i['kind'] != 'screen':
            fail(i['id'], 'has', len(d), 'bytes and not', size)
        rows = []
        for y in range(h):
            row = []
            for x in range(8 * w):
                at = (y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2 if i['kind'] == 'screen' else y * w
                on = d[at + x // 8] >> (7 - x % 8) & 1
                clear = i.get('mask') and d[size + at + x // 8] >> (7 - x % 8) & 1
                row.append((255, 255, 255) if on else (90, 90, 200) if clear else (0, 0, 0))
            rows.append(row)
        png(os.path.join(OUT, i['id'] + '.png'), rows, 2)
        n += 1
    return n


def tables():
    """gfx/pictures.json must have the same bytes as the map."""
    with open(os.path.join(ROOT, 'gfx', 'pictures.json')) as f:
        t = json.load(f)
    r = t['regions'][0]
    first, piece = int(r['first'], 16), r['pieces'][0]
    for p in t['pictures']:
        i = BY_ID['thing/p17' if p['id'] == 'thing/blink' else p['id']]
        if piece['offset'] + int(p['address'], 16) - first != i['pieces'][0]['offset']:
            fail(p['id'], 'is at another place in gfx/pictures.json')


def main():
    free = bytes_all()
    print('rooms %d, groups %d (%d without use), special items %d' % rooms())
    print(animations(), 'animations,', tunes(), 'tunes,', pictures(), 'pictures')
    tables()
    strings = table('text/strings')
    if strings[-1] != 0xFF or strings[0] != 0xFF:
        fail('the strings do not start and end with FF')
    print(strings.count(0xFF) - 1, 'strings')
    print('bytes in no item:', free or 'none')
    unknown = [i['id'] for i in ITEMS if i['kind'] == 'unknown']
    print('unknown:', ', '.join(unknown) or 'none')


if __name__ == '__main__':
    main()
