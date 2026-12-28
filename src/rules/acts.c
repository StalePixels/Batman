/* What each kind of thing does in a pass, by its number `act`. */
#include "rules.h"
#include "game/tunes.h"

uint8_t pass_bit;

static thing_t *me;
static uint8_t moved_before;    /* what `moved` was in the last pass */
static uint8_t placed;          /* it moved or looks different: finish() must act */
static uint8_t end_of_way;      /* NO_DIR when it went on, else it must turn */
static uint8_t lift_wait;

/* The direction of the keys or bits that are 0: 0xFF for none. */
uint8_t keys_dir(uint8_t keys)
{
    return ORIG(0x7D2E)[keys & 15];
}

uint8_t animate(thing_t *t)
{
    uint8_t c = t->anim, n, pic;
    const uint8_t *p;

    if (c < 8)
        return 0;
    p = ORIG(ORIG_WORD(0x75A4 + ((c >> 3) - 1) * 2));
    n = (c + 1) & 7;
    pic = p[n];
    if (!pic) {
        n = 0;
        pic = p[0];
    }
    t->pic = pic;
    t->anim = (c & 0xF8) | n;
    return 1;
}

void acts_first(void)
{
    lift_wait = 0;
}

/* --- the parts of a pass ---------------------------------------------------*/

static void finish(void)
{
    me->pushed = 0xFF;
    if (placed)
        list_again(me);
}

/* The next picture, facing the way it goes. */
static void look(void)
{
    uint8_t d = me->dir, n = me->anim;

    if (d & 2)
        me->flags &= ~F_MIRROR;
    else
        me->flags |= F_MIRROR;
    if (n && (d & 4) << 1 != (n & 8))
        me->anim = (n & 0xF0) | (d & 4) << 1;
    if (animate(me))
        placed = 1;
}

/* Goes the way of its keys and of what pushes it. */
static void go(uint8_t keys)
{
    uint8_t d;

    end_of_way = NO_DIR;
    keys &= me->pushed;
    if (keys == 0xFF)
        return;
    d = keys_dir(keys);
    if (d == NO_DIR)
        return;
    end_of_way = d;
    if (blocked(me, d)) {
        if (moved_before != 0xFF)
            tune(TUNE_BUMP);
        return;
    }
    if (way == d)
        end_of_way = NO_DIR;
    placed = 1;
    thing_step(me, way);
}

static uint8_t rise(void)
{
    uint8_t r = thing_above(me);

    me->moved &= ~0x10;
    if (r == AT)
        return 0;
    placed = 1;
    --me->z;
    return 1;
}

static uint8_t sink(void)
{
    uint8_t r = thing_below(me, 0xC0);

    if (r == AT) {
        if (me->pushed & 0x10)
            return 0;
        return rise();
    }
    if (r == NEAR && !(me->pushed & 0x10)) {
        me->moved &= ~0x10;
        return 1;
    }
    placed = 1;
    me->moved &= ~0x20;
    ++me->z;
    if (r == FREE)
        ++me->z;
    return 1;
}

/* Falls, or goes up with what is under it. Returns 1 when it did. */
static uint8_t fall(void)
{
    return me->pushed & 0x10 ? sink() : rise();
}

/* Goes on the way it faces. */
static void go_on(void)
{
    static const uint8_t keys[8] = { 0xFD, 0xF9, 0xFB, 0xFA, 0xFE, 0xF6, 0xF7, 0xF5 };

    /* A chaser can have no direction. The original then reads a byte of its
     * own code as keys. */
    go(me->dir == NO_DIR ? 0xE6 : keys[me->dir]);
}

/* --- new directions --------------------------------------------------------*/

#define TURN_LEFT       0
#define TURN_RIGHT      1
#define TURN_BACK       2
#define TURN_STRAIGHT   3       /* any along u or v */
#define TURN_SLANT      4       /* any other */
#define TURN_ANY        5
#define TURN_CHASE      6       /* along the shorter way to the hero */
#define TURN_NEAR       7       /* straight to him */

/* Puts the two bits of one way in keys, and how far it is. */
static uint8_t toward(uint8_t keys, uint8_t a, uint8_t b, uint8_t *away)
{
    if (a == b) {
        *away = 0;
        return keys << 2 | 3;
    }
    if (a > b) {
        *away = a - b;
        return keys << 2 | 1;
    }
    *away = b - a;
    return keys << 2 | 2;
}

static void turn(uint8_t how)
{
    uint8_t d, keys, du, dv;

    if (how <= TURN_BACK) {
        me->dir = (me->dir + (how == TURN_LEFT ? -2 : how == TURN_RIGHT ? 2 : 4)) & 7;
    } else if (how <= TURN_ANY) {
        do {
            d = chance();
            if (how == TURN_ANY)
                d &= 7;
            else {
                d &= 6;
                if (how == TURN_SLANT)
                    d |= 1;
            }
        } while (d == me->dir);
        me->dir = d;
    } else {
        keys = toward(0xFF, hero.v, me->v, &dv);
        keys = toward(keys, me->u, hero.u, &du);
        if (how == TURN_CHASE) {
            if (dv < du)
                d = dv, dv = 0xF3;
            else
                d = du, dv = 0xFC;
            if (!d)
                dv ^= 15;
            keys |= dv;
        }
        me->dir = keys_dir(keys);
    }
}

/* --- the kinds of behaviour ------------------------------------------------*/

/* Goes on, and turns when it cannot. */
static void walk(uint8_t how, uint8_t falls)
{
    look();
    if (falls && fall())
        go(0xFF);
    else
        go_on();
    if (end_of_way != NO_DIR)
        turn(how);
    finish();
}

/* Turns, then goes on. */
static void turn_walk(uint8_t how)
{
    fall();
    turn(how);
    look();
    go_on();
    finish();
}

/* Turns now and then. */
static void wander(uint8_t how)
{
    if (chance() & 15)
        walk(how, 1);
    else
        turn_walk(how);
}

void thing_take_away(thing_t *t)
{
    list_remove(t);
    t->flags |= F_GHOST;
    t->act = (t->act & 0x7F) | pass_bit;
}

static void vanish(void)
{
    me->flags = F_GHOST;
    placed = 1;
    animate(me);
    if (me->anim & 7)
        finish();
    else
        thing_take_away(me);
}

static void crumble(uint8_t not_by)
{
    if ((me->pushed | not_by) == 0xFF)
        return;
    tune(TUNE_CRUMBLE);
    me->act = (me->act & 0x80) | 0x12;
    me->anim = 8;
    vanish();
}

/* Slides on after a push until something is in the way. */
static void slide(void)
{
    uint8_t d;

    if (moved_before == 0xFF && me->pushed == 0xFF) {
        fall();
        go(0xFF);
        finish();
        me->moved = 0xFF;
        return;
    }
    fall();
    d = keys_dir(moved_before & me->pushed);
    if (d != NO_DIR) {
        if (blocked(me, d)) {
            tune(TUNE_BUMP);
        } else {
            placed = 1;
            d = way;
            thing_step(me, d);
            if (!blocked(me, d))
                thing_step(me, way);
        }
    }
    finish();
}

/* Stops everything in the room. */
static void stop_all(void)
{
    thing_t *t;

    if ((me->pushed | 0xC0) == 0xFF)
        return;
    tune(TUNE_SWITCH);
    for (t = last[0]; t; t = t->prev)
        t->act = 0;
    placed = 1;
    me->flags ^= F_MIRROR;
    finish();
}

/* param: bits 7 to 4 the highest place, 2 to 0 the lowest, bit 3 goes up */
static void lift(void)
{
    uint8_t n = me->param, r;

    look();
    if (n & 8) {
        if ((uint8_t)(0xC0 - (n >> 4) * 6) >= me->z)
            goto wait;
        r = thing_above(me);
        me->moved &= ~0x10;
        if (r == AT)
            return;
        --me->z;
    } else {
        if ((uint8_t)(0xBF - (n & 7) * 6) < me->z)
            goto wait;
        if (thing_below(me, 0xC0) == AT)
            return;
        me->moved &= ~0x20;
        ++me->z;
    }
    placed = 1;
    finish();
    return;
wait:
    if (!lift_wait)
        lift_wait = 2;
    if (!--lift_wait)
        me->param = n ^ 8;
}

static void lift_start(uint8_t range)
{
    me->param = range;
    me->act = 0x11;
}

static void belt(uint8_t way_bits)
{
    me->moved = way_bits;
    me->act = 0;
}

static void run(void)
{
    uint8_t n = me->act & 0x7F;

    placed = 0;
    moved_before = me->moved;
    me->moved = 0xFF;
    switch (n) {
    case 0x01:
        fall();
        go(0xFF);
        finish();
        break;
    case 0x02: belt(0xFE); break;
    case 0x03: belt(0xFD); break;
    case 0x04: belt(0xF7); break;
    case 0x05: belt(0xFB); break;
    case 0x06: walk(TURN_BACK, 1); break;
    case 0x07: walk(TURN_LEFT, 1); break;
    case 0x08: walk(TURN_RIGHT, 1); break;
    case 0x09: wander(TURN_SLANT); break;
    case 0x0A: slide(); break;
    case 0x0B: walk(TURN_ANY, 1); break;
    case 0x0C: wander(TURN_ANY); break;
    case 0x0D: wander(TURN_STRAIGHT); break;
    case 0x0E: turn_walk(TURN_NEAR); break;
    case 0x0F: stop_all(); break;
    case 0x10: turn_walk(TURN_CHASE); break;
    case 0x11: lift(); break;
    case 0x12: vanish(); break;
    case 0x13: lift_start(0x60); break;
    case 0x14: lift_start(0x10); break;
    case 0x15:
        if (!(me->pushed & 0x20)) {
            sink();
            finish();
        }
        break;
    case 0x16: crumble(0xCF); break;
    case 0x17: walk(TURN_LEFT, 0); break;
    case 0x18: walk(TURN_BACK, 0); break;
    case 0x19: lift_start(0x90); break;
    case 0x1A: lift_start(0x30); break;
    case 0x1B: crumble(0xC0); break;
    }
}

/* From the nearest thing to the farthest. */
void things_run(void)
{
    thing_t *next;

    pass_bit ^= 0x80;
    for (me = last[0]; me; me = next) {
        next = me->prev;
        if ((me->act ^ pass_bit) & 0x80) {
            me->act ^= 0x80;
            if (me->act & 0x7F)
                run();
        }
    }
}
