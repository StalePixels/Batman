#!/usr/bin/env python3
"""Paints every picture, then writes the palettes and the masks.

    python3 tools/art/make.py            all of it
    python3 tools/art/make.py --paint    the pictures only
"""
import os
import subprocess
import sys

sys.dont_write_bytecode = True
import canvas  # noqa: E402
import figures  # noqa: E402
import loading  # noqa: E402
import objects  # noqa: E402
import palette  # noqa: E402
import scenery  # noqa: E402
from original import ROOT  # noqa: E402

GROUPS = [figures, objects, scenery]


def paint():
    for group in GROUPS:
        for name, how in group.PICTURES.items():
            c = canvas.Canvas('thing/p17' if name == 'thing/blink' else name)
            how(c)
            left = c.solid & ~c.done
            if left.any():
                print(name, 'has pixels without paint:', int(left.sum()))
            canvas.save(name, c.out)
    canvas.save('loading/screen', loading.paint(), palette.loading())


if __name__ == '__main__':
    palette.write_all()
    paint()
    if '--paint' not in sys.argv:
        tool = os.path.join(ROOT, 'tools', 'masks.py')
        sys.exit(subprocess.call([sys.executable, tool, 'make']) or subprocess.call([sys.executable, tool, 'check']))
