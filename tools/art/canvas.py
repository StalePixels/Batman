"""The tools for painting: areas, steps of light, and the paint.

An area is an array of True and False, as large as the picture. A field is an
array with a step of a ramp, 0 to 7, for each pixel. The names of the ramps are
those of palette.py.
"""
import os
from collections import deque

import numpy as np
from PIL import Image

from original import ROOT, get
from palette import C, CLEAR, S, rgb, scene

RAMPS = {**C, **S}


def shift(a, dx, dy, fill=False):
    """The array moved: pixel (x, y) is what was at (x + dx, y + dy)."""
    h, w = a.shape
    out = np.full_like(a, fill)
    y0, y1, x0, x1 = max(0, -dy), min(h, h - dy), max(0, -dx), min(w, w - dx)
    if y0 < y1 and x0 < x1:
        out[y0:y1, x0:x1] = a[y0 + dy:y1 + dy, x0 + dx:x1 + dx]
    return out


def near(area, eight=True, fill=False):
    """The pixels beside the area."""
    out = np.zeros_like(area)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            if (dx or dy) and (eight or not (dx and dy)):
                out |= shift(area, dx, dy, fill)
    return out


def flood(area, seeds):
    """The connected parts of the area with the seeds, (x, y)."""
    out = np.zeros_like(area)
    todo = deque(p for p in seeds if area[p[1], p[0]])
    for x, y in todo:
        out[y, x] = True
    h, w = area.shape
    while todo:
        x, y = todo.popleft()
        for a, b in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            if 0 <= a < w and 0 <= b < h and area[b, a] and not out[b, a]:
                out[b, a] = True
                todo.append((a, b))
    return out


class Canvas:
    def __init__(self, name):
        self.name = name
        self.lit, self.solid = get(name)
        self.h, self.w = self.lit.shape
        self.y, self.x = np.mgrid[0:self.h, 0:self.w]
        self.ink = self.lit.copy()
        self.dark = self.solid & ~self.lit
        self.out = np.full((self.h, self.w), CLEAR, np.uint8)
        self.done = np.zeros((self.h, self.w), bool)
        # the line round the picture
        outside = ~self.solid
        self.rim = self.solid & near(outside, eight=False)
        self.rim8 = self.solid & near(outside)

    # --- areas ---
    def all(self):
        return self.solid.copy()

    def box(self, x0, y0, x1, y1):
        return (self.x >= x0) & (self.x <= x1) & (self.y >= y0) & (self.y <= y1)

    def disc(self, cx, cy, rx, ry):
        return ((self.x - cx) / rx) ** 2 + ((self.y - cy) / ry) ** 2 <= 1

    def under(self, x0, y0, x1, y1):
        """The pixels on or under the line through the two points."""
        return (self.y - y0) * (x1 - x0) >= (self.x - x0) * (y1 - y0)

    def diamond(self, cx, cy, r):
        """The top of a box: r rows from the middle to the top."""
        return abs(self.x - cx) / 2 + abs(self.y - cy) <= r

    def at(self, *points):
        return flood(self.lit, points)

    def dark_at(self, *points):
        return flood(self.dark, points)

    # --- fields ---
    def rows(self, y0, a, y1, b):
        """From step a at row y0 to step b at row y1."""
        return np.clip(np.round(a + (self.y - y0) * (b - a) / (y1 - y0)), min(a, b), max(a, b)).astype(int)

    def slant(self, y0, a, y1, b, slope=0.5):
        """As rows, along lines that go up to the right: a wall."""
        v = self.y + self.x * slope
        return np.clip(np.round(a + (v - y0) * (b - a) / (y1 - y0)), min(a, b), max(a, b)).astype(int)

    def dome(self, cx, cy, rx, ry, top, low):
        """A round thing: step `top` in the middle, `low` at the edge."""
        d = np.sqrt(((self.x - cx) / rx) ** 2 + ((self.y - cy) / ry) ** 2)
        return np.clip(np.round(top - d * (top - low)), low, top).astype(int)

    def tube(self, cx, r, top, low):
        """An upright round thing."""
        d = abs(self.x - cx) / r
        return np.clip(np.round(top - d * d * (top - low)), low, top).astype(int)

    def bevel(self, field, up=1, down=1):
        """One step lighter under a line, one darker over it."""
        above, below = shift(self.lit, 0, -1), shift(self.lit, 0, 1)
        return np.clip(field + up * (self.lit & ~above & below) - down * (self.lit & ~below & above), 0, 7)

    # --- paint ---
    def paint(self, area, ramp, lit, line=1, rim=0):
        """Ink takes the step `lit`, dark pixels `line`, and the dark line round
        the picture `rim`. None leaves these pixels."""
        base = RAMPS[ramp]
        for where, step in ((self.lit, lit), (self.dark & ~self.rim, line), (self.dark & self.rim, rim)):
            if step is None:
                continue
            put = area & where & self.solid
            self.out[put] = (base + np.clip(np.broadcast_to(step, self.out.shape), 0, 7))[put]
            self.done |= put

    def fill(self, area, ramp, step):
        """Every pixel of the area, ink or not."""
        self.paint(area, ramp, step, step, step)

    def clear(self, area):
        self.out[area] = CLEAR
        self.done |= area

    def black(self, area):
        self.out[area & self.solid] = 0
        self.done |= area & self.solid


def save(name, out, colours=None):
    path = os.path.join(ROOT, 'art', name + '.png')
    os.makedirs(os.path.dirname(path), exist_ok=True)
    im = Image.frombytes('P', (out.shape[1], out.shape[0]), out.tobytes())
    im.putpalette(rgb(colours or scene(0)))
    im.save(path, transparency=CLEAR)
