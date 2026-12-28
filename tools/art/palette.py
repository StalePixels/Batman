#!/usr/bin/env python3
"""The palettes: named ramps of colours, from dark to light.

A colour is three digits, the levels 0 to 7 of red, green and blue. A ramp has
its indexes in a row, so `index + 1` is one step lighter. `common` is for
things, hero, font and panel, `scene0` to `scene7` for walls, floors, edges and
doors, `loading` for the loading screen. Run as a program, it writes
src/game/ramps.h and gfx/palettes/.
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.insert(1, os.path.join(ROOT, 'lib', 'gitinit2gameshit', 'tools'))
CLEAR = 227

MATERIALS = [
    ('grey', '000 111 222 333 444 555 666 777'),
    ('suit', '112 223 334 445 556 667 677 777'),
    ('cape', '001 002 012 013 024 125 236 347'),
    ('skin', '210 311 421 532 643 754 765 776'),
    ('gold', '210 320 430 540 650 761 773 776'),
    ('red', '100 200 300 400 500 611 722 744'),
    ('wood', '100 210 310 420 530 641 752 764'),
    ('green', '010 020 030 041 152 263 465 676'),
    ('bone', '110 221 332 443 554 665 776 777'),
    ('orange', '200 310 410 520 630 741 752 764'),
    ('violet', '101 102 203 314 415 526 637 757'),
    ('aqua', '011 012 023 034 145 256 467 677'),
    ('blue', '002 003 013 024 035 146 357 567'),
]
# One colour for each row of a letter, from the top.
TEXT = [
    ('WHITE', '777 777 777 667 667 556 445 334'),
    ('YELLOW', '777 776 775 773 762 751 640 530'),
    ('RED', '754 743 732 721 710 610 500 400'),
    ('GREEN', '676 575 474 363 262 151 040 030'),
    ('CYAN', '777 677 577 466 366 255 144 033'),
    ('BLUE', '677 567 467 357 247 136 025 014'),
    ('MAGENTA', '767 757 747 737 627 516 405 304'),
]

# The ramps of a scene: (name, first index). 227 is not one of them.
SCENE_RAMPS = [
    ('wall', 160), ('trim', 168), ('floor', 176), ('deep', 184), ('timber', 192),
    ('metal', 200), ('accent', 208), ('glow', 216), ('leaf', 228),
]
# The colours of each scene, in the order of SCENE_RAMPS. `wall` is the main
# material, `trim` its frames and mouldings, `floor` the tiles, `deep` holes and
# shadows, `accent` the second colour of a panel, `glow` fire and lit glass.
SCENES = [
    # yellow: sandstone and bronze
    ['100 210 220 320 431 542 653 764', '110 210 320 430 540 650 762 774', '000 110 210 320 431 542 653 764',
     '000 000 100 101 111 211 221 322', '100 200 210 310 420 531 642 753', '100 111 211 322 433 544 655 766',
     '010 011 021 032 143 254 365 576', '200 300 410 520 640 750 772 775', '010 110 120 230 341 451 562 673'],
    # white: slate
    ['001 112 122 223 334 445 556 667', '111 222 223 334 445 556 667 777', '000 111 112 222 334 445 556 667',
     '000 000 001 001 012 112 113 223', '100 110 211 221 322 433 544 655', '001 112 223 334 445 556 667 777',
     '100 200 300 400 511 622 733 755', '200 300 410 520 640 750 772 775', '010 011 121 132 243 354 465 576'],
    # magenta: plum
    ['101 201 202 302 403 514 625 736', '102 203 213 314 425 536 647 757', '000 101 201 202 303 414 525 636',
     '000 000 001 101 102 112 202 213', '100 200 201 311 411 522 633 744', '101 112 212 323 434 545 656 767',
     '001 002 013 024 135 246 357 577', '200 300 400 510 620 740 762 775', '011 011 021 122 233 344 455 566'],
    # bright magenta: rose
    ['102 202 303 404 515 616 727 747', '201 301 402 503 614 725 736 757', '000 102 202 302 404 515 616 737',
     '000 000 001 102 102 103 203 304', '100 200 301 401 512 623 734 755', '102 113 213 324 435 546 657 767',
     '002 003 014 025 036 147 357 577', '200 300 410 520 630 750 763 776', '011 012 022 133 244 355 466 577'],
    # bright green: copper with verdigris
    ['010 020 121 131 242 353 464 575', '010 120 130 141 251 362 563 674', '000 010 020 021 131 242 353 464',
     '000 000 001 011 011 021 022 132', '100 110 210 320 420 531 642 753', '011 011 122 233 344 455 566 677',
     '200 300 410 510 620 730 741 763', '200 300 410 520 640 750 772 775', '010 020 030 140 250 361 473 675'],
    # bright cyan: ice and steel
    ['011 012 023 033 144 255 366 477', '002 013 023 034 145 256 467 677', '000 001 012 022 134 245 356 467',
     '000 000 001 001 002 012 013 023', '100 110 211 321 421 532 643 754', '001 012 123 234 345 456 567 677',
     '101 102 203 304 415 526 637 757', '200 300 410 520 640 750 772 775', '010 021 031 042 153 264 465 676'],
    # bright yellow: gold
    ['210 310 420 530 640 750 762 774', '200 310 410 520 630 741 752 764', '000 100 200 310 420 530 641 752',
     '000 000 100 100 110 200 210 310', '100 200 300 310 410 520 631 742', '110 211 221 332 443 554 665 776',
     '100 200 300 400 510 610 721 743', '300 400 510 620 740 760 773 776', '010 120 130 240 350 460 571 673'],
    # bright white: marble
    ['112 223 333 444 555 666 667 777', '211 321 432 543 654 765 776 777', '000 111 222 223 444 555 666 777',
     '000 000 001 111 112 122 223 333', '100 210 211 321 432 543 654 765', '112 223 334 445 556 667 677 777',
     '001 012 013 024 135 246 357 577', '200 300 410 520 640 750 772 775', '010 020 121 131 242 353 464 675'],
]


# The loading screen has `common`, and these from 160 on.
LOADING = [
    ('sun', '100 200 300 400 500 600 610 620'),
    ('shield', '001 012 123 234 345 456 667 777'),
    ('night', '001 002 003 013 024 035 146 257'),
]


def colour(text):
    c = tuple(int(d) for d in text)
    # 0xE3 is the hardware's transparent colour, with either value of the last bit.
    assert not (c[0] == 7 and c[1] == 0 and c[2] >= 6), text
    return c


def fill(table, first, steps):
    for i, c in enumerate(steps.split()):
        assert first + i != CLEAR
        table[first + i] = colour(c)


common = {}
C = {}
for _n, (_name, _steps) in enumerate(MATERIALS + TEXT):
    assert len(_steps.split()) == 8, _name
    C[_name] = 8 * _n
    fill(common, 8 * _n, _steps)
assert len(common) == 160
S = dict(SCENE_RAMPS)
assert not set(C) & set(S)


def scene(n):
    """The 256 colours of `common` and the scene n."""
    colours = [(0, 0, 0)] * 256
    table = dict(common)
    for (name, first), steps in zip(SCENE_RAMPS, SCENES[n]):
        assert len(steps.split()) == 8, (n, name)
        fill(table, first, steps)
    for i, c in table.items():
        colours[i] = c
    colours[CLEAR] = (7, 0, 7)
    return colours


L = {name: 160 + 8 * n for n, (name, _) in enumerate(LOADING)}


def loading():
    colours = scene(0)[:160] + [(0, 0, 0)] * 96
    for name, steps in LOADING:
        colours[L[name]:L[name] + 8] = [colour(t) for t in steps.split()]
    colours[CLEAR] = (7, 0, 7)
    return colours


def rgb(colours):
    """A palette as 768 bytes for a PNG."""
    return bytes(round(v * 255 / 7) for c in colours for v in c)


def nxp(colours):
    return b''.join(bytes([r << 5 | g << 2 | b >> 1, b & 1]) for r, g, b in colours)


def write(path, data):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'wb') as f:
        f.write(data)


def write_all():
    folder = os.path.join(ROOT, 'gfx', 'palettes')
    write(os.path.join(folder, 'common.nxp'), nxp(scene(0)[:160]))
    for n in range(8):
        write(os.path.join(folder, 'scene%d.nxp' % n), nxp(scene(n)[160:240]))
    write(os.path.join(folder, 'loading.nxp'), nxp(loading()))
    lines = ['/* The colours of the text: the first of 8 indexes in a row of the palette',
             ' * `common`, one for each row of a letter from the top. tools/art/palette.py',
             ' * writes this file. */', '#ifndef RAMPS_H', '#define RAMPS_H', '']
    lines += ['#define RAMP_%s %d' % (name, C[name]) for name, _ in TEXT]
    write(os.path.join(ROOT, 'src', 'game', 'ramps.h'), ('\n'.join(lines + ['', '#endif']) + '\n').encode())


if __name__ == '__main__':
    write_all()
