/* A room, from the packed bits of the original.
 *
 * 0x5BD0 has the rooms and 0x5B00 the groups of things that rooms share. An
 * entry is its length, its number and its bits. docs/map.md has the format. */
#include "rules.h"


static const uint8_t *bits_at;
static uint8_t bits_now, bits_left;
static uint8_t door_pic;

static uint8_t offsets[8][3], *offset;      /* of the groups inside groups */
static uint8_t base_u, base_v;              /* of a room seen from another */
static uint8_t type_flags;
static thing_t model;

static uint8_t bits(uint8_t n)
{
    uint8_t r = 0;

    do {
        if (!bits_left) {
            bits_now = *++bits_at;
            bits_left = 8;
        }
        --bits_left;
        r = r << 1 | bits_now >> 7;
        bits_now <<= 1;
    } while (--n);
    return r;
}

/* Goes to the bits of a room. Returns the byte in the table before them, or
 * 0 when there is no such room. */
static const uint8_t *room_find(uint16_t id, uint8_t *n)
{
    const uint8_t *p = ORIG(0x5BD0);

    for (*n = 0; *p; p += *p + 1, ++*n)
        if (p[1] == id >> 8 && (p[2] & 0xF0) == (id & 0xF0)) {
            bits_at = p + 1;
            bits_left = 0;
            bits(4);
            return p;
        }
    return 0;
}

#ifdef HOST
uint8_t room_there(uint16_t id)
{
    uint8_t n;

    return room_find(id, &n) != 0;
}
#endif

static void group_find(uint8_t id)
{
    const uint8_t *p = ORIG(0x5B00);

    while (p[1] != id)
        p += *p + 1;
    bits_at = p + 1;
    bits_left = 0;
}

/* --- where things are on the screen ----------------------------------------*/

/* A thing that is outside the picture is not made. */
static uint8_t shows(const thing_t *t)
{
    view_t w;

    project(t, &w);
    return w.x0 < 0xC0 && 0x40 < w.x1 && w.y0 < 0xFF && 0 < w.y1;
}

static void add(void)
{
    thing_t *t = things_end;
    uint8_t n;

    if (!shows(&model))
        return;
    n = t->id;
    *t = model;
    t->id = n;
    ++things_end;
    if (t->flags & F_DOUBLE) {
        t[1] = model;
        t[1].id = n + 1;
        t[1].kind |= K_SECOND;
        t[1].act = 0;
        ++things_end;
    }
    if (list_now == 1 || list_now == 2)
        list_insert(t, list_now);
    else
        list_place(t);
}

/* --- doors and open sides --------------------------------------------------*/

/* One half of a door, and the block under it when it is raised. */
static void door_half(void)
{
    uint8_t z = model.z, f = model.flags & 0x30;

    add();
    if (f == 0x10 || f == 0x20)
        return;
    model.flags = (f & 0x10) | 1;
    if (z == 0xC0)
        return;
    model.z = z + 6;
    model.pic = 0x50;
    add();
    model.z = z;
}

/* One side of the room. One place is fixed, and the halves are at both ends of
 * the doorway along the other. */
static void side(uint8_t *along, uint8_t base, const uint8_t *flags, uint8_t *z)
{
    uint8_t n = bits(3), pic = door_pic;

    base = (base << 3) + 0x24;
    room_open = room_open << 1 | (n == 1);
    room_doors = room_doors << 1 | (n > 1);
    if (n < 2)
        return;
    *z = model.z = (9 - n) * 6 + 0x96;
    *along = base;
    model.flags = flags[0];
    model.pic = pic;
    door_half();
    *along = base + 8;
    model.flags = flags[1];
    model.pic = pic + 1;
    door_half();
}

static void sides(const bounds_t *r, uint8_t *z)
{
    const uint8_t *f = ORIG(0x6A31);

    door_pic = bits(3) << 1;
    model.v = r->max_v + 4;
    side(&model.u, base_u, f, z);
    model.u = r->max_u + 4;
    side(&model.v, base_v, f + 2, z + 1);
    model.v = r->min_v - 4;
    side(&model.u, base_u, f + 4, z + 2);
    model.u = r->min_u - 4;
    side(&model.v, base_v, f + 6, z + 3);
}

/* --- the things ------------------------------------------------------------*/

static void type_set(uint8_t type)
{
    thing_t *m = &model;
    const uint8_t *p = ORIG(0x764C) + type + type + type;
    uint8_t n = *p++;

    m->anim = 0;
    m->pic = n;
    if (n & 0x80) {
        m->anim = n << 3;
        animate(m);
    }
    m->act = *p++;
    n = *p;
    type_flags = n & 0x7F;
    m->kind = 0;
    if (n & 0x80)
        m->kind = K_SOFT;
}

static void mirror_set(uint8_t mirror)
{
    uint8_t f = type_flags ^ (mirror ? F_MIRROR : 0);

    model.dir = 2;
    if (f & F_MIRROR) {
        if (f & F_SLAB)
            f ^= F_WIDE;
        model.dir = 0;
    }
    model.flags = f;
}

void place_set(thing_t *t, uint8_t u, uint8_t v, uint8_t z, const uint8_t *from)
{
    u += from[0];
    v += from[1];
    t->u = (uint8_t)(u << 3 | u >> 5) + 12;
    t->v = (uint8_t)(v << 3 | v >> 5) + 12;
    t->z = (uint8_t)(z + from[2]) * 6 + 0x96;
}

#define SIGNED3(n)  ((n) & 4 ? (n) | 0xF8 : (n))

static void things_make(void)
{
    uint8_t type, how, each, all, u, v, z;
    const uint8_t *at;
    uint8_t now, left;

    for (;;) {
        type = bits(8);
        if (type == 0xFF)
            return;
        if (type >= 0xC0) {
            u = bits(3);
            v = bits(3);
            z = bits(3);
            offset[3] = SIGNED3(u) + offset[0];
            offset[4] = SIGNED3(v) + offset[1];
            offset[5] = z - 7 + offset[2];
            offset += 3;
            at = bits_at;
            now = bits_now;
            left = bits_left;
            group_find(type);
            things_make();
            bits_at = at;
            bits_now = now;
            bits_left = left;
            offset -= 3;
            continue;
        }
        type_set(type);
        /* One thing, or a row that ends with a place of its own. */
        how = bits(2);
        all = 0;
        if (how & 2)
            all = bits(1);
        else
            how = 1;
        each = how & 2;
        do {
            mirror_set(each ? all : bits(1));
            u = bits(3);
            v = bits(3);
            z = bits(3);
            place_set(&model, u, v, z, offset);
            if ((how & 1) && u == 7 && v == 7 && z == 0)
                break;
            add();
        } while (how & 1);
    }
}

void item_make(uint8_t u, uint8_t v, uint8_t z, uint8_t pic, uint8_t flags, uint8_t act)
{
    model.pic = pic;
    model.anim = 0;
    place_set(&model, u, v, z, offset);
    model.act = act;
    model.flags = flags;
    add();
}

/* The parts of the Batcraft that are found, where the game starts. */
void pieces_make(void)
{
    const uint8_t *p = ORIG(0x7A47);
    uint8_t n = parts << 1 | 1;

    model.act = 0;
    model.flags = 0;
    do {
        model.u = p[0];
        model.v = p[1];
        model.z = p[2];
        model.pic = p[3];
        p += 4;
        if (n & 0x80)
            add();
        n <<= 1;
    } while (n);
}

/* --- a room, or the part of it that shows from the next --------------------*/

static uint8_t room_shape_now;

static void room_read(uint16_t id, bounds_t *r, uint8_t *z, uint8_t from_u, uint8_t from_v)
{
    const uint8_t *shape;
    uint8_t n;

    room_find(id, &n);
    visited[n >> 3] |= 1 << (n & 7);
    offset = offsets[0];
    offset[2] = 0;
    room_shape_now = bits(3);
    shape = ORIG(0x6A4D) + (room_shape_now << 2);
    r->min_u = shape[0];
    r->min_v = shape[1];
    base_u = base_v = 0;
    if (from_u) {
        base_u = (uint8_t)(from_u - shape[0]) >> 3;
        r->min_u = from_u;
    }
    if (from_v) {
        base_v = (uint8_t)(from_v - shape[1]) >> 3;
        r->min_v = from_v;
    }
    r->max_u = (base_u << 3) + shape[2];
    r->max_v = (base_v << 3) + shape[3];
    offset[0] = base_u;
    offset[1] = base_v;
    room_colour = bits(3);
    room_wall = bits(3);
    sides(r, z);
    room_floor = bits(3);
    things_make();
    items_place(id);
}

/* --- the walls -------------------------------------------------------------
 *
 * columns[] has the panels from the left edge of the screen to the right, each
 * 16 pixels wide. The far corner is where max_u and max_v meet. */

/* The wall of the side with max_v goes left from the corner, that with max_u
 * goes right. */
static void wall_make(const bounds_t *r, uint8_t right)
{
    uint8_t bit = right ? 4 : 8, side = right ? 0x80 : 0;
    uint8_t n, y, at, door = 0xFF, panel, skip;

    if (room_open & bit)
        return;
    at = (uint8_t)(r->max_u - r->max_v + 0x80) >> 3;
    if (!right)
        at = (at - 1) & 0x7F;
    y = 7 - r->max_u - r->max_v;
    n = (right ? r->max_v - r->min_v : r->max_u - r->min_u) >> 4;
    bits_at = ORIG(0x787F) + (room_wall << 3);
    bits_left = 0;
    skip = n == 4 ? 1 : n == 3 ? 15 : n == 2 ? 25 : 31;
    if (room_doors & bit) {
        skip += n + n;
        door = n;
    }
    do
        panel = bits(2);
    while (--skip);
    n += n;
    do {
        if (!--door) {
            columns[at].panel = side | 4;
            columns[at].y = door_raise ? y : y - 16;
            at += right ? 1 : 0xFF;
            columns[at].panel = side | 4;
            columns[at].y = door_raise ? y + 8 : y - 8;
            at += right ? 1 : 0xFF;
            y += 16;
            door = 0xFF;
            --n;
        } else {
            columns[at].panel = side | panel;
            columns[at].y = y;
            y += 8;
            at += right ? 1 : 0xFF;
            panel = bits(2);
        }
    } while (--n);
    if (at >= 32 || columns[at].y)
        return;
    columns[at].panel = side | 5;
    columns[at].y = y - 16;
}

/* The post at the end of a wall goes when no door is beside it. */
static void post_drop(column_t *c)
{
    if ((c->panel & 5) == 5)
        c->y = c->panel = 0;
}

static void corner_set(void)
{
    uint8_t u = bounds[0].min_u, v = bounds[0].min_v;
    column_t *c;

    if (room_doors & 2)
        v -= 4;
    if (room_doors & 1)
        u -= 4;
    corner_x = u - v + 0x80;
    corner_y = 0xFC - u - v;
    if (!(room_doors & 1)) {
        for (c = columns; !c->y; ++c)
            ;
        post_drop(c);
    }
    if (!(room_doors & 2)) {
        for (c = columns + 31; !c->y; --c)
            ;
        post_drop(c);
    }
}

/* --- all of it -------------------------------------------------------------*/

void room_build(void)
{
    uint8_t z[4], n, open, doors;
    const uint8_t *p;

    list_clear();
    for (n = 0; n != 32; ++n)
        columns[n].y = columns[n].panel = 0;
    z[0] = z[1] = z[2] = z[3] = 0xC0;
    room_read(room, &bounds[0], z, 0, 0);
    room_shape = room_shape_now;
    for (n = 0; n != 4; ++n)
        door_z[n] = z[n];
    door_raise = 0xC0 - (z[0] < z[1] ? z[0] : z[1]);

    /* The room above, one lower in the last digit, has no floor? */
    p = room_find((room & 0xFF00) | (uint8_t)(((uint8_t)room - 1) & 0xF0), &n);
    room_above = p && (p[5] & 0x0E) != 0x0E;

    wall_make(&bounds[0], 0);
    wall_make(&bounds[0], 1);
    open = room_open & 0x0F;
    doors = room_doors & 0x0F;
    if (open & 8) {
        list_now = 1;
        room_read((room & 0xF0FF) | ((room + 0x100) & 0x0F00), &bounds[1], z, 0, bounds[0].max_v);
        wall_make(&bounds[1], 0);
        wall_make(&bounds[1], 1);
    }
    if (open & 4) {
        list_now = 2;
        room_read((room & 0x0FFF) | ((room + 0x1000) & 0xF000), &bounds[2], z, bounds[0].max_u, 0);
        wall_make(&bounds[2], 0);
        wall_make(&bounds[2], 1);
    }
    room_open = open;
    room_doors = doors;
    list_now = 0;
    corner_set();
}

void model_reset(void)
{
    static const thing_t none = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF, 0, 0, 0, 0, 0 };

    model = none;
}
