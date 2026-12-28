"""Things that stand in the rooms: thing/p30 to p5f."""
import numpy as np

from canvas import near, shift

PICTURES = {}


def picture(*names):
    def add(f):
        for n in names:
            PICTURES['thing/' + n] = f
        return f
    return add


# --- the hero's gear ------------------------------------------------------------

@picture('p30')
def thruster(c):
    """A steel pack of tubes with a red hose."""
    c.paint(c.all(), 'suit', c.tube(16, 9, 6, 3), 1, 0)
    c.paint(c.box(0, 0, 8, 16) | c.box(0, 0, 11, 4), 'red', 6, 3, 1)
    c.paint(c.box(9, 0, 23, 5) & c.under(9, 3, 20, 6) == 0, 'suit', 7, None, None)
    c.paint(c.y >= 19, 'suit', 5, 1, 0)


@picture('p31')
def belt(c):
    """The belt, rolled up, with its pouches."""
    c.paint(c.all(), 'gold', c.bevel(c.rows(2, 7, 21, 4)), 1, 0)
    c.paint(c.box(3, 3, 17, 11) & ~c.rim8, 'wood', None, c.rows(4, 1, 11, 2), None)


@picture('p32')
def boot(c):
    c.paint(c.all(), 'blue', c.bevel(c.dome(10, 10, 12, 14, 6, 4)), 1, 0)
    c.paint(c.y <= 6, 'aqua', c.rows(1, 6, 6, 5), 2, 0)
    c.paint(c.y >= 20, 'suit', 5, 1, 0)


@picture('p33')
def bag(c):
    """A woven bag with a leather handle."""
    left = c.x < 12
    c.paint(c.all(), 'orange', np.where(left, 5, 4), np.where(left, 3, 2), 0)
    c.paint((c.y <= 8) & ~c.box(0, 8, 23, 8), 'wood', c.rows(1, 6, 8, 5), 1, 0)
    c.paint((abs(c.x - 11) <= 1) & (c.y > 8), 'wood', 6, 1, 0)
    c.paint((c.y + abs(c.x - 11.5) * 0.5 >= 24) & (c.y >= 18), 'wood', 5, 1, 0)


@picture('p34')
def doll(c):
    """A small figure of the hero."""
    edge = c.lit & c.rim8
    c.paint(c.all(), 'cape', 6, 2, 2)
    body = (c.y >= 11) & ~edge
    c.paint(body, 'suit', c.rows(11, 6, 21, 4), None, None)
    c.paint((c.y <= 6) & ~edge, 'grey', 7, None, None)
    c.paint(c.box(9, 7, 15, 9) & ~edge, 'skin', 5, None, None)
    c.paint(c.box(10, 12, 14, 13) & ~edge, 'gold', 6, 1, None)
    c.fill(c.box(9, 15, 14, 15) & c.dark, 'gold', 5)
    c.paint((c.y >= 20) & ~edge, 'blue', 5, None, None)


@picture('p35')
def save_stone(c):
    """A dome of dark glass on a carved stone."""
    dome = c.disc(11.5, 7.5, 8.2, 6.8)
    c.paint(c.all(), 'bone', c.bevel(c.rows(6, 6, 22, 4)), 2, 0)
    c.paint(~dome & c.dark, 'violet', None, 2, 0)
    c.paint(dome, 'aqua', 7, c.dome(11, 11, 8, 9, 4, 1), 1)
    c.paint(dome & ~near(~dome) & c.lit, 'grey', 7)


# --- clouds and air ------------------------------------------------------------

@picture('p37', 'p38', 'p39')
def cloud(c):
    c.paint(c.all(), 'suit', c.bevel(c.dome(12, 9, 11, 11, 7, 5)), 3, 2)


@picture('p4a')
def bubble(c):
    c.paint(c.all(), 'aqua', c.rows(1, 7, 22, 5), c.rows(0, 4, 23, 2), c.rows(0, 4, 23, 2))
    c.paint(c.box(3, 2, 9, 9) & ~c.rim8, 'grey', 7, 5, None)


# --- creatures ------------------------------------------------------------------

@picture('p3a', 'p3b')
def crawler(c):
    """A horned mouth that goes up and down."""
    low = c.name == 'thing/p3b'
    c.paint(c.all(), 'red', c.bevel(c.rows(3, 7, 20, 5)), 2, 1)
    c.black(c.dark & c.box(9, 5 + low, 14, 6 + 2 * low))
    c.paint(c.box(8, 15 - low, 15, 18), 'bone', 7, 1, 1)


@picture('p44', 'p4b', 'p4c', 'p4d', 'p4e')
def craft_part(c):
    """The parts of the Batcraft: a blue hull, dark glass, the yellow badge."""
    n = c.name[-3:]
    c.paint(c.all(), 'blue', c.bevel(c.rows(2, 6, 21, 4)), 1, 0)
    glass = {'p4b': c.under(4, 9, 11, 13) == 0, 'p4c': c.y <= 9, 'p4d': c.y <= 11}.get(n)
    if glass is not None:
        c.paint(glass & c.dark, 'cape', None, c.rows(2, 4, 11, 1), 1)
        c.paint(glass & c.rim8, 'aqua', 6, None, None)
    if n == 'p4d':
        c.paint((c.y >= 10) & (abs(c.x - 11.5) < 1), 'aqua', 6)
    if n == 'p44':
        c.paint(c.disc(14, 16.5, 3, 2.6), 'gold', 6, 0, None)
        c.paint(c.y >= 21, 'suit', 5, 1, 0)
    if n == 'p4e':
        c.paint(c.disc(8, 16.5, 4.4, 2), 'gold', 6, 0, None)
        c.paint(c.box(12, 1, 21, 8) | c.box(0, 5, 8, 9), 'aqua', 6, 1, 0)


@picture('p46', 'p49')
def robot(c):
    """A round robot with a band of squares."""
    spin = c.name == 'thing/p49'
    c.paint(c.all(), 'orange' if spin else 'suit', c.bevel(c.dome(11.5, 3, 13, 20, 7, 4)), 1, 0)
    band = (c.y >= 11) & (c.y <= 18) if not spin else (c.y >= 9) & (c.y <= 18)
    c.paint(band & ~c.rim, 'gold', 5, None, None)
    c.paint(band & c.dark & ~c.rim, 'red', None, 3, None)
    if spin:
        c.paint(c.box(9, 4, 14, 7), 'aqua', 6, 1, None)
        c.paint(c.y >= 19, 'suit', 6, 1, 0)
    else:
        c.paint(c.box(7, 2, 16, 5) & ~c.rim8, 'red', 7, 1, None)


@picture('p48')
def plant(c):
    """A pale bulb between green leaves."""
    c.paint(c.all(), 'green', c.bevel(c.rows(2, 6, 18, 4)), 1, 0)
    bulb = abs(c.x - 11.5) <= np.clip((c.y - 4) * 0.62, 1.5, 9)
    c.paint(bulb & (c.y >= 5), 'bone', c.dome(11, 13, 9, 9, 7, 4), 2, 0)


# --- things to push and to stand on -----------------------------------------------

@picture('p36')
def bundles(c):
    """Bundles of folded cloth."""
    c.paint(c.all(), 'violet', c.bevel(c.rows(1, 6, 22, 5)), 1, 0)
    side = c.y - 10 > -abs(c.x - 11.5) * 0.1
    layer = (c.y - (abs(c.x - 11.5) * -0.5).astype(int)) // 4 % 2 == 0
    c.paint(side & layer, 'bone', 6, 1, 0)


@picture('p3c')
def present(c):
    c.paint(c.all(), 'gold', c.rows(1, 7, 21, 5), 1, 1)
    c.paint(c.dark & ~near(c.dark & c.rim, eight=False), 'red', None, np.where(c.x < 12, 4, 3), 1)
    c.paint(c.dark & c.box(3, 7, 8, 9) | c.dark & c.box(8, 2, 14, 6), 'red', None, 2, 1)
    c.paint(c.lit & c.rim8, 'red', 6)


@picture('p3d')
def stool_blocks(c):
    """A round seat on a ring of stone blocks."""
    c.paint(c.all(), 'bone', c.bevel(c.tube(11.5, 12, 6, 4)), 1, 0)
    c.paint(c.disc(11.5, 6, 9, 3.6), 'red', 6, 3, None)


@picture('p3e')
def stool_soft(c):
    c.paint(c.all(), 'violet', c.bevel(c.tube(11.5, 12, 6, 4)), 1, 0)
    c.paint(c.disc(11.5, 5.5, 9, 4), 'gold', 6, 3, None)


@picture('p47')
def drum(c):
    c.paint(c.all(), 'wood', c.tube(11.5, 12, 6, 3), 1, 0)
    c.paint(c.disc(11.5, 6, 9.5, 3.8), 'green', 6, 3, None)
    c.paint(c.box(1, 9, 22, 11), 'gold', 6, 1, 0)


@picture('p3f')
def table_frame(c):
    c.paint(c.all(), 'wood', c.rows(1, 6, 22, 5), 1, 0)
    c.paint((c.y >= 5) & (abs(c.x - 11.5) < 3) & (c.y < 9), 'wood', 3, 1, None)
    c.paint(c.lit & ~shift(c.lit, 1, 0) & (c.y >= 12), 'wood', 7)


@picture('p40')
def mushroom(c):
    c.paint(c.all(), 'bone', c.dome(11.5, 5, 13, 13, 7, 5), 3, 0)
    c.paint((c.y <= 15) & c.dark & ~c.rim, 'red', None, c.dome(11.5, 5, 12, 11, 5, 3), None)
    c.paint(c.y >= 15, 'bone', c.tube(11.5, 10, 6, 4), 2, 0)


@picture('p41')
def cushions(c):
    c.paint(c.all(), 'aqua', c.bevel(c.rows(1, 6, 22, 5)), 2, 0)
    c.paint(c.disc(12, 5, 9, 4) & ~c.rim, 'aqua', 7, 3, None)
    band = (c.y + (abs(c.x - 11.5) * 0.3).astype(int)) >= 16
    c.paint(band, 'orange', c.bevel(c.rows(14, 6, 22, 5)), 2, 0)


@picture('p42')
def teapot(c):
    c.paint(c.all(), 'blue', c.bevel(c.dome(11, 13, 11, 11, 7, 4)), 1, 0)
    c.paint(c.box(6, 3, 16, 11) & ~c.under(5, 11, 11, 13), 'bone', 6, 2, 0)
    c.paint(c.box(17, 0, 23, 9), 'gold', 6, 1, 0)


@picture('p43')
def cake(c):
    c.paint(c.all(), 'wood', c.bevel(c.tube(11.5, 12, 7, 5)), 2, 0)
    icing = c.y <= 11 - abs(c.x - 11.5) * 0.35
    c.paint(icing, 'bone', 7, 3, 0)
    c.paint((c.y >= 17), 'bone', 6, 3, 0)
    c.paint(c.disc(11.5, 4.7, 2.2, 2.2), 'red', 6, 2, None)


@picture('p45')
def riddle_ball(c):
    c.paint(c.all(), 'green', 6, c.dome(9, 5, 14, 19, 4, 1), 1)
    disc = c.disc(13, 10, 6.6, 6.6)
    c.paint(disc & ~c.rim8, 'bone', 7, None, None)
    c.paint(c.box(10, 5, 15, 14) & c.dark & disc, 'violet', None, 3, None)
    c.paint(c.box(3, 17, 9, 20) & ~c.rim8, 'grey', 7, None, None)


# --- blocks -----------------------------------------------------------------------

def cube(c, cx, cy, r, ramp, top, left, right, line=1):
    """The three sides of a box: the top is lightest, then the left."""
    lid = c.diamond(cx, cy, r)
    c.paint(c.all(), ramp, np.where(lid, top, np.where(c.x < cx, left, right)), line, 0)
    return lid


@picture('p50')
def planks(c):
    """Four thick planks side by side."""
    c.paint(c.all(), 'wood', 6, 1, 0)
    side = c.under(0, 7, 9, 12) & (c.x < 9)
    c.paint(side, 'wood', 4, 2, 0)
    c.paint((c.x >= 9) & c.under(9, 13, 27, 4), 'wood', 5, 1, 0)


@picture('p5e')
def ice_shelf(c):
    c.paint(c.all(), 'aqua', c.rows(3, 7, 22, 4), 3, 1)
    c.paint(~c.under(5, 10, 24, 1) | ((c.y < 13) & ~c.under(5, 13, 27, 3)), 'aqua', 7, 4, 1)


@picture('p5f')
def bricks(c):
    c.paint(c.all(), 'orange', 3, 0, 0)
    c.paint((c.x >= 10), 'orange', 4, 0, 0)
    lid = (c.y <= 18 - c.x / 2) & (c.y <= 8.5 + c.x / 2)
    c.paint(lid, 'orange', 6, 1, 0)
    c.paint(~c.lit, 'bone', None, 1, 0)


@picture('p51')
def glass_table(c):
    c.paint(c.all(), 'gold', c.rows(2, 7, 25, 4), 1, 0)
    plate = c.disc(14.5, 9.5, 11, 6)
    c.paint(plate, 'aqua', c.dome(14, 5, 13, 13, 6, 4), 7, None)


@picture('p52')
def conveyor(c):
    """A steel case with a dark drum in its open end."""
    c.paint(c.all(), 'suit', c.bevel(c.rows(1, 6, 25, 4)), 1, 0)
    inside = (c.x >= 3) & (c.x <= 14) & c.under(3, 11, 14, 17) & ~c.under(3, 20, 14, 26)
    c.paint(inside & ~c.rim, 'orange', 5, 1, None)


def frame(c, ramp):
    """Girders. The nearest ones are lighter."""
    c.paint(c.all(), ramp, c.rows(1, 6, 26, 5), 1, 0)
    inner = c.box(5, 6, 26, 21) & ~c.box(14, 0, 17, 27)
    c.paint(inner & ~near(~c.solid, eight=False), ramp, 4, 1, None)


@picture('p53')
def girders(c):
    frame(c, 'gold')
    c.paint(c.box(13, 2, 18, 25) & c.dark, 'gold', None, 2, 0)
    front = c.under(0, 9, 15, 16) & c.under(16, 16, 31, 9)
    c.paint(front, 'gold', np.where(c.x < 16, 6, 5), 1, 0)


@picture('p54')
def box_table(c):
    lid = cube(c, 15.5, 8, 7.8, 'wood', 6, 5, 4)
    c.paint(c.box(14, 17, 17, 26) & c.dark, 'wood', None, 2, 0)
    c.paint(lid & ~c.diamond(15.5, 8, 6), 'wood', 7, None, None)


@picture('p55')
def bristles(c):
    """A round brush with a red hole in it."""
    c.paint(c.all(), 'violet', c.tube(15.5, 17, 6, 4), c.tube(15.5, 17, 3, 1), 0)
    c.paint(c.disc(15.5, 8.5, 10, 6), 'violet', 7, 3, None)
    c.paint(c.disc(15.5, 10, 5.5, 2.6), 'red', 6, 3, None)


@picture('p56')
def spool(c):
    """Two plates with a cushion between them."""
    lid = c.diamond(15.5, 8, 7.8)
    c.paint(c.all(), 'blue', np.where(c.x < 16, 5, 4), 1, 0)
    c.paint(lid, 'blue', 6, 1, 0)
    c.paint(lid & ~c.diamond(15.5, 8, 6), 'blue', 7, None, None)
    out = abs(c.x - 15.5)
    waist = (out < 8) & (c.y > 17.5 - out * 0.45) & (c.y < 21.5 - out * 0.25)
    c.paint(waist, 'gold', c.tube(15.5, 9, 6, 4), 1, 0)


@picture('p57')
def stove(c):
    """An iron stove. The fire shows in its windows and on its top."""
    c.paint(c.all(), 'grey', c.bevel(c.rows(2, 6, 26, 4)), 1, 0)
    holes = c.box(6, 10, 25, 21) & ~c.box(14, 0, 17, 27)
    c.paint(holes & c.dark & ~c.rim, 'orange', None, c.rows(11, 3, 19, 5), None)
    c.paint(c.box(12, 4, 19, 9) & c.dark, 'red', None, 5, None)


@picture('p58')
def pleats(c):
    c.paint(c.all(), 'green', np.where(c.x < 16, 5, 4), 1, 0)
    c.paint(c.diamond(15.5, 8.5, 7.8), 'green', 6, 1, 0)
    c.paint(c.diamond(15.5, 8.5, 5.6), 'green', 7, 2, None)


@picture('p59')
def boxes(c):
    """Two steel boxes, one behind the other."""
    c.paint(c.all(), 'suit', 6, 1, 0)
    c.paint(c.under(0, 8, 16, 16) & (c.x < 14), 'suit', 4, 1, 0)
    c.paint(c.box(14, 11, 21, 26), 'suit', 5, 1, 0)
    mesh = c.box(16, 10, 27, 20) & (c.x >= np.minimum(22, 17 + (c.y - 10) * 1.5))
    c.paint(mesh, 'blue', 4, 1, 0)


@picture('p5a')
def turtle(c):
    c.paint(c.all(), 'gold', c.bevel(c.rows(16, 6, 25, 4)), 1, 0)
    shell = c.disc(15.5, 11.5, 13, 10.5) & ~c.box(9, 19, 22, 27)
    c.paint(shell, 'green', c.bevel(c.dome(15.5, 5, 14, 14, 7, 4)), 1, 0)
    c.paint(c.box(12, 20, 19, 23), 'gold', None, 0, None)


@picture('p5b')
def woven_stool(c):
    lid = c.diamond(15.5, 8, 7.8)
    c.paint(c.all(), 'wood', c.rows(12, 5, 25, 4), 1, 0)
    c.paint(lid, 'wood', 7, 1, 0)
    c.paint(c.diamond(15.5, 7.5, 5.5), 'red', 6, 2, None)


@picture('p5c')
def basket(c):
    """A box of wicker with two open sides."""
    lid = cube(c, 15.5, 7.5, 7.8, 'orange', 6, 5, 4, 2)
    c.paint(~lid & (c.x > 17) & ~c.rim, 'orange', 4, 2, None)
    c.paint(~lid & c.box(4, 12, 13, 22) & ~c.rim, 'orange', None, 1, None)
    c.paint(c.box(14, 13, 17, 26), 'gold', 6, 1, 0)


@picture('p5d')
def pool(c):
    """Four stone posts round a pool of green acid."""
    c.paint(c.all(), 'bone', c.bevel(c.rows(1, 6, 26, 4)), 1, 0)
    c.paint(c.box(6, 3, 25, 12) & c.dark & ~c.rim, 'green', None, c.dome(16, 11, 12, 9, 5, 3), None)
    c.paint(c.box(5, 12, 26, 21) & c.dark & ~c.rim & ~c.box(13, 13, 18, 27), 'green', None, 2, None)
