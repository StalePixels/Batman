/* Pictures to the hidden screen, and from there to the visible one. */
#include <stdint.h>
#include <string.h>

#include "inside.h"
#include "dma/dma.h"
#include "mem/mem.h"

#define CLEAR 227

where_t pics[PIC_COUNT];

void pics_find(void)
{
    pic_t p;
    uint8_t n;

    for (n = 0; n != PIC_LOADING_SCREEN; ++n) {
        pic_get(n, &p);
        pics[n].page = p.page;
        pics[n].at = (const uint8_t *)p.off;
        pics[n].w = p.w;
        pics[n].h = p.h;
    }
}

uint8_t *back_at(uint8_t x, uint8_t y)
{
    ZXN_WRITE_MMU1(PAGE_BACK + (y >> 5));
    return (uint8_t *)(0x2000 | (uint16_t)(y & 31) << 8 | x);
}

/* --- rows of pixels --------------------------------------------------------*/

static const uint8_t *row_from;
static uint8_t *row_to;
static uint8_t row_n, row_count;
static int16_t row_step;

/* row_count rows of row_n pixels. Index 227 leaves what is there. */
static void rows_copy(void) __naked __preserves_regs(iyl,iyh)
{
/* for (; row_count; --row_count) {
 *     for (n = 0; n != row_n; ++n)
 *         if (row_from[n] != CLEAR)
 *             row_to[n] = row_from[n];
 *     row_from += row_n + row_step;
 *     row_to += 256;
 * } */
__asm
    ld hl,(_row_from)
    ld de,(_row_to)
rows_copy_1:
    push de
    ld a,(_row_n)
    ld c,a
    ld b,0
    ld a,227
    ldirx
    ld de,(_row_step)
    add hl,de
    pop de
    inc d
    ld a,(_row_count)
    dec a
    ld (_row_count),a
    jr nz,rows_copy_1
    ret
__endasm;
}

/* The same from right to left: row_from is the last pixel of the row. */
static void rows_mirror(void) __naked __preserves_regs(iyl,iyh)
{
/* for (; row_count; --row_count) {
 *     for (n = 0; n != row_n; ++n)
 *         if (row_from[-n] != CLEAR)
 *             row_to[n] = row_from[-n];
 *     row_from += row_step - row_n;
 *     row_to += 256;
 * } */
__asm
    ld hl,(_row_from)
    ld de,(_row_to)
rows_mirror_1:
    push de
    ld a,(_row_n)
    ld c,a
    ld b,0
    ld a,227
    lddrx
    ld de,(_row_step)
    add hl,de
    pop de
    inc d
    ld a,(_row_count)
    dec a
    ld (_row_count),a
    jr nz,rows_mirror_1
    ret
__endasm;
}

/* --- pictures --------------------------------------------------------------*/

/* One row of a door's foot: it has no pixels in columns from to 7. */
static void door_row(uint8_t y)
{
    uint8_t row = blit.top + y - blit.cut, w = pics[blit.pic].w, x, sx, from, v;
    int16_t at = blit.y + y;
    const uint8_t *s;
    uint8_t *to;

    if (at < (int16_t)clip.y0 || at >= (int16_t)clip.y1)
        return;
    from = row > 2 ? 0 : 6 - row - row;
    s = pics[blit.pic].at + (uint16_t)(blit.top + y) * w;
    to = back_at(0, (uint8_t)at);
    for (x = 0; x != w; ++x) {
        sx = blit.mirror ? w - 1 - x : x;
        if (sx >= from && sx < 8)
            continue;
        at = blit.x + x;
        if (at < clip.x0 || at >= clip.x1)
            continue;
        v = s[sx];
        if (v != CLEAR)
            to[(uint8_t)at] = v;
    }
}

void blit_run(void)
{
    const where_t *p = &pics[blit.pic];
    int16_t x0 = blit.x, x1 = x0 + p->w, y0 = blit.y, y1;
    uint8_t rows = blit.rows, w = p->w, n, y, left;

    ZXN_WRITE_MMU0(p->page);
    if (blit.cut < blit.top + rows) {
        for (n = blit.cut; n != blit.top + rows; ++n)
            door_row(n - blit.top);
        rows = blit.cut - blit.top;
    }
    y1 = y0 + rows;
    if (x0 < clip.x0)
        x0 = clip.x0;
    if (x1 > clip.x1)
        x1 = clip.x1;
    if (y0 < (int16_t)clip.y0)
        y0 = clip.y0;
    if (y1 > (int16_t)clip.y1)
        y1 = clip.y1;
    if (x0 >= x1 || y0 >= y1)
        return;
    row_n = (uint8_t)(x1 - x0);
    row_from = p->at + (uint16_t)(uint8_t)(blit.top + (uint8_t)(y0 - blit.y)) * w;
    if (blit.mirror) {
        row_from += w - 1 - (uint8_t)(x0 - blit.x);
        row_step = w + row_n;
    } else {
        row_from += (uint8_t)(x0 - blit.x);
        row_step = w - row_n;
    }
    y = (uint8_t)y0;
    left = (uint8_t)(y1 - y0);
    while (left) {
        n = 32 - (y & 31);
        if (n > left)
            n = left;
        row_to = back_at((uint8_t)x0, y);
        row_count = n;
        if (blit.mirror) {
            rows_mirror();
            row_from += (uint16_t)n * w;
        } else {
            rows_copy();
            row_from += (uint16_t)n * w;
        }
        y += n;
        left -= n;
    }
}

void blit_clear(void)
{
    uint8_t y = clip.y0;
    uint16_t n = clip.x1 - clip.x0;

    for (; y != clip.y1; ++y)
        sp_dma_fill(back_at((uint8_t)clip.x0, y), n, 0);
}

static void pages_clear(uint8_t page)
{
    uint8_t n;

    for (n = 6; n; --n) {
        ZXN_WRITE_MMU1(page);
        ++page;
        sp_dma_fill((void *)0x2000, 0x2000, 0);
    }
}

void screen_clear(void)
{
    pages_clear(PAGE_BACK);
}

void screen_blank(void)
{
    pages_clear(PAGE_FRONT);
}

void screen_show(void)
{
    uint8_t n;

    for (n = 0; n != 6; ++n) {
        ZXN_WRITE_MMU0(PAGE_BACK + n);
        ZXN_WRITE_MMU1(PAGE_FRONT + n);
        sp_dma_copy((void *)0, (void *)0x2000, 0x2000);
    }
}

void area_show(const area_t *a)
{
    uint8_t y, page = 0xFF;
    uint16_t at, n = a->x1 - a->x0;

    if (a->x0 >= a->x1)
        return;
    for (y = a->y0; y < a->y1; ++y) {
        if (y >> 5 != page) {
            page = y >> 5;
            ZXN_WRITE_MMU0(PAGE_BACK + page);
            ZXN_WRITE_MMU1(PAGE_FRONT + page);
        }
        at = (uint16_t)(y & 31) << 8 | (uint8_t)a->x0;
        sp_dma_copy((void *)at, (void *)(0x2000 | at), n);
    }
}

void picture_put(uint8_t code, int16_t x, uint8_t y, uint8_t ramp)
{
    static const area_t whole = { 0, 256, 0, 192 };
    uint8_t p = code & 0x7F, row, col, v;
    const uint8_t *s;
    uint8_t *to;
    pic_t p2;

    blit.pic = p < 0x30 ? PIC_THING_P10 + p - 0x10 : p < 0x50 ? PIC_THING_P30 + p - 0x30 : PIC_THING_P50 + p - 0x50;
    if (p == 0x17 && blink)
        blit.pic = PIC_THING_BLINK;
    if (!ramp) {
        clip = whole;
        blit.x = x;
        blit.y = y;
        blit.top = 0;
        blit.rows = pics[blit.pic].h;
        blit.mirror = code & 0x80;
        blit.cut = 0xFF;
        blit_run();
        return;
    }
    /* The original's own pixels, one bit each, in the colours of the ramp. */
    pic_get(blit.pic, &p2);
    ZXN_WRITE_MMU0(PAGE_ORIG + (uint8_t)(p2.src >> 13));
    s = (const uint8_t *)(p2.src & 0x1FFF);
    for (row = 0; row != (uint8_t)p2.h; ++row) {
        to = back_at((uint8_t)x, y + row);
        for (col = 0; col != (uint8_t)p2.w; ++col) {
            v = code & 0x80 ? (uint8_t)p2.w - 1 - col : col;
            if (s[v >> 3] << (v & 7) & 0x80)
                *to = ramp + (row >> 2);
            ++to;
        }
        s += (uint8_t)p2.w >> 3;
    }
}
