/* Things: the lists that give the order of drawing, and the collisions.
 *
 * A thing has a base (z) and a box around u and v. first[] leads from the
 * farthest thing to the nearest, by next. last[] and prev lead back. */
#include "rules.h"
#include "game/tunes.h"

thing_t *beside;
uint8_t way;

typedef struct {
    uint8_t u0, u1, v0, v1, base, top;
} box_t;

static box_t a, b;
uint8_t list_now;           /* the list of the last change */

static void box_of(const thing_t *t, box_t *x)
{
    uint8_t f = t->flags, n;

    x->base = t->z;
    if (f & F_CORNER) {
        if (f & F_WIDE) {
            x->u1 = t->u;
            x->u0 = t->u - 4;
        } else {
            x->u0 = t->u;
            x->u1 = t->u + 4;
        }
        if (f & F_SLAB) {
            x->v1 = t->v;
            x->v0 = t->v - 4;
        } else {
            x->v0 = t->v;
            x->v1 = t->v + 4;
        }
        x->top = t->z - 18;
        return;
    }
    x->top = t->z - 6;
    if (!(f & F_SLAB)) {
        n = 3 + (f & F_WIDE);
        x->u1 = t->u + n;
        x->u0 = t->u - n;
        x->v1 = t->v + n;
        x->v0 = t->v - n;
    } else if (!(f & F_WIDE)) {
        x->u1 = t->u + 4;
        x->u0 = t->u - 4;
        x->v1 = t->v + 1;
        x->v0 = t->v - 1;
    } else {
        x->u1 = t->u + 1;
        x->u0 = t->u - 1;
        x->v1 = t->v + 4;
        x->v0 = t->v - 4;
    }
}

/* The whole height of a thing of two pictures. */
static void box_whole(const thing_t *t)
{
    box_of(t, &a);
    if (t->flags & F_DOUBLE)
        a.top -= 6;
}

/* --- the order -------------------------------------------------------------*/

#define BEFORE  1       /* the new thing (a) is farther than the other (b) */
#define SURE    2       /* no later thing in the list can change that */

static uint8_t order(void)
{
    uint16_t n, m;

    if (b.v0 < a.v1 && a.v0 < b.v1) {
        if (b.u0 < a.u1 && a.u0 < b.u1)
            return b.top < a.top ? BEFORE | SURE : 0;
        if (b.top < a.base && a.top < b.base)
            return b.u0 < a.u0 ? BEFORE | SURE : 0;
        n = (uint16_t)a.top + a.u0;
        m = (uint16_t)b.top + b.u0;
        return n >= m ? BEFORE : 0;
    }
    if (b.u0 < a.u1 && a.u0 < b.u1) {
        if (b.top < a.base && a.top < b.base)
            return b.v0 < a.v0 ? BEFORE | SURE : 0;
        n = (uint16_t)b.top + b.v0;
        m = (uint16_t)a.top + a.v0;
        return n < m ? BEFORE : 0;
    }
    if (b.top < a.base && a.top < b.base)
        return (uint8_t)(a.v0 + a.u0) >= (uint8_t)(b.v0 + b.u0) ? BEFORE : 0;
    n = (uint8_t)(b.v0 + b.u0);
    m = (uint8_t)(a.v0 + a.u0);
    n += b.top;
    m += a.top;
    return n < m ? BEFORE : 0;
}

/* Puts t in a list, after `after` or later. */
static void put(thing_t *t, thing_t *after)
{
    thing_t *n;
    uint8_t r;

    for (n = after ? after->next : first[list_now]; n; n = n->next) {
        box_of(n, &b);
        r = order();
        if (!(r & BEFORE))
            after = n;
        else if (r & SURE)
            break;
    }
    t->prev = after;
    if (after) {
        t->next = after->next;
        after->next = t;
    } else {
        t->next = first[list_now];
        first[list_now] = t;
    }
    if (t->next)
        t->next->prev = t;
    else
        last[list_now] = t;
}

/* The upper picture of a double thing, which is its second thing. */
static void put_upper(thing_t *t)
{
    thing_t *s = t + 1;

    s->flags = t->flags;
    s->u = t->u;
    s->v = t->v;
    s->z = t->z - 6;
    s->pic = t->pic;
    box_of(s, &a);
    put(s, t);
}

void list_insert(thing_t *t, uint8_t list)
{
    list_now = list;
    box_of(t, &a);
    put(t, 0);
    if (t->flags & F_DOUBLE)
        put_upper(t);
}

void list_place(thing_t *t)
{
    uint8_t list = 0;

    box_of(t, &a);
    if (bounds[0].max_u < a.u1 || bounds[0].max_v < a.v1)
        list = 3;
    else if ((uint8_t)(bounds[0].min_u - 1) >= a.u0 || (uint8_t)(bounds[0].min_v - 1) >= a.v0)
        list = 4;
    list_insert(t, list);
}

/* The original changes the ends of the list that it used last. That is always
 * the list that has the thing. Here a search makes sure of it. */
static void unlink(thing_t *t)
{
    uint8_t n;

    for (n = 0; n != LISTS; ++n) {
        if (first[n] == t)
            first[n] = t->next;
        if (last[n] == t)
            last[n] = t->prev;
    }
    if (t->prev)
        t->prev->next = t->next;
    if (t->next)
        t->next->prev = t->prev;
}

void list_remove(thing_t *t)
{
    unlink(t);
    if (t->flags & F_DOUBLE)
        unlink(t + 1);
}

void list_again(thing_t *t)
{
    list_remove(t);
    list_place(t);
}

void list_clear(void)
{
    uint8_t n;

    for (n = 0; n != LISTS; ++n)
        first[n] = last[n] = 0;
    for (n = 0; n != THINGS; ++n)
        things[n].id = n;
    things_end = things + 2;
    list_now = 0;
}

/* --- collisions ------------------------------------------------------------*/

/* Does the box a overlap t in u and v? A corner has the box of its other
 * flags here. */
static uint8_t over(const thing_t *t)
{
    uint8_t f = t->flags, du, dv;

    if (!(f & F_SLAB))
        du = dv = 3 + (f & F_WIDE);
    else if (!(f & F_WIDE))
        du = 4, dv = 1;
    else
        du = 1, dv = 4;
    return (uint8_t)(t->u - du) < a.u1 && a.u0 < (uint8_t)(t->u + du) &&
           (uint8_t)(t->v - dv) < a.v1 && a.v0 < (uint8_t)(t->v + dv);
}

/* t came against o. side: not from above or below. */
static void touch(thing_t *t, thing_t *o, uint8_t side)
{
    if (t->kind & K_HERO) {
        if (!(o->flags & F_DEADLY))
            return;
        if (o->flags & F_TAKE) {
            o->anim = 8;
            o->flags = F_GHOST;
            o->act = (o->act & 0x80) | 0x12;
            item_take(o->pic);
            tune(TUNE_TAKE);
            return;
        }
        if (side && (o->kind & K_SOFT))
            return;
    } else {
        if (!(o->kind & K_HERO))
            return;
        if (!(t->flags & F_DEADLY) || (t->flags & F_TAKE))
            return;
        if (side && (t->kind & K_SOFT))
            return;
    }
    hero_dies();
}

/* The thing that has the state of both pictures. */
#define WHOLE(t) ((t)->kind & K_SECOND ? (t) - 1 : (t))

static uint8_t stands(thing_t *t, thing_t *o)
{
    thing_t *w = WHOLE(o);

    t->on = o;
    w->pushed &= ~0x20;
    t->pushed &= w->moved | 0xE0;
    touch(t, o, 0);
    return AT;
}

uint8_t thing_below(thing_t *t, uint8_t floor)
{
    uint8_t n = t->z - floor;
    thing_t *o;

    beside = 0;
    if (n == 0xFF) {
        t->on = 0;
        return NEAR;
    }
    if (n == 0) {
        t->on = 0;
        if (!(t->kind & K_HERO) || hero_list)
            return AT;
        if (room_floor == 6)
            hero_dies();
        else if (room_floor == 7) {
            leaving = 6;
            return FREE;
        }
        return AT;
    }
    box_whole(t);
    o = t->on;
    if (o && !(o->flags & F_GHOST) && (uint8_t)(o->z - 6) == a.base && over(o))
        return stands(t, o);
    for (o = last[0]; o; o = o->prev) {
        if (o->flags & F_GHOST)
            continue;
        n = o->z - 6;
        if (n == a.base) {
            if (over(o))
                return stands(t, o);
        } else if (n == (uint8_t)(a.base + 1) && !beside && over(o))
            beside = o;
    }
    if (hero_list) {
        n = hero.z - 12;
        if (n == a.base) {
            if (over(&hero))
                return stands(t, &hero);
        } else if (n == (uint8_t)(a.base + 1) && !beside && over(&hero)) {
            t->on = 0;
            return NEAR;
        }
    }
    t->on = 0;
    if (!beside)
        return FREE;
    if (!(WHOLE(beside)->moved & 0x10))
        t->pushed &= ~0x10;
    return NEAR;
}

uint8_t thing_above(thing_t *t)
{
    uint8_t close = 0;
    thing_t *o;

    box_whole(t);
    for (o = last[0]; o; o = o->prev) {
        if (o->flags & F_GHOST)
            continue;
        if (o->z == a.top) {
            if (over(o))
                goto hit;
        } else if (o->z == (uint8_t)(a.top - 1) && !close && over(o))
            close = 1;
    }
    if (hero_list) {
        o = &hero;
        if (o->z == a.top) {
            if (over(o))
                goto hit;
        } else if (o->z == (uint8_t)(a.top - 1) && !close && over(o))
            close = 1;
    }
    return close ? NEAR : FREE;
hit:
    o->pushed &= (t->moved | 0xE0) & 0xEF;
    touch(t, o, 0);
    return AT;
}

/* What the hero stands on and can put in the bag. */
thing_t *to_carry(thing_t *t)
{
    thing_t *o;

    box_whole(t);
    for (o = last[0]; o; o = o->prev)
        if ((o->flags & F_TAKE) && (o->z == (uint8_t)(a.base + 6) || o->z == (uint8_t)(a.base + 7)) && over(o))
            return o;
    return 0;
}

/* --- going sideways ---------------------------------------------------------
 *
 * Directions: 0 to less u, 2 to less v, 4 to more u, 6 to more v, and the odd
 * ones between their neighbours. */

#define OPEN    0
#define WALL    1
#define PASS    2           /* past the wall, through a door or an open side */

/* Where the hero is at a wall. u and v change places for directions 2 and 6. */
static uint8_t at_wall(uint8_t dir)
{
    bounds_t *r = &bounds[0];
    uint8_t edge, now, lo, hi, z, up = dir & 4, bit = 1 << (dir >> 1);
    uint8_t along_v = dir & 2;

    /* now: the side of the box that meets the wall. lo, hi: the other way. */
    if (along_v) {
        now = up ? a.v1 : a.v0;
        edge = up ? r->max_v : r->min_v;
        lo = a.u0, hi = a.u1;
    } else {
        now = up ? a.u1 : a.u0;
        edge = up ? r->max_u : r->min_u;
        lo = a.v0, hi = a.v1;
    }
    /* In a doorway of a side wall. */
    if (along_v ? r->max_u < hi || lo < r->min_u : r->max_v < hi || lo < r->min_v)
        return now == (up ? 0x2C : 0x24) ? WALL : OPEN;
    if (room_doors & bit) {
        z = door_z[3 - (dir >> 1)] - a.base;
        if (z < 3) {
            if (hi <= 0x2C && lo >= 0x24) {
                if (now != (uint8_t)(up ? edge + 4 : edge - 4))
                    return OPEN;
                leaving = (dir >> 1) + 1;
                return WALL;
            }
            if (hi <= 0x30 && lo >= 0x20 && now == edge) {
                if (along_v)
                    nudge = lo < 0x25 ? 0xFE : 0xFD;
                else
                    nudge = lo < 0x25 ? 0xF7 : 0xFB;
                return WALL;
            }
        }
        return now == edge ? WALL : OPEN;
    }
    if (now != edge)
        return OPEN;
    if (room_open & bit)
        leaving = (dir >> 1) + 1;
    return WALL;
}

static uint8_t wall(const thing_t *t, uint8_t dir)
{
    bounds_t *r = &bounds[0];

    if (t->kind & K_HERO)
        return at_wall(dir);
    switch (dir) {
    case 0:
        return a.u0 == r->min_u;
    case 2:
        return a.v0 == r->min_v;
    case 4:
        return a.u1 == r->max_u;
    }
    return a.v1 == r->max_v;
}

#define MISS    0
#define HIT     1
#define STOP    2           /* and nothing later in the list can be hit */

/* Is o right beside the box a in direction dir? */
static uint8_t meets(const thing_t *o, uint8_t dir)
{
    uint8_t du, dv, f = o->flags, n;

    if (!(f & F_SLAB))
        du = dv = 3 + (f & F_WIDE);
    else if (!(f & F_WIDE))
        du = 4, dv = 1;
    else
        du = 1, dv = 4;
    if (!(dir & 4)) {
        n = a.u0 - du;
        if (!(dir & 2)) {
            if (n < o->u)
                return MISS;
            if (n != o->u)
                goto past_v0;
            if ((uint8_t)(o->v - dv) >= a.v1 || (uint8_t)(a.v0 - dv) >= o->v)
                return MISS;
        } else {
            if (n >= o->u)
                goto past_v0;
            if ((uint8_t)(o->u - du) >= a.u1 || (uint8_t)(a.v0 - dv) != o->v)
                return MISS;
        }
        goto heights;
past_v0:
        if ((uint8_t)(a.v0 - dv) < o->v || (uint8_t)(o->z + 6) >= a.base)
            return MISS;
        return STOP;
    }
    n = o->u - du;
    if (!(dir & 2)) {
        if (n < a.u1)
            return MISS;
        if (n != a.u1)
            goto past_v1;
        if ((uint8_t)(o->v - dv) >= a.v1 || (uint8_t)(a.v0 - dv) >= o->v)
            return MISS;
    } else {
        if (n >= a.u1)
            goto past_v1;
        if ((uint8_t)(a.u0 - du) >= o->u || (uint8_t)(o->v - dv) != a.v1)
            return MISS;
    }
heights:
    return a.top < o->z && (uint8_t)(o->z - 6) < a.base ? HIT : MISS;
past_v1:
    if ((uint8_t)(o->v - dv) < a.v1 || (uint8_t)(o->z - 6) < a.base)
        return MISS;
    return STOP;
}

static const uint8_t push_bits[4] = { 0xFD, 0xFB, 0xFE, 0xF7 };

static uint8_t blocked_1(thing_t *t, uint8_t dir)
{
    thing_t *o;
    uint8_t r;

    if (wall(t, dir))
        return 1;
    for (o = dir & 4 ? last[0] : first[0]; o; o = dir & 4 ? o->prev : o->next) {
        r = meets(o, dir);
        if (r == HIT)
            goto hit;
        if (r == STOP)
            break;
    }
    if ((t->kind & K_HERO) || !hero_list)
        return 0;
    o = &hero;
    if (meets(o, dir) != HIT)
        return 0;
hit:
    WHOLE(o)->pushed &= push_bits[dir >> 1];
    touch(t, o, 1);
    return 1;
}

uint8_t blocked(thing_t *t, uint8_t dir)
{
    uint8_t one, two, d;

    box_whole(t);
    way = dir;
    if (!(dir & 1))
        return blocked_1(t, dir);
    /* First along u, then along v. */
    if (dir == 1 || dir == 7)
        one = 0, d = 0xFF;
    else
        one = 4, d = 1;
    two = dir < 4 ? 2 : 6;
    if (blocked_1(t, one)) {
        way = two;
        return blocked_1(t, two);
    }
    a.u0 += d;
    a.u1 += d;
    if (blocked_1(t, two))
        way = one;
    return 0;
}

void thing_step(thing_t *t, uint8_t dir)
{
    const uint8_t *s = ORIG(0x7D4E) + dir + dir + dir;

    t->u += s[0];
    t->v += s[1];
    t->moved = (t->moved & 0xF0) | (s[2] & 0x0F);
}
