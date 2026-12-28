"""The room: walls, posts, floors, edges and doors. All in the ramps of a scene."""
import numpy as np

from canvas import flood, near, shift

PICTURES = {}


def picture(*names):
    def add(f):
        for n in names:
            PICTURES[n] = f
        return f
    return add


# --- floors -------------------------------------------------------------------

@picture(*('floor/f%d' % n for n in range(7)))
def floor(c):
    """Ribs in a dark floor. A rib has a shadow under it. The game repeats the
    rows 0 to 15, or 8 to 23."""
    above = shift(c.lit, 0, -1)
    above[0] = c.lit[15]
    below = shift(c.lit, 0, 1)
    below[-1] = c.lit[8]
    c.paint(c.all(), 'floor', np.where(above, 3, 4), 1, 1)
    c.fill(c.dark & above, 'floor', 0)
    c.fill(c.dark & below & ~above, 'floor', 1)


@picture('floor/f7')
def no_floor(c):
    c.fill(c.all(), 'deep', 0)


@picture('floor/edge_left', 'floor/edge_right', 'floor/edge_corner')
def edge(c):
    """The front edge. The floor shows over it, black is under it."""
    top = np.where(c.lit.any(axis=0), c.lit.argmax(axis=0), 99)
    for x in range(c.w):
        if top[x] == 99:
            top[x] = min(top[max(0, x - 1)], top[min(c.w - 1, x + 1)])
    c.fill(c.all(), 'deep', 0)
    c.clear(c.y < top)
    c.paint(c.lit, 'trim', np.where(c.y == top, 6, np.where(c.y == top + 1, 4, 3)))
    gap = ~c.lit & (c.y >= top) & (c.y <= top + 3) & ~c.lit.any(axis=0)
    c.fill(gap, 'trim', 1)


# --- walls ----------------------------------------------------------------------
# A panel goes up to the right, one row for two pixels. `v` is the row at the left.

def panel(c, top=None, low=54.5):
    """Clears the black outside the panel. Where black
    lines run to the edge of the picture, only v under `top` and over `low` can
    be outside."""
    v = c.y + c.x / 2
    dark = ~c.lit
    if top is not None:
        dark = dark & ((v < top) | (v > low))
    sides = [(x, y) for x in (0, 15) for y in range(56)] if top is not None else []
    out = flood(dark, [(x, y) for x in range(16) for y in (0, 55)] + sides)
    c.clear(out | ((v > 55.5) & ~c.lit))
    c.solid &= ~out
    c.dark &= ~out
    return v


def light(c, high, low):
    """The light on a wall: strong at the top."""
    return c.slant(8, high, 54, low)


def niche(c, frame='trim'):
    """An arched niche. Gives what is in it."""
    v = panel(c)
    c.paint(c.all(), frame, light(c, 6, 4), 1, 1)
    c.fill(c.lit & near(c.solid == 0) & (c.y < 14), frame, 7)
    inside = (c.disc(7.4, 17, 5.8, 7.5) | (c.y >= 17)) & (c.x >= 2) & (c.x <= 12) & (v < 53)
    if c.name == 'wall/w02':
        inside |= c.box(12, 20, 13, 46)
    return inside


@picture('wall/w00')
def flowers(c):
    inside = niche(c)
    c.paint(inside, 'leaf', c.bevel(c.rows(10, 6, 52, 4)), 1, 1)
    # one flower in each part of the window
    for x, y in ((5, 17), (9, 23), (5, 26), (9, 33), (5, 38), (9, 46)):
        c.paint(c.disc(x, y, 2.6, 2.6) & inside, 'accent', 6, 2, 1)


@picture('wall/w01')
def tree(c):
    inside = niche(c)
    c.paint(inside, 'timber', c.rows(30, 5, 54, 4), 1, 1)
    c.paint(inside & (c.y < 32), 'leaf', c.bevel(c.rows(10, 6, 31, 4)), 1, 1)


@picture('wall/w02')
def moon(c):
    inside = niche(c)
    c.paint(inside, 'deep', 7, c.rows(12, 1, 50, 3), 1)
    c.paint(c.disc(7.8, 17, 5.6, 7), 'glow', 6, None, None)
    c.paint(c.disc(7.8, 17, 5, 6), 'accent', None, 1, None)
    ball = c.disc(7.3, 39, 5.8, 7.4)
    c.paint(ball, 'metal', c.dome(6, 34, 8, 14, 7, 5), None, None)
    c.paint(ball & c.dark, 'accent', None, 2, None)


@picture('wall/w03')
def cobra(c):
    inside = niche(c)
    c.paint(inside, 'accent', c.bevel(c.rows(14, 6, 52, 4)), 1, 1)
    c.paint(inside & c.dark & (c.x < 7), 'deep', None, 2, None)
    c.paint(c.box(7, 17, 11, 21), 'glow', 6, 1, None)


# The plain bars and the ribbed plates of each machine panel, x0, y0, x1, y1.
MACHINES = {
    'w04': (((2, 11, 3, 46),), ((5, 29, 12, 38),)),
    'w05': (((4, 19, 5, 32), (2, 34, 3, 46)), ((7, 26, 14, 38),)),
    'w06': (((8, 9, 9, 16), (8, 32, 9, 37)), ((11, 5, 15, 13), (3, 21, 12, 30))),
    'w07': (((10, 8, 11, 42),), ()),
}


@picture(*('wall/' + n for n in MACHINES))
def machine(c):
    v = panel(c)
    bars, plates = MACHINES[c.name[-3:]]
    c.paint(c.all(), 'wall', light(c, 5, 3), 1, 1)
    c.paint((v < 14) | (v > 50.5), 'trim', light(c, 6, 4), 1, 1)
    for box in plates:
        c.paint(c.box(*box), 'metal', light(c, 5, 4), 1, 1)
    for box in bars:
        c.paint(c.box(*box), 'glow', np.where(c.x == box[0], 6, 4), None, None)


def blocks(c):
    v = panel(c)
    c.paint(c.all(), 'wall', c.bevel(light(c, 5, 4)), 1, 1)
    c.paint(v > 49, 'trim', light(c, 5, 4), 1, 1)
    return v


@picture('wall/w08')
def stones(c):
    blocks(c)


def gateway(c):
    blocks(c)
    arch = (c.disc(8.8, 32, 8.4, 12.5) | c.box(0, 32, 15, 60)) & (c.y + c.x / 2 < 53)
    c.paint(arch, 'trim', light(c, 7, 5), 1, 1)
    return c.disc(8.6, 32, 6.4, 10) | (c.box(2, 32, 13, 60) & (c.y + c.x / 2 < 51))


@picture('wall/w09')
def stairs(c):
    inside = gateway(c)
    c.paint(inside, 'glow', 4, None, None)
    c.paint(inside & c.dark, 'deep', None, np.where(c.x < 9, 2, 1), 1)
    c.paint(inside & (c.y > 32) & (c.x < 13) & c.lit & near(c.lit, eight=False), 'trim', c.bevel(c.rows(33, 3, 50, 5)), None, None)


@picture('wall/w10')
def gate(c):
    inside = gateway(c)
    c.paint(inside, 'timber', None, 2, 1)
    c.paint(inside, 'metal', c.rows(22, 6, 50, 4), None, None)
    c.paint(c.box(2, 37, 6, 39), 'glow', 6, 1, None)


def temple(c):
    """A wall with a carved band. Gives v."""
    v = panel(c)
    c.paint(c.all(), 'wall', light(c, 5, 4), 1, 1)
    c.paint((v < 20) | (v > 48), 'trim', light(c, 6, 4), 1, 1)
    c.paint((v > 9.5) & (v < 19) & c.dark & (c.x > 0), 'accent', None, 3, 1)
    return v


@picture('wall/w11')
def urn(c):
    v = temple(c)
    inside = (v > 26) & (v < 49) & (c.x < 12)
    c.paint(inside & (c.x > 1), 'metal', c.bevel(c.tube(6, 7, 6, 4)), 1, None)
    c.paint(c.box(12, 24, 15, 40) & c.dark, 'deep', None, 2, 2)


@picture('wall/w12')
def idol(c):
    v = temple(c)
    inside = (v > 26) & (v < 50) & (c.x >= 2) & (c.x <= 11)
    c.paint(inside, 'metal', c.bevel(c.tube(6.5, 7, 6, 4)), 1, 1)
    c.paint(inside & c.dark & (c.x < 5), 'deep', None, 2, None)


@picture('wall/w13')
def doorway(c):
    temple(c)
    c.paint(c.box(1, 26, 7, 43) & c.dark, 'deep', None, c.rows(26, 1, 43, 3), 1)
    c.paint(c.box(8, 23, 10, 43), 'metal', 5, 1, None)


def furnace(c):
    """Flames, or the back of a dragon, over a carved wall."""
    v = panel(c, top=16)
    c.paint(c.all(), 'wall', light(c, 6, 4), 1, 1)
    fire = c.y + np.where(c.x < 6, 0, (c.x - 6) * 0.25) < 18
    c.paint(fire, 'glow', c.rows(2, 7, 17, 4), c.rows(6, 1, 17, 2), 1)
    c.paint(v > 48, 'trim', light(c, 6, 4), 1, 1)


@picture('wall/w14')
def furnace_ribs(c):
    furnace(c)
    c.paint(c.box(10, 26, 12, 46), 'metal', 5, 1, None)


@picture('wall/w15')
def furnace_wheel(c):
    furnace(c)
    c.paint(c.disc(8.4, 36, 7, 8.4), 'metal', c.dome(7, 31, 9, 13, 7, 4), 1, None)
    c.paint(c.disc(9, 36, 3, 3), 'glow', 5, 2, None)


@picture('wall/w16')
def furnace_eye(c):
    furnace(c)
    c.paint(c.box(2, 26, 14, 46) & (c.y + c.x / 2 < 48), 'metal', c.rows(27, 6, 46, 4), 1, None)
    c.paint(c.disc(8.8, 35, 5, 6.4), 'accent', 6, 1, None)
    c.paint(c.disc(9, 35, 2.5, 3), 'glow', 6, 1, None)


@picture('wall/w17')
def bark(c):
    v = panel(c, top=14)
    c.paint(c.all(), 'wall', light(c, 5, 3), 1, 1)
    c.paint(v < 21, 'leaf', light(c, 6, 4), 1, 1)


@picture('wall/w18')
def branches(c):
    v = panel(c, top=14)
    c.paint(c.all(), 'wall', light(c, 5, 3), 1, 1)
    c.paint(v < 21, 'leaf', light(c, 6, 4), 1, 1)
    hole = c.disc(6, 35, 6, 16)
    c.paint(hole, 'timber', c.rows(20, 6, 48, 4), None, None)
    c.paint(hole & c.dark, 'deep', None, c.rows(20, 1, 48, 3), 1)


@picture('wall/w19')
def pillar(c):
    panel(c, top=52, low=50)
    c.paint(c.all(), 'wall', light(c, 5, 3), 1, 1)
    c.paint(c.x >= 11, 'leaf', light(c, 5, 3), 1, 1)
    c.paint(c.box(5, 3, 9, 52), 'metal', np.where(c.x < 8, 6, 4), 1, None)
    c.paint(c.box(5, 3, 9, 5) | c.box(5, 51, 9, 53), 'trim', 6, 1, None)


@picture('wall/w20')
def girders(c):
    v = panel(c)
    c.paint(c.all(), 'trim', light(c, 6, 4), 1, 1)
    c.paint(c.box(2, 14, 11, 25), 'metal', 4, 1, None)
    c.paint(c.box(2, 14, 13, 25) & c.dark, 'deep', None, 2, None)
    c.paint((v > 34) & (c.x < 13) & c.under(0, 34, 13, 47), 'wall', light(c, 5, 4), 1, 1)
    c.paint(c.box(4, 29, 10, 38) & ~c.under(1, 30, 12, 41), 'accent', 5, 2, None)


@picture('wall/w21')
def shells(c):
    panel(c)
    c.paint(c.all(), 'wall', light(c, 6, 4), 1, 1)
    c.paint((c.x == 0) | (c.y + c.x / 2 < 10) | (c.y + c.x / 2 > 52), 'trim', light(c, 6, 4), 1, 1)
    for y in (17, 32, 47):
        c.paint(c.disc(5, y, 5.4, 6), 'accent', light(c, 6, 4), 1, None)
        c.paint(c.box(12, y - 4, 14, y + 1), 'glow', 5, None, None)


@picture('wall/w22')
def bars(c):
    v = panel(c, top=21, low=51)
    c.paint(c.all(), 'metal', light(c, 6, 4), 1, 1)
    c.paint(c.dark & (v > 20.5) & (v < 50.5), 'deep', None, c.slant(20, 1, 50, 3), 1)
    c.paint(((v > 17.5) & (v < 23.5)) | ((v > 46.5) & (v < 52)), 'trim', 5, 1, 1)
    c.paint((c.y < 9) & (c.x < 9), 'glow', 6, 2, 1)


@picture('wall/w23')
def bricks(c):
    v = panel(c, top=21)
    c.paint(c.all(), 'wall', c.bevel(light(c, 5, 4)), 1, 1)
    c.paint(v < 22, 'metal', light(c, 6, 5), 1, 1)
    c.paint((c.y < 10) & (c.x < 9), 'glow', 6, 2, 1)


@picture('wall/post_top')
def post_top(c):
    v = c.y + c.x / 2
    c.clear(v < 6.6)
    c.solid &= ~(v < 6.6)
    c.dark &= c.solid
    c.paint(c.all(), 'wall', 5, 1, 1)
    c.paint(v < 14.5, 'trim', np.where(v < 8.5, 7, 5), 1, 1)


@picture('wall/post_mid')
def post_mid(c):
    c.paint(c.all(), 'wall', 4, 1, 1)


@picture('wall/post_low')
def post_low(c):
    v = c.y + c.x / 2
    out = flood(~c.lit, [(x, 7) for x in range(16)])
    c.clear(out)
    c.solid &= ~out
    c.dark &= c.solid
    c.paint(c.all(), 'wall', np.where(v > 5, 3, 4), 1, 1)


# --- doors: the left half is even, the right half is odd ----------------------------

@picture('door/p00', 'door/p01')
def vines(c):
    c.paint(c.all(), 'leaf', c.rows(0, 6, 54, 4), 1, 0)
    # the stem
    stem = abs(c.x - (6 if c.name[-1] == '0' else 13)) < 3
    c.paint(stem & (c.y > 14), 'timber', 6, 1, 0)


@picture('door/p02', 'door/p03')
def orbs(c):
    left = c.name[-1] == '2'
    c.paint(c.all(), 'wall', c.rows(0, 6, 52, 4), 1, 0)
    c.paint(c.box(13, 19, 19, 40) if left else c.box(7, 20, 15, 52) & (c.x < 16), 'metal', 6, 1, 0)
    orb = c.disc(8.5, 9.2, 8, 7.6) if left else c.disc(15.6, 7.4, 7.6, 7.6)
    c.paint(orb, 'glow', c.dome(7 if left else 14, 5, 11, 12, 7, 4), 1, 0)


@picture('door/p04', 'door/p05')
def dragons(c):
    left = c.name[-1] == '4'
    c.paint(c.all(), 'accent', c.rows(6, 6, 52, 4), 1, 0)
    # the horn, the throat, the foot
    c.paint(c.box(9, 0, 14, 10) if left else c.box(10, 1, 14, 9), 'glow', c.rows(1, 7, 10, 5), 1, 0)
    c.paint((c.x > 18) & (c.y < 13) & c.dark if left else (c.x < 14) & (c.y < 24) & c.dark, 'deep', None, 2, 1)
    belly = c.box(4, 22, 7, 42) if left else c.box(9, 23, 13, 42)
    c.paint(belly, 'glow', 5, 1, 0)
    c.paint(c.y >= 45, 'trim', c.rows(45, 6, 54, 4), 1, 0)


@picture('door/p06', 'door/p07')
def globes(c):
    left = c.name[-1] == '6'
    mid = 8 if left else 15
    c.paint(c.all(), 'metal', c.tube(mid, 8, 6, 3), 1, 0)
    c.paint((c.y < 14) & ((c.x > 15) if left else (c.x < 9)), 'trim', 6, 1, 0)
    c.paint(c.disc(mid, 8.6 if left else 7.4, 8.2, 7.8), 'glow', c.dome(mid - 1, 5, 11, 12, 7, 4), 1, 0)
    c.paint(((c.y > 16) & (c.y < 23)) | (c.y > 44), 'trim', c.bevel(c.tube(mid, 9, 6, 4)), 1, 0)


@picture('door/p08', 'door/p09')
def fangs(c):
    """The jaws of a whale: ribs outside, a red mouth, teeth."""
    left = c.name[-1] == '8'
    c.paint(c.all(), 'accent', c.rows(0, 6, 54, 4), 1, 0)
    if left:
        mouth = (c.x >= 9) & (c.y > 8) & c.under(9, 18, 23, 4)
    else:
        mouth = (c.x < 20) & (c.y > 8)
    c.paint(mouth, 'red', None, 2, 1)
    c.paint(mouth & near(c.lit, eight=False), 'bone', c.bevel(c.rows(8, 7, 52, 5)), None, None)
    if not left:
        c.paint((c.x < 10) & (c.y < 26) & c.dark, 'deep', None, 2, 1)


@picture('door/p0a', 'door/p0b')
def trunks(c):
    c.paint(c.all(), 'timber', c.rows(0, 6, 54, 4), 1, 0)
    side = c.x > 8 if c.name[-1] == 'a' else c.x > 13
    c.paint(side & (c.y > 14), 'timber', c.rows(14, 5, 54, 3), 1, 0)


@picture('door/p0c', 'door/p0d')
def stone_arch(c):
    side = c.x > 7 if c.name[-1] == 'c' else c.x > 16
    c.paint(c.all(), 'trim', c.bevel(c.rows(0, 7, 54, 5) - side), 1, 0)


# --- the font ------------------------------------------------------------------------

@picture('font/chars')
def font(c):
    c.clear(~c.lit)
    c.dark &= False
    c.solid &= c.lit
    c.paint(c.all(), 'WHITE', c.y % 8)
