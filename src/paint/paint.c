/* The room from the back to the front, as the original draws it. */
#include "paint.h"
#include "disk/pics.h"

#define X(x)    (((int16_t)(x) - 0x40) * 2)
#define Y(y)    ((int16_t)(y) - 0x48)

#define FLOOR_NONE  7

area_t clip;
blit_t blit;

/* --- the background --------------------------------------------------------*/

static void piece(uint16_t pic, int16_t y, uint8_t rows)
{
    if (y >= (int16_t)clip.y1 || y + rows <= (int16_t)clip.y0)
        return;
    blit.pic = pic;
    blit.y = y;
    blit.rows = rows;
    blit_run();
}

/* The masonry under a raised door, from its foot at y up. */
static void post(int16_t y)
{
    uint8_t n = door_raise;

    if (!n)
        return;
    y -= 8;
    piece(PIC_WALL_POST_LOW, y, 8);
    while (n -= 6) {
        y -= 12;
        piece(PIC_WALL_POST_MID, y, 12);
    }
    piece(PIC_WALL_POST_TOP, y - 18, 18);
}

#ifndef MONO
/* The foot of a wall panel goes up by one row for two pixels. The floor shows
 * in the triangle under it, 8 rows high. The original has black there. */
static void foot(int16_t y, uint8_t top, uint8_t right)
{
    int16_t x0 = clip.x0, x1 = clip.x1, x = blit.x;
    uint8_t r;

    blit.mirror = 0;
    blit.top = top;
    for (r = 0; r != 8; ++r) {
        if (right)
            clip.x1 = x1 < x + 2 + r + r ? x1 : x + 2 + r + r;
        else
            clip.x0 = x0 > x + 14 - r - r ? x0 : x + 14 - r - r;
        piece(PIC_FLOOR_F0 + room_floor, y - 8 + r, 1);
        ++blit.top;
    }
    clip.x0 = x0;
    clip.x1 = x1;
    blit.top = 0;
}
#endif

static void column_paint(uint8_t n)
{
    const column_t *c = &columns[n];
    int16_t y, edge;
    uint8_t x8 = n << 3, top, floor, pic;

    if (!c->y)
        return;
    y = Y(c->y);
    blit.x = ((int16_t)n - 8) << 4;
    blit.top = 0;
    blit.cut = 0xFF;
    top = c->panel & 0x80 ? 8 : 0;
    floor = (c->panel & 5) == 5 ? FLOOR_NONE : room_floor;
#ifndef MONO
    if (floor != FLOOR_NONE)
        foot(y, top ^ 8, top);
#endif
    blit.mirror = c->panel & 0x80;
    if (!(c->panel & 4))
        piece(PIC_WALL_W00 + (ORIG_WORD(0x7870 + (room_wall << 1)) - 0xA850) / 112 + (c->panel & 3), y - 56, 56);
    else if (!(c->panel & 1))
        post(y);

    /* The floor down to the front edge, which is 11 rows high. */
    if ((uint8_t)(x8 + 4) < corner_x) {
        edge = (uint8_t)(corner_y + x8 + 8 - corner_x);
        pic = PIC_FLOOR_EDGE_LEFT;
    } else {
        edge = (uint8_t)(corner_y + corner_x - x8);
        pic = x8 + 4 == corner_x ? PIC_FLOOR_EDGE_CORNER : PIC_FLOOR_EDGE_RIGHT;
    }
    edge = Y(edge);
    blit.mirror = 0;
    if (floor != FLOOR_NONE) {
        blit.top = top;
        for (; y + 16 <= edge; y += 16)
            piece(PIC_FLOOR_F0 + floor, y, 16);
        if (y < edge)
            piece(PIC_FLOOR_F0 + floor, y, (uint8_t)(edge - y));
    }
    /* Four rows of floor show over the edge, also at an open end. They do not
     * always join with the floor, as in the original. */
    if (room_floor != FLOOR_NONE && pic != PIC_FLOOR_EDGE_CORNER) {
        if (pic == PIC_FLOOR_EDGE_LEFT)
            blit.top = room_doors & 1 ? 13 : 5;
        else
            blit.top = room_doors & 2 ? 5 : 13;
        piece(PIC_FLOOR_F0 + room_floor, edge, 4);
    }
    blit.top = 0;
    piece(pic, edge, 11);
}

/* --- the things ------------------------------------------------------------*/

void blit_thing(const thing_t *t)
{
    view_t w;
    uint8_t p = t->pic & 0x7F, mirror = (t->pic & 0x80) ^ (t->flags & F_MIRROR ? 0x80 : 0);

    project(t, &w);
    blit.x = X(w.x0);
    blit.y = Y(w.y0);
    blit.mirror = mirror;
    blit.top = 0;
    blit.cut = 0xFF;
    if (p < 0x10) {
        blit.pic = PIC_DOOR_P00 + p;
        blit.rows = 56;
        /* The foot of the nearer half goes behind the wall. */
        if ((t->flags & 3) == 3 && room_shape != (mirror ? 3 : 6)) {
            p = door_raise * 2 + 8;
            blit.cut = p < 56 ? p : 56;
        }
    } else if (p < 0x30) {
        blit.pic = PIC_THING_P10 + p - 0x10;
        blit.rows = 16;
        if (!(t->kind & K_SECOND))
            blit.top = 16;
        if (p == 0x17 && blink)
            blit.pic = PIC_THING_BLINK;
    } else if (p < 0x50) {
        blit.pic = PIC_THING_P30 + p - 0x30;
        blit.rows = 24;
    } else {
        blit.pic = PIC_THING_P50 + p - 0x50;
        blit.rows = 28;
    }
}

void room_paint(const area_t *a)
{
    static const uint8_t order[LISTS] = { 1, 2, 3, 0, 4 };
    uint8_t n;
    thing_t *t;

    clip = *a;
    blit_clear();
    for (n = 8 + (clip.x0 >> 4); n < 8 + ((clip.x1 + 15) >> 4); ++n)
        column_paint(n);
    for (n = 0; n != LISTS; ++n)
        for (t = first[order[n]]; t; t = t->next) {
            if (is_mover(t))
                continue;
            blit_thing(t);
            if (blit.y < (int16_t)clip.y1 && blit.y + blit.rows > (int16_t)clip.y0 && blit.x < clip.x1 && blit.x + 32 > clip.x0)
                blit_run();
        }
}
