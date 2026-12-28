#!/usr/bin/env python3
"""Compares what the Next shows with rooms that are painted here.

usage: pictures.py [PASSES [SEED [BUILD]]]

After the last pass of each case, the screen of the emulator must be the room
with every thing painted from the back to the front: so sprites have the right
pattern, place, order and cuts. The panel and the rows under it are left out.
Pictures that differ go to build/test/next/pictures/: here, Next, difference.
"""
import glob
import os
import subprocess
import sys

from PIL import Image

import passes
from passes import OUT, ROOT, compare

JOBS = 4
WRONG = os.path.join(OUT, 'pictures')


def art():
    """The finished pictures in one file, in the order of their numbers."""
    import json
    path = os.path.join(OUT, 'art.bin')
    with open(os.path.join(ROOT, 'gfx', 'pictures.json')) as f:
        ids = [p['id'] for p in json.load(f)['pictures']]
    with open(path, 'wb') as f:
        for i in ids:
            im = Image.open(os.path.join(ROOT, 'art', i + '.png'))
            f.write(bytes([im.width, im.height & 255, im.height >> 8]) + im.tobytes())
    return path


def palettes():
    """RGB levels 0 to 7 of each index, for each room colour."""
    def read(name):
        with open(os.path.join(ROOT, 'gfx', 'palettes', name + '.nxp'), 'rb') as f:
            d = f.read()
        return [(d[n] >> 5, d[n] >> 2 & 7, (d[n] & 3) << 1 | d[n + 1] & 1) for n in range(0, len(d), 2)]
    common = read('common')[:160]
    return [common + read('scene%d' % n)[-80:] if len(read('scene%d' % n)) == 80 else common + read('scene%d' % n)[160:240] for n in range(8)]


def main():
    count = int(sys.argv[1]) if len(sys.argv) > 1 else 10
    lines = compare.cases(count, int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    build = sys.argv[3] if len(sys.argv) > 3 else 'release'
    os.makedirs(WRONG, exist_ok=True)
    for old in glob.glob(os.path.join(WRONG, '*.png')):
        os.remove(old)
    _, image = compare.host(OUT)
    src = os.path.join(ROOT, 'src')
    program = os.path.join(OUT, 'painter')
    subprocess.run(['cc', '-DHOST', '-O1', '-I' + src, '-I' + os.path.join(src, 'rules'), '-o', program,
                    *[n for n in sorted(glob.glob(os.path.join(src, 'rules', '*.c'))) if not n.endswith('bank.c')], os.path.join(src, 'game', 'state.c'),
                    os.path.join(src, 'paint', 'paint.c'), os.path.join(ROOT, 'test', 'next', 'pictures.c')], check=True)
    pics, colours, runs = art(), palettes(), []
    for job in range(JOBS):
        name = f'shot{job}'
        base = os.path.join(OUT, name)
        with open(base + '.cases', 'w') as f:
            f.write('\n'.join(lines[job::JOBS]) + '\n')
        runs.append((job, base, name, passes.start(name, 'pass.lua', {'BATMAN_CASES': base + '.cases', 'BATMAN_LOG': base + '.log',
                                                                      'BATMAN_SHOTS': '1'}, 1500, build)))
    good = bad = 0
    for job, base, name, p in runs:
        p.wait()
        path = passes.folder(name)
        ours = subprocess.run([program, image, pics, base + '.cases'], capture_output=True, timeout=60).stdout
        shots = sorted(glob.glob(os.path.join(path, 'snap', '**', '*.png'), recursive=True))[:len(lines[job::JOBS])]
        if len(shots) != len(lines[job::JOBS]):
            print(name, 'has', len(shots), 'pictures')
            bad += 1
        for n, (line, shot) in enumerate(zip(lines[job::JOBS], shots)):
            data = ours[n * 49154:(n + 1) * 49154]
            if data[1]:
                continue        # the colours change, or the hero shows after the next pass
            table = [tuple(v * 255 // 7 for v in c) for c in colours[data[0]]]
            im = Image.open(shot).convert('RGB')
            x0, y0 = 96, 48     # the first pixel of Layer 2 in MAME's 720 x 288
            im = im.crop((x0, y0, x0 + 512, y0 + 192)).resize((256, 192), Image.NEAREST)
            want = Image.new('RGB', (256, 192))
            want.putdata([table[v] if v < 240 else (255, 0, 255) for v in data[2:]])
            wrong = Image.new('L', (256, 192))
            a, b = want.load(), im.load()
            total = 0
            for y in range(192):
                for x in range(256):
                    if y >= 168 and x < 136 or y >= 136 and (x < 24 or x >= 160):
                        continue
                    if any(abs(i - j) > 3 for i, j in zip(a[x, y], b[x, y])):
                        wrong.putpixel((x, y), 255)
                        total += 1
            if total:
                bad += 1
                if bad < 12:
                    print(line, total, 'pixels differ')
                both = Image.new('RGB', (768, 192))
                both.paste(want, (0, 0))
                both.paste(im, (256, 0))
                both.paste(wrong.convert('RGB'), (512, 0))
                both.resize((2304, 576), Image.NEAREST).save(os.path.join(WRONG, line[:4] + '.png'))
            else:
                good += 1
    print(good, 'pictures are equal,', bad, 'are not')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
