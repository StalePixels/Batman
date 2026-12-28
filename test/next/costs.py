#!/usr/bin/env python3
"""The time of each part of a pass in one room, in frames of 1/50 s.

usage: costs.py ROOM [PASSES [BUILD]]
"""
import os
import sys

import passes
from passes import HERE, OUT, compare


def main():
    room = sys.argv[1]
    count = int(sys.argv[2]) if len(sys.argv) > 2 else 60
    base = os.path.join(OUT, 'cost' + room)
    os.makedirs(OUT, exist_ok=True)
    line = next(x for x in compare.cases(count, 1) if x.startswith(room))
    with open(base + '.cases', 'w') as f:
        f.write(line + '\n')
    passes.start('cost' + room, 'costs.lua', {
        'BATMAN_CASES': base + '.cases', 'BATMAN_LOG': base + '.log', 'BATMAN_COSTS': base + '.costs',
        'BATMAN_PASS': os.path.join(HERE, 'pass.lua')}, 300, sys.argv[3] if len(sys.argv) > 3 else 'release').wait()
    passes.folder('cost' + room)
    with open(base + '.costs') as f:
        print(room, line)
        print(f.read())


if __name__ == '__main__':
    main()
