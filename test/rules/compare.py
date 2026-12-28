#!/usr/bin/env python3
"""Compares the rules with the original, pass by pass.

usage: compare.py [PASSES [SEED]]

Each room is one case, with keys that a formula makes from the seed. The rules
run on this computer, and the original in MAME's 128K Spectrum. PINESY is the
emulator, BATMAN_ROMS the folder of its ROM sets.
"""
import os
import random
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'map'))
from orig import MEM  # noqa: E402


def variable(name, what):
    """A path that only the user knows."""
    value = os.environ.get(name)
    if not value:
        sys.exit(f'{name} is not set: {what}')
    return value


OUT = os.environ.get('BATMAN_OUT', os.path.join(ROOT, 'build', 'test'))
JOBS = 4


def cases(passes, seed):
    r, at, rooms = random.Random(seed), 0x5BD0, []
    while MEM[at]:
        shape = 0x6A4D + 4 * ((MEM[at + 2] << 8 | MEM[at + 3]) >> 9 & 7)
        rooms.append((MEM[at + 1] << 8 | MEM[at + 2] & 0xF0, MEM[shape:shape + 4]))
        at += MEM[at] + 1
    lines = []
    for room, (min_u, min_v, max_u, max_v) in rooms:
        u, v = r.randrange(min_u + 3, max_u - 2), r.randrange(min_v + 3, max_v - 2)
        z, powers = r.choice([0xC0, 0xB4, 0xA8, 0x90]), r.choice([15, 15, 15, 7, 13, 12, 5, 0])
        lines.append(f'{room:04x} {u:02x} {v:02x} {z:02x} {powers:02x} {r.randrange(1 << 30)} {passes}')
    return lines


def host(out):
    """Builds the rules for this computer. Returns the program and the original's memory."""
    os.makedirs(out, exist_ok=True)
    image, program = os.path.join(out, 'image.bin'), os.path.join(out, 'host')
    with open(image, 'wb') as f:
        f.write(MEM)
    src = os.path.join(ROOT, 'src', 'rules')
    subprocess.run(['cc', '-DHOST', '-Wall', '-Wextra', '-O1', '-g', '-fsanitize=address,undefined', '-I' + os.path.join(ROOT, 'src'),
                    '-I' + src, '-o', program, *sorted(os.path.join(src, n) for n in os.listdir(src) if n.endswith('.c') and n != 'bank.c'),
                    os.path.join(ROOT, 'src', 'game', 'state.c'),
                    os.path.join(ROOT, 'test', 'rules', 'host.c')], check=True)
    return program, image


def original(base, env, script=os.path.join(ROOT, 'test', 'rules', 'original.lua')):
    """Starts the original in MAME, with base.d as its folder."""
    pinesy = variable('PINESY', 'the emulator, MAME with its options after --')
    roms = variable('BATMAN_ROMS', "the folder of MAME's ROM sets, with spec128")
    os.makedirs(base + '.d', exist_ok=True)
    return subprocess.Popen(
        ['timeout', '-k', '5', '120', pinesy, '--', 'spec128', '-rompath', roms, '-video', 'none', '-sound', 'none', '-nothrottle',
         '-skip_gameinfo', '-noplugins', '-autoboot_script', script, '-autoboot_delay', '0',
         '-seconds_to_run', '6000', '-cfg_directory', base + '.d', '-nvram_directory', base + '.d', '-snapshot_directory', base + '.d'],
        env=dict(os.environ, SDL_VIDEODRIVER='dummy', **env), stdout=open(base + '.out', 'w'), stderr=subprocess.STDOUT)


def main():
    passes = int(sys.argv[1]) if len(sys.argv) > 1 else 60
    lines = cases(passes, int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    host_, image = host(OUT)
    runs = []
    for job in range(JOBS):
        base = os.path.join(OUT, f'job{job}')
        with open(base + '.cases', 'w') as f:
            f.write('\n'.join(lines[job::JOBS]) + '\n')
        env = {'BATMAN_IMAGE': image, 'BATMAN_CASES': base + '.cases', 'BATMAN_LOG': base + '.orig'}
        runs.append((job, base, original(base, env)))
    bad = good = 0
    for job, base, p in runs:
        p.wait()
        ours = subprocess.run([host_, image, base + '.cases'], capture_output=True, text=True, timeout=60)
        if ours.stderr:
            print(ours.stderr[:2000])
        with open(base + '.orig') as f:
            theirs = f.read().split('case ')[1:]
        for text, theirs1, line in zip(ours.stdout.split('case ')[1:], theirs, lines[job::JOBS]):
            a, b = text.split('\n')[1:-1], theirs1.split('\n')[1:-1]
            if a[-1] == 'no room':
                a, b = a[:-1], b[:len(a) - 1]
            first = next((n for n in range(max(len(a), len(b))) if n >= len(a) or n >= len(b) or a[n] != b[n]), None)
            if first is None:
                good += 1
                continue
            bad += 1
            if bad <= 6:
                print('DIFFERENT', line, 'at pass', first)
                x, y = (a[first] if first < len(a) else 'none').split(' '), (b[first] if first < len(b) else 'none').split(' ')
                print('   ours ', [i for i in x if i not in y][:12], '\n   orig ', [i for i in y if i not in x][:12])
        if len(theirs) != len(lines[job::JOBS]):
            print('job', job, 'has', len(theirs), 'of', len(lines[job::JOBS]), 'cases')
            bad += 1
    print(good, 'cases are equal,', bad, 'are not')
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
