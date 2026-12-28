"""The loading screen: the hero before a red sun.

The original's colours say what each pixel is. `kind` has one letter for each:
K black, R red, B blue, C cyan, Y yellow, W white.
"""
import numpy as np

from canvas import near, shift
from original import MEM, screen_rows
from palette import C, L

RAMPS = {**C, **L}


def paint():
    rows = np.array(screen_rows(MEM[0x4000:0x5B00]))
    kind = np.full((192, 256), 'K')
    for letter, bits in (('B', (0, 0, 1)), ('R', (1, 0, 0)), ('C', (0, 1, 1)), ('Y', (1, 1, 0)), ('W', (1, 1, 1))):
        kind[((rows > 0) == bits).all(axis=2)] = letter
    dull = rows.max(axis=2) == 205
    y, x = np.mgrid[0:192, 0:256]
    out = np.zeros((192, 256), np.uint8)

    def box(x0, y0, x1, y1):
        return (x >= x0) & (x <= x1) & (y >= y0) & (y <= y1)

    def put(area, ramp, step):
        out[area] = (RAMPS[ramp] + np.clip(np.broadcast_to(step, out.shape), 0, 7))[area]

    def edges(area, base, high=1, low=1):
        """Light from the upper right: that side of an area is lighter, the
        lower left is darker, each with a clear edge."""
        step = np.full(out.shape, base)
        step += high * (~shift(area, 1, -1)).astype(int)
        step -= low * (~shift(area, -1, 1)).astype(int)
        step -= low * (~shift(area, -2, 2)).astype(int)
        return step

    # Where two colours of the original share a cell, the right thing is known.
    kind[(kind == 'B') & (x < 84) & (y > 60)] = 'R'
    kind[(kind == 'R') & box(88, 58, 98, 66)] = 'B'
    kind[(kind == 'Y') & ~box(158, 46, 170, 56) & ~box(166, 70, 188, 82)] = 'W'

    sun = (kind == 'R') & (x > 76)
    away = np.sqrt((x - 168) ** 2 + (y - 60) ** 2)
    put(sun, 'sun', np.clip(np.round(7 - away / 26), 2, 7).astype(int))
    in_sun = (x - 168) ** 2 + (y - 96) ** 2 < 87 ** 2

    # the cape: blue outside, night inside
    lining = kind == 'B'
    put(lining, 'night', 3 + (~shift(lining, 0, -1)).astype(int) - (~shift(lining, 0, 2)).astype(int))
    cape = (kind == 'C') & (x > 76)
    put(cape, 'blue', edges(cape, 5))
    streak = cape & ~(shift(cape, 1, 0) & shift(cape, -1, 0)) & near(lining) & ~near(kind == 'R')
    put(streak & (shift(lining, 2, 0) | shift(lining, -2, 0)), 'night', 6)

    # gloves and boots
    leather = (kind == 'C') & ((dull & (x > 140)) | box(161, 138, 176, 184) | box(223, 66, 233, 84))
    put(leather, 'aqua', edges(leather, 4))

    # the grey suit, and the dark blue of its shadows
    suit = (kind == 'W') & (x > 76)
    put(suit, 'suit', edges(suit, 5))
    dark = (kind == 'K') & in_sun
    put(dark, 'night', 0)
    put(dark & near(suit) & near(shift(suit, 0, 1), eight=False), 'suit', 0)
    fold = dark & ~near(~dark) & ((x + 2 * y) % 24 < 5) & (y > 60)
    put(fold & ~near(~fold & ~dark), 'night', 1)

    # the head: cowl, face, eyes
    head = box(150, 14, 169, 46) & (kind == 'K')
    put(head, 'night', 1)
    put(head & (shift(kind == 'R', 1, 0) | shift(kind == 'R', 0, -1)) & (x > 158), 'night', 5)
    face = box(156, 30, 168, 44)
    put(face & (kind == 'W'), 'skin', np.where(y < 36, 6, 5))
    put(face & (kind == 'R') & box(162, 38, 166, 43), 'red', 4)
    put(box(158, 30, 169, 34) & np.isin(kind, ('W', 'R')) & near(head), 'grey', 7)
    put(box(164, 20, 169, 26) & (kind == 'W'), 'night', 7)

    # the badge and the belt
    gold = kind == 'Y'
    put(gold, 'gold', edges(gold, 5))

    # the shield: polished steel, one half in the shade
    shield = ((x - 139.5) / 20.6) ** 2 + ((y - 147.5) / 34.8) ** 2 <= 1
    lit = shield & np.isin(kind, ('C', 'W'))
    around = np.sqrt(((x - 137) / 20) ** 2 + ((y - 147) / 34) ** 2)
    put(shield & (kind == 'K'), 'shield', 1)
    put(lit, 'shield', np.where(np.floor(around * 6) % 2 == 0, 5, 4) + (x < 132))
    put(shield & (kind == 'W'), 'shield', 7)

    # the title, and the name under it
    wings = (kind == 'C') & (x < 80) & (y < 143)
    put(wings, 'blue', np.clip(7 - abs(y - 112) // 6, 3, 7) - (y > 126) * 1)
    letters = (kind == 'R') & (x < 76)
    put(letters, 'red', np.clip(7 - (y - 112) // 3, 3, 7))
    put((kind == 'W') & (x < 76) & (y < 143), 'gold', np.clip(5 + (y - 112) // 6, 5, 7))
    name = np.isin(kind, ('C', 'W')) & (x < 76) & (y >= 143)
    put(name, 'CYAN', np.clip((y - 145) // 2, 0, 6))
    return out
