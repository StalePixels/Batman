#!/usr/bin/env python3
"""Compares what each sound writes to the AY with the original.

usage: sounds.py

The original runs in MAME's 128K Spectrum. The values of each register that is
written are compared in their order, and the frames between them.
PINESY and BATMAN_ROMS as in test/rules/compare.py.
"""
import os
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(os.path.dirname(HERE), 'rules'))
import compare  # noqa: E402
from orig import MEM, MUSIC  # noqa: E402

OUT = os.path.join(compare.OUT, 'sound')


def sounds(text):
    out, now = {}, None
    for x in text.split('\n'):
        if x.startswith('sound'):
            now = out.setdefault(x, [])
        elif x.startswith('quiet'):
            now = None
        elif x and now is not None:
            now.append(tuple(int(i) for i in x.split()))
    return out


def main():
    stubs = os.path.join(OUT, 'stubs')
    os.makedirs(stubs, exist_ok=True)
    with open(os.path.join(stubs, 'z80.h'), 'w') as f:
        f.write('void z80_outp(unsigned port, unsigned char v);\n')
    with open(os.path.join(stubs, 'intrinsic.h'), 'w') as f:
        f.write('#define intrinsic_di()\n#define intrinsic_ei()\n')
    image, music, host, log = (os.path.join(OUT, n) for n in ('image.bin', 'music.bin', 'host', 'original.log'))
    for path, data in ((image, MEM), (music, MUSIC)):
        with open(path, 'wb') as f:
            f.write(data)
    src = os.path.join(compare.ROOT, 'src')
    subprocess.run(['cc', '-DHOST', '-O1', '-fsanitize=address,undefined', '-I' + stubs, '-I' + src, '-o', host, os.path.join(src, 'game', 'sound.c'),
                    os.path.join(src, 'game', 'state.c'), os.path.join(HERE, 'host.c')], check=True)
    ours = sounds(subprocess.run([host, music], capture_output=True, text=True, timeout=60).stdout)
    compare.original(os.path.join(OUT, 'run'), {'BATMAN_IMAGE': image, 'BATMAN_MUSIC': music, 'BATMAN_LOG': log},
                     os.path.join(HERE, 'original.lua')).wait()
    with open(log) as f:
        theirs = sounds(f.read())
    bad = 0
    for name in theirs:
        a, b = ours.get(name, []), theirs[name]
        # The first write is in frame 0 or 1, by the place of the interrupt.
        a0, b0 = a[0][0] if a else 0, b[0][0] if b else 0
        a = [(f - a0, r, v) for f, r, v in a if f - a0 < 400]
        b = [(f - b0, r, v) for f, r, v in b if f - b0 < 400]
        if a != b:
            bad += 1
            first = next((n for n, (x, y) in enumerate(zip(a, b)) if x != y), min(len(a), len(b)))
            print(name, 'differs at write', first, 'of', len(a), len(b), a[first:first + 3], b[first:first + 3])
    print(len(theirs) - bad, 'sounds are equal,', bad, 'are not')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
