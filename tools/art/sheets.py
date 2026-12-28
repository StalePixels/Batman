#!/usr/bin/env python3
"""Sheets to look at, in build/art/: the original beside the painted picture.

    python3 tools/art/sheets.py [GROUP ...]     thing, door, wall, floor, loading
    python3 tools/art/sheets.py rooms [NUMBER ...]        whole rooms, or all of them
    python3 tools/art/sheets.py GROUP FIRST LAST SCENE    some pictures, larger
"""
import glob
import json
import os
import subprocess
import sys
import tempfile

import numpy as np
from PIL import Image, ImageDraw

from original import ROOT, get, screen_rows, MEM
from palette import CLEAR, scene

SCALE = 4


def table(n):
    return np.array([[round(v * 255 / 7) for v in c] for c in scene(n)], np.uint8)


def load(name):
    return np.array(Image.open(os.path.join(ROOT, 'art', name + '.png')))


def names(group):
    with open(os.path.join(ROOT, 'gfx', 'pictures.json')) as f:
        return [p['id'] for p in json.load(f)['pictures'] if p['id'].startswith(group + '/')]


def behind(h, w, n):
    """The floor of a scene, as wide as a picture and a margin."""
    tile = load('floor/f%d' % (n % 7))[:16]
    return table(n)[np.tile(tile, (h // 16 + 2, w // 16 + 2))[:h, :w]]


def colour(picture, n, back):
    out = back.copy()
    put = picture != CLEAR
    out[put] = table(n)[picture[put]]
    return out


def pair(name, n):
    lit, solid = get('thing/p17' if name == 'thing/blink' else name)
    old = np.zeros(lit.shape + (3,), np.uint8)
    old[~solid] = (60, 60, 150)
    old[lit] = 255
    new = load(name)
    back = np.zeros(old.shape, np.uint8) if name.split('/')[0] in ('wall', 'floor') else behind(*lit.shape, n)
    return np.concatenate([old, np.zeros((lit.shape[0], 2, 3), np.uint8), colour(new, n, back)], axis=1)


def sheet(ids, path, scale=SCALE, per=8, n=None):
    pairs = [(i, pair(i, k % 8 if n is None else n)) for k, i in enumerate(ids)]
    w = max(p.shape[1] for _, p in pairs) * scale + 8
    h = max(p.shape[0] for _, p in pairs) * scale + 16
    im = Image.new('RGB', (w * per, h * ((len(pairs) + per - 1) // per)), (40, 40, 40))
    draw = ImageDraw.Draw(im)
    for k, (i, p) in enumerate(pairs):
        x, y = k % per * w, k // per * h
        draw.text((x, y), i, fill=(255, 255, 255))
        im.paste(Image.fromarray(p).resize((p.shape[1] * scale, p.shape[0] * scale), 0), (x, y + 12))
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im.save(path)
    print(path)


def out(name):
    return os.path.join(ROOT, 'build', 'art', name + '.png')


def scenes(ids, path, scale=3):
    """The same pictures on the floor of each of the eight scenes."""
    rows = []
    for n in range(8):
        cells = []
        for i in ids:
            p = load(i)
            h = 58
            full = np.full((h, p.shape[1] + 4), CLEAR, np.uint8)
            full[h - p.shape[0] - 1:h - 1, 2:-2] = p
            cells.append(colour(full, n, behind(h, full.shape[1], n) if not i.startswith('wall') else np.zeros(full.shape + (3,), np.uint8)))
        rows.append(np.concatenate(cells, axis=1))
    a = np.concatenate(rows)
    Image.fromarray(a).resize((a.shape[1] * scale, a.shape[0] * scale), 0).save(path)
    print(path)


def loading():
    old = np.array(screen_rows(MEM[0x4000:0x5B00]), np.uint8)
    im = Image.open(os.path.join(ROOT, 'art', 'loading', 'screen.png')).convert('RGB')
    a = np.concatenate([old, np.array(im)], axis=1)
    Image.fromarray(a).resize((a.shape[1] * SCALE, a.shape[0] * SCALE), 0).save(out('loading'))
    print(out('loading'))


def rooms(numbers, name, per=4, scale=2):
    """Whole rooms, as the game puts them together. It needs a C compiler and
    src/disk/pics.h, which make writes."""
    if not numbers:
        at = 0x5BD0
        while MEM[at]:
            numbers.append('%02x%02x' % (MEM[at + 1], MEM[at + 2] & 0xF0))
            at += MEM[at] + 1
    ids = [i for g in ('thing', 'door', 'wall', 'floor') for i in names(g)]
    art = [load(i) for i in ids]
    src = os.path.join(ROOT, 'src')
    with tempfile.TemporaryDirectory() as tmp:
        image, program = os.path.join(tmp, 'image'), os.path.join(tmp, 'rooms')
        with open(image, 'wb') as f:
            f.write(MEM)
        rules = [n for n in sorted(glob.glob(os.path.join(src, 'rules', '*.c'))) if not n.endswith('bank.c')]
        subprocess.run(['cc', '-DHOST', '-DMONO', '-O1', '-I' + src, '-I' + os.path.join(src, 'rules'), '-o', program, *rules,
                        os.path.join(src, 'game', 'state.c'), os.path.join(src, 'paint', 'paint.c'),
                        os.path.join(ROOT, 'tools', 'art', 'rooms.c')], check=True)
        lines = subprocess.run([program, image, *numbers], check=True, capture_output=True, text=True, timeout=60).stdout.split('\n')
    done = []
    for line in lines:
        words = line.split()
        if words and words[0] == 'room':
            done.append((words[1], int(words[2]), np.zeros((192, 256), np.uint8)))
        elif words:
            blit(done[-1][2], art[int(words[0])], *map(int, words[1:]))
    im = Image.new('RGB', (per * (256 * scale + 8), (len(done) + per - 1) // per * (192 * scale + 16)), (40, 40, 40))
    draw = ImageDraw.Draw(im)
    for k, (number, n, a) in enumerate(done):
        x, y = k % per * (256 * scale + 8), k // per * (192 * scale + 16)
        draw.text((x, y), '%s scene%d' % (number, n), fill=(255, 255, 255))
        im.paste(Image.fromarray(table(n)[a]).resize((256 * scale, 192 * scale), 0), (x, y + 12))
    im.save(out(name))
    print(out(name))


def blit(screen, picture, x, y, top, rows, mirror, cut, slope):
    part = picture[top:top + rows].copy()
    for row in range(len(part)):
        if top + row >= cut:
            part[row, max(0, 8 - 2 * (top + row - cut + 1)):8] = CLEAR
    if slope:
        for row in range(8):
            clear = slice(0, 14 - 2 * row) if slope == 1 else slice(2 + 2 * row, 16)
            part[row, clear] = CLEAR
    if mirror:
        part = part[:, ::-1]
    for row, line in enumerate(part):
        for column, i in enumerate(line):
            if i != CLEAR and 0 <= y + row < 192 and 0 <= x + column < 256:
                screen[y + row, x + column] = i


def main(args):
    if args[:1] == ['rooms']:
        return rooms(args[1:], 'rooms' if args[1:] else 'rooms_all', *((4, 2) if args[1:] else (12, 1)))
    if len(args) == 4:
        ids = names(args[0])
        first, last = (next(k for k, i in enumerate(ids) if i.endswith('/' + a)) for a in args[1:3])
        return sheet(ids[first:last + 1], out('part'), 6, 5, int(args[3]))
    for group in args or ['thing', 'door', 'wall', 'floor', 'scenes', 'loading']:
        if group == 'loading':
            loading()
        elif group == 'scenes':
            scenes(['thing/' + p for p in 'p10 p13 p18 p1e p20 p24 p28 p2b p35 p3c p40 p46 p52 p56 p5a'.split()], out('scenes_things'))
            scenes(['wall/w%02d' % w for w in range(24)], out('scenes_walls'), 2)
            scenes(['door/p%02x' % d for d in range(14)], out('scenes_doors'), 2)
        else:
            sheet(names(group), out('sheet_' + group), per=8 if group != 'wall' else 12)


if __name__ == '__main__':
    main(sys.argv[1:])
