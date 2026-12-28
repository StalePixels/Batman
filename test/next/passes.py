#!/usr/bin/env python3
"""Runs the rules on the Next in all rooms, beside the same rules here.

usage: passes.py [PASSES [SEED [BUILD]]]

BUILD is release or debug. Each room is a case of test/rules/compare.py. The
last lines say how many frames there are from one pass to the next.
Environment: PINESY_HARNESS and PINESY_HARNESS_IMAGES. BATMAN_HZ=60: at 60 Hz,
where a pass is 4.8 frames.
"""
import collections
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(ROOT, 'test', 'rules'))
import compare  # noqa: E402
from orig import MEM  # noqa: E402

OUT = os.path.join(compare.OUT, os.environ.get('BATMAN_RUN', 'next'))
JOBS = 4


def start(name, probe, env, seconds, build, more=''):
    """One run of the game from the SD card. Returns the process."""
    harness = compare.variable('PINESY_HARNESS', 'the folder of pinesy-harness')
    images = compare.variable('PINESY_HARNESS_IMAGES', 'a folder for copies of the SD card')
    os.makedirs(OUT, exist_ok=True)
    tape = os.path.join(OUT, 'tape.tzx')
    if not os.path.exists(tape):
        shutil.copy(os.path.join(ROOT, 'original', 'Batman (The Hit Squad).tzx'), tape)
    path = os.path.join(OUT, name + '.scn')
    hz = 'autostart OUT 9275,5: OUT 9531,5\n' if os.environ.get('BATMAN_HZ') == '60' else ''
    with open(path, 'w') as f:
        f.write(f'''put {ROOT}/build/{build}/Batman.nex /batman/Batman.nex
put {tape} /batman/tape.tzx
{hz}autostart .cd "/batman"
autostart MOVE "tape.tzx" TO "Batman (The Hit Squad).tzx"
autostart .nexload Batman.nex
no-network
mame -nothrottle
seconds {seconds}
timeout 100
{more}''')
    e = dict(os.environ, PINESY_HARNESS_PROBE=os.path.join(HERE, probe), PINESY_HARNESS_RUNS=OUT, PINESY_HARNESS_IMAGES=images,
             BATMAN_MAP=os.path.join(ROOT, 'build', build, 'tmp', 'Batman.map'), **env)
    return subprocess.Popen([sys.executable, os.path.join(harness, 'run.py'), path], env=e, stdout=subprocess.DEVNULL, stderr=subprocess.STDOUT)


def folder(name):
    """What a run wrote. Deletes its copy of the SD card."""
    path = os.path.join(OUT, name, 'latest')
    image = os.path.join(path, 'sd.img')
    if os.path.islink(image) and os.path.exists(image):
        os.remove(os.path.realpath(image))
    return path


def main():
    passes = int(sys.argv[1]) if len(sys.argv) > 1 else 20
    lines = compare.cases(passes, int(sys.argv[2]) if len(sys.argv) > 2 else 1)
    build = sys.argv[3] if len(sys.argv) > 3 else 'release'
    os.makedirs(OUT, exist_ok=True)
    host, image = compare.host(OUT)
    runs = []
    for job in range(JOBS):
        name = f'job{job}'
        base = os.path.join(OUT, name)
        with open(base + '.cases', 'w') as f:
            f.write('\n'.join(lines[job::JOBS]) + '\n')
        runs.append((job, base, name, start(name, 'pass.lua', {'BATMAN_CASES': base + '.cases', 'BATMAN_LOG': base + '.log'}, 1500, build)))
    bad = good = short = 0
    times, rates, stack = collections.Counter(), [], []
    for job, base, name, p in runs:
        p.wait()
        folder(name)
        ours = subprocess.run([host, image, base + '.cases', 'chain'], capture_output=True, text=True, timeout=60).stdout.split('case ')[1:]
        with open(base + '.log') as f:
            text = f.read()
        theirs = text.split('case ')[1:]
        for a, b, line in zip(ours, theirs, lines[job::JOBS]):
            a, b = a.split('\n')[1:-1], b.split('\n')[1:-1]
            for x in [x for x in b if x.startswith('frames')]:
                times[int(x.split()[1])] += int(x.split()[2])
            stack += [int(x.split()[1]) for x in b if x.startswith('stack')]
            short += sum(int(x.split()[1]) for x in b if x.startswith('short'))
            for x in [x.split() for x in b if x.startswith('rate')]:
                if int(x[4]):
                    print('room', x[1], 'has', x[4], 'patterns with no place')
                rates.append((int(x[2]) / max(1, int(x[3])), x[1]))
            b = [x for x in b if not x.startswith(('frames', 'rate', 'short', 'stack'))]
            first = next((n for n in range(max(len(a), len(b))) if n >= len(a) or n >= len(b) or a[n] != b[n]), None)
            if first is None:
                good += 1
                continue
            bad += 1
            if bad <= 5:
                print('DIFFERENT', line, 'at pass', first, 'of', len(a), len(b))
                x, y = (a[first] if first < len(a) else 'none').split(' '), (b[first] if first < len(b) else 'none').split(' ')
                print('   here ', [i for i in x if i not in y][:10], '\n   next ', [i for i in y if i not in x][:10])
        if len(theirs) != len(lines[job::JOBS]):
            print(name, 'has', len(theirs), 'of', len(lines[job::JOBS]), 'cases')
            bad += 1
    print(good, 'cases are equal,', bad, 'are not. Frames of a pass:', dict(sorted(times.items())))
    rates.sort()
    print('Patterns with no place: %d. Bytes of stack never used: %d' % (short, min(stack or [0])))
    print('New pictures for each frame of play: mean %.2f. The lowest:' % (sum(r for r, _ in rates) / max(1, len(rates))),
          ', '.join('%s %.2f' % (room, r) for r, room in rates[:8]))
    return bad != 0


if __name__ == '__main__':
    sys.exit(main())
