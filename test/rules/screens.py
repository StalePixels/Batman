#!/usr/bin/env python3
"""Compares the drawing of every room with the original's screen.

usage: screens.py

PINESY and BATMAN_ROMS as in compare.py. The pictures that differ go to
build/test/screens/: ours in red, the original's in green, both in white.
"""
import os
import subprocess
import sys

import compare
from orig import MEM, png

OUT = os.path.join(compare.OUT, 'screens')
JOBS = 4


def main():
    os.makedirs(OUT, exist_ok=True)
    root = compare.ROOT
    lines = compare.cases(0, 1)
    image, host = os.path.join(OUT, 'image.bin'), os.path.join(OUT, 'paint')
    with open(image, 'wb') as f:
        f.write(MEM)
    src = os.path.join(root, 'src')
    files = [os.path.join(src, 'rules', n) for n in sorted(os.listdir(os.path.join(src, 'rules'))) if n.endswith('.c') and n != 'bank.c']
    subprocess.run(['cc', '-DHOST', '-DMONO', '-Wall', '-Wextra', '-O1', '-fsanitize=address,undefined', '-I' + src, '-I' + os.path.join(src, 'rules'),
                    '-o', host, *files, os.path.join(src, 'game', 'state.c'), os.path.join(src, 'paint', 'paint.c'), os.path.join(root, 'test', 'rules', 'paint.c')], check=True)
    runs = []
    for job in range(JOBS):
        base = os.path.join(OUT, f'job{job}')
        with open(base + '.cases', 'w') as f:
            f.write('\n'.join(lines[job::JOBS]) + '\n')
        env = {'BATMAN_IMAGE': image, 'BATMAN_CASES': base + '.cases', 'BATMAN_LOG': base + '.orig', 'BATMAN_SCREENS': base + '.shots'}
        runs.append((job, base, compare.original(base, env)))
    bad = good = 0
    for job, base, p in runs:
        p.wait()
        ours = subprocess.run([host, image, base + '.cases'], capture_output=True, timeout=60)
        if ours.stderr:
            print(ours.stderr.decode()[:2000])
        with open(base + '.shots', 'rb') as f:
            theirs = f.read()
        for n, line in enumerate(lines[job::JOBS]):
            a, b, rows, wrong = ours.stdout[n * 6144:(n + 1) * 6144], theirs[n * 6144:(n + 1) * 6144], [], 0
            for y in range(192):
                row, at = [], (y & 192) << 5 | (y & 7) << 8 | (y & 56) << 2
                for x in range(256):
                    i, j = a[y * 32 + x // 8] >> (7 - x % 8) & 1, b[at + x // 8] >> (7 - x % 8) & 1
                    wrong += i != j
                    row.append((255 * i, 255 * j, 255 * (i & j)))
                rows.append(row)
            if wrong:
                bad += 1
                print(line, wrong, 'pixels differ')
                png(os.path.join(OUT, line[:4] + '.png'), rows, 2)
            else:
                good += 1
    print(good, 'rooms are equal,', bad, 'are not')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
