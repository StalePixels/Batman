"""The hero and the enemies: thing/p10 to p2c, and thing/blink.

The game mirrors these, so the light comes from above and from the front.
"""
import numpy as np

from canvas import near, shift

PICTURES = {}


def picture(*names):
    def add(f):
        for n in names:
            PICTURES['thing/' + n] = f
        return f
    return add


# --- the hero ---------------------------------------------------------------

def folds(c, cx, y0, spread):
    """The folds of a cape that hangs from (cx, y0): dark blue, two tones."""
    fan = (c.x - cx) / np.maximum(c.y - y0 + spread, 4)
    band = np.floor(np.abs(fan) * 7 + 0.5).astype(int)
    return np.where(band % 2 == 0, 2, 1) + (c.y < y0 + 5)


def cape_edge(c):
    """The lit line round cape and cowl."""
    return c.lit & c.rim8


def cowl(c, area):
    c.paint(area, 'cape', 6, c.rows(1, 3, 9, 1), 2)


# x and y of the head against p10, then the boxes of the gloves, the row of the
# belt with its two ends, and the first row of the boots
FRONT = {
    'p10': (0, 0, ((3, 18, 7, 21), (16, 18, 21, 20)), (20, 8, 15), 27),
    'p11': (0, 0, ((3, 19, 7, 21), (17, 17, 21, 19)), (20, 7, 15), 26),
    'p12': (0, 0, ((5, 18, 8, 20), (17, 18, 20, 20)), (20, 9, 16), 27),
    'p15': (1, 1, ((5, 19, 8, 22), (17, 18, 21, 22)), (21, 9, 16), 26),
    'p17': (0, 0, ((3, 18, 7, 21), (16, 18, 19, 20)), (20, 8, 15), 27),
}


@picture('p10', 'p11', 'p12', 'p15', 'p17')
def hero(c, shut=False):
    dx, dy, gloves, (belt, x0, x1), boots = FRONT[c.name[-3:]]
    edge = cape_edge(c)
    body = c.y >= 11 + dy
    c.paint(c.all(), 'cape', 6, folds(c, 13 + dx, 10, 4), 2)
    cowl(c, ~body)
    # the suit, lighter at the chest and at the top of each part
    suit = c.dome(12 + dx, 13 + dy, 13, 14, 6, 3)
    c.paint(body & ~edge, 'suit', c.bevel(suit), None, None)
    if c.name == 'thing/p15':
        c.paint(c.box(2, 8, 7, 13) & ~edge, 'cape', 5, None, None)
    for box in gloves:
        c.paint(c.box(*box) & ~edge, 'blue', c.rows(box[1], 5, box[3], 4), None, None)
    c.paint((c.y >= boots) & ~edge, 'blue', c.bevel(c.rows(boots, 5, boots + 3, 4)), None, None)
    # lines inside the suit are dark steel, not cape
    inside = c.dark & body & (c.y < belt) & (near(shift(c.lit & ~edge, 1, 0)) & near(shift(c.lit & ~edge, -1, 0)))
    if c.name == 'thing/p15':
        inside &= ~c.box(2, 8, 8, 13)
    c.paint(inside, 'suit', None, 1, None)
    # trunks and belt
    c.paint(c.box(x0, belt + 1, x1, belt + 2), 'blue', None, 3, None)
    c.fill(c.box(x0, belt, x1, belt) & ~edge, 'gold', np.where(abs(c.x - (x0 + x1) // 2 - 1) < 2, 7, 5))
    # the badge: a black bat on a yellow oval
    badge = c.disc(13 + dx, 15 + dy, 3.6, 1.7)
    c.paint(badge, 'gold', 6, None, None)
    c.black(c.dark & c.box(11 + dx, 14 + dy, 15 + dx, 16 + dy))
    # the face and the eyes
    face = c.box(10 + dx, 7 + dy, 15 + dx, 10 + dy) & c.lit
    c.paint(face, 'skin', c.rows(7 + dy, 6, 10 + dy, 4))
    c.paint(c.box(12 + dx, 9 + dy, 13 + dx, 9 + dy), 'red', None, 2, None)
    eyes = c.box(10 + dx, 4 + dy, 15 + dx, 5 + dy) & c.lit
    if shut:
        c.fill(eyes, 'cape', 3)
        c.fill(eyes & (c.y == 5 + dy), 'cape', 5)
    else:
        c.fill(eyes, 'grey', 7)


@picture('blink')
def blink(c):
    c.name = 'thing/p17'
    hero(c, shut=True)


@picture('p13', 'p14', 'p16')
def hero_back(c):
    edge = cape_edge(c)
    cx = 11.5
    c.paint(c.all(), 'cape', 6, folds(c, cx, 9, 5), 2)
    head = c.y < 10 if c.name != 'thing/p16' else c.y < 9
    cowl(c, head & (abs(c.x - 10.5) < 6))
    if c.name == 'thing/p16':
        # the cape is full of air
        c.paint((c.y >= 9) & (c.y < 22), 'cape', None, np.where(folds(c, cx, 6, 3) > 1, 1, 0) + c.dome(cx, 13, 13, 9, 3, 1), 2)
        c.paint((c.y >= 22) & ~edge, 'suit', 4, 1, 0)
        c.paint(c.y >= 22, 'suit', 4, 1, 0)
        c.paint(c.y >= 26, 'blue', c.bevel(c.rows(26, 5, 30, 4)), 1, 0)
        c.paint(c.box(9, 21, 15, 22), 'blue', 3, 3, 1)


# --- men and heads ------------------------------------------------------------

@picture('p18', 'p19', 'p1a')
def henchman(c):
    c.paint(c.all(), 'aqua', c.bevel(c.dome(12, 13, 10, 10, 6, 4)))
    c.paint(c.y >= 20, 'violet', c.bevel(c.rows(20, 5, 27, 3)))
    c.paint(c.y >= 27, 'wood', c.bevel(c.rows(27, 5, 30, 4)))
    # hair, face, dark glasses
    c.paint(c.y <= 11, 'orange', c.bevel(c.dome(10, 2, 11, 10, 6, 3)))
    c.paint(c.box(9, 8, 16, 12) | c.box(7, 11, 16, 12), 'skin', c.rows(8, 6, 12, 5))
    c.paint(c.box(9, 7, 16, 7), 'grey', 0, 0, 0)
    c.paint(c.box(10, 6, 17, 6), 'grey', 6, 1, 0)
    # the bow tie
    c.paint(c.box(12, 13, 17, 14) & c.dark, 'red', None, 4, None)
    # hands
    hands = {'p18': ((3, 16, 7, 18), (19, 17, 22, 19)), 'p19': ((5, 17, 9, 18), (19, 18, 22, 20)),
             'p1a': ((3, 16, 7, 17), (19, 17, 23, 20))}[c.name[-3:]]
    for box in hands:
        c.paint(c.box(*box), 'skin', 5)


@picture('p1b', 'p1c', 'p1d')
def henchman_back(c):
    c.paint(c.all(), 'aqua', c.bevel(c.dome(12, 13, 10, 10, 6, 4)))
    c.paint(c.y >= 20, 'violet', c.bevel(c.rows(20, 5, 27, 3)))
    c.paint(c.y >= 26, 'wood', c.bevel(c.rows(26, 5, 29, 4)))
    c.paint(c.y <= 11, 'orange', c.bevel(c.dome(12, 2, 11, 10, 6, 3)))
    c.paint(c.box(10, 9, 15, 12), 'skin', c.rows(9, 5, 12, 4))
    hands = {'p1b': ((1, 17, 5, 19), (18, 17, 21, 18)), 'p1c': ((4, 14, 7, 18), (17, 16, 20, 17)),
             'p1d': ((0, 17, 5, 20), (19, 17, 22, 19))}[c.name[-3:]]
    for box in hands:
        c.paint(c.box(*box), 'skin', 5)


@picture('p1e')
def joker(c):
    """A pale bald head with green tufts and a wide red mouth."""
    c.paint(c.all(), 'bone', c.bevel(c.dome(9, 5, 17, 24, 7, 4)))
    c.paint(c.box(15, 0, 19, 6), 'green', c.rows(0, 6, 6, 4))
    # brows and eyes
    c.paint(c.box(10, 8, 22, 29), 'bone', c.rows(8, 7, 28, 5), 2, 0)
    c.black(c.box(9, 11, 18, 11) & c.dark)
    c.fill(c.box(12, 12, 17, 12) & c.lit, 'grey', 7)
    # the grin: red, with white teeth
    c.paint(c.box(7, 18, 17, 23), 'red', None, 3, None)
    c.fill(c.box(9, 19, 16, 20) & c.lit, 'grey', 7)


@picture('p1f')
def joker_back(c):
    c.paint(c.all(), 'bone', c.bevel(c.dome(10, 6, 17, 24, 7, 4)))
    c.paint(c.box(13, 9, 20, 19), 'green', None, 3, None)
    c.paint(c.box(20, 9, 23, 11) | c.box(20, 20, 23, 24), 'green', 5, 1, 0)
    c.paint(c.box(1, 11, 7, 19), 'bone', 5, 2, 0)


@picture('p20', 'p21', 'p22', 'p23')
def jaws(c):
    """A green head that is all jaws, open and shut, front and back."""
    n = c.name[-3:]
    c.paint(c.all(), 'green', 6, c.dome(12, 6, 14, 24, 4, 1), 1)
    if n in ('p20', 'p21'):
        # the mouth: red inside, white teeth
        y0, y1 = (12, 22) if n == 'p20' else (14, 21)
        mouth = c.box(6, y0, 21, y1) & ~c.rim8
        if n == 'p20':
            mouth &= c.under(4, 17, 11, 11)
        c.paint(mouth, 'red', None, 2, None)
        c.paint(mouth, 'grey', c.rows(y0, 7, y1, 6), None, None)
        if n == 'p20':
            c.paint(c.box(9, 17, 17, 21), 'red', 5, 2, None)
        # the ear plate, and a shine on the crown
        c.paint(c.box(2, 8, 8, 15), 'gold', 5, None, None)
    else:
        c.paint(c.box(1, 14, 8, 20) & ~c.rim, 'grey', 7, None, None)
        x, y = (7, 9) if n == 'p22' else (6, 11)
        c.paint(c.box(x, y, x + 3, y + 4), 'gold', 6, None, None)
        c.black(c.dark & c.box(x + 1, y + 2, x + 2, y + 3))


@picture('p24', 'p25')
def dog(c):
    c.paint(c.all(), 'wood', c.bevel(c.rows(3, 7, 28, 5)))
    # dark patches round the eyes, the eyes, the nose
    c.paint(c.box(6, 5, 11, 15), 'wood', None, 2, None)
    c.paint(c.box(14, 5, 20, 8), 'wood', None, 2, None)
    c.paint(c.box(7, 8, 10, 11) | c.box(15, 5, 18, 7), 'grey', 7, 0, None)
    # the mouth
    mouth = c.box(12, 14, 20, 20) & c.under(12, 18, 20, 12)
    c.paint(mouth, 'red', None, 2, None)
    c.paint(mouth & c.box(13, 16, 18, 19), 'grey', 7, None, None)
    c.paint(c.y >= 25, 'bone', 5, 1, 0)


@picture('p26', 'p27')
def dog_back(c):
    c.paint(c.all(), 'wood', c.bevel(c.rows(3, 7, 28, 5)))
    c.paint(c.box(11, 12, 18, 19), 'wood', None, 2, None)
    c.paint(c.y >= 25, 'bone', 5, 1, 0)


@picture('p28')
def clown(c):
    c.paint(c.all(), 'violet', c.bevel(c.rows(13, 6, 24, 4)))
    c.paint(c.y <= 13, 'bone', c.bevel(c.rows(5, 7, 13, 5)))
    c.paint((c.y <= 4) | ((c.x <= 4) & (c.y <= 8)) | ((c.x >= 19) & (c.y <= 10)), 'green', c.bevel(c.rows(0, 6, 10, 4)))
    c.paint(c.box(7, 9, 17, 12), 'red', None, 3, None)
    c.paint(c.box(9, 10, 15, 11), 'grey', 7, None, None)
    c.paint(c.box(9, 17, 15, 19), 'orange', 5, 2, None)
    c.paint(c.box(18, 17, 22, 19), 'bone', 6, 1, 0)
    c.paint(c.y >= 26, 'orange', c.bevel(c.rows(26, 5, 30, 4)))


@picture('p29', 'p2a')
def clown_back(c):
    c.paint(c.all(), 'violet', c.bevel(c.rows(13, 6, 24, 4)))
    c.paint(c.y <= 9, 'green', c.bevel(c.dome(12, 1, 12, 10, 6, 4)), 1)
    c.paint((c.y >= 9) & (c.y <= 12), 'violet', None, 2, 0)
    c.paint(c.box(1, 16, 5, 19) & c.lit, 'bone', 6)
    c.paint(c.y >= 26, 'orange', c.bevel(c.rows(26, 5, 30, 4)))


@picture('p2b', 'p2c')
def pirate(c):
    """A head with an eye patch, on a collar."""
    c.paint(c.all(), 'skin', c.bevel(c.dome(11, 11, 13, 13, 6, 4)))
    if c.name == 'thing/p2b':
        c.paint(c.box(0, 0, 20, 4) | c.box(0, 5, 5, 10), 'red', 6, c.rows(2, 4, 8, 3), 1)
        c.paint(c.box(14, 5, 21, 9), 'grey', None, 0, 0)
        c.paint(c.box(7, 9, 11, 10), 'grey', 7, 0, None)
        c.paint(c.box(6, 13, 15, 18), 'red', None, 1, None)
    else:
        c.paint(c.box(3, 1, 16, 18) & c.dark, 'red', None, c.dome(10, 5, 10, 14, 4, 2), 1)
        c.paint(c.box(17, 0, 23, 19), 'red', 6, 3, 1)
    c.paint(c.y >= 22, 'gold', c.rows(22, 6, 31, 5), 1, 0)
    c.paint((c.y >= 23) & c.dark, 'blue', None, c.rows(23, 5, 30, 3), 1)
