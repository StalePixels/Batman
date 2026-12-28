/* The things that move: hardware sprites over the painted room.
 *
 * A thing is painted with the room until it changes. Then it becomes a mover:
 * the room is painted again without it, and sprites show it. Between two
 * passes a mover goes from its old place to its new one. Parts of it that are
 * behind painted things are cut out of its patterns. */
#include <stdint.h>
#include <string.h>
#include <z80.h>
#include <intrinsic.h>

#include "inside.h"
#include "sprite/sprite.h"
#include "dma/dma.h"
#include "looks.h"
#include "game/show.h"

#define CLEAR       227
#define SPRITE_0_ON_TOP 0x40    /* NextReg 0x15 */
#define SLOTS       64          /* patterns of 16 x 16 */
#define NO_SLOT     0xFF
#define REST        100         /* passes without a change: painted again */
#define FREE_KEY    0xFFFF


static look_t *line[THINGS];    /* the movers, the nearest first */
static uint8_t seen_now;
static uint8_t line_n;

static uint16_t slot_key[SLOTS];
static uint8_t slot_time[SLOTS];
static uint8_t slot_next, now;

/* The parts of the room that are painted again after a pass. */
static const area_t whole = { 0, 256, 0, 192 };
static area_t areas[PATCHES];
static uint8_t areas_n, all_again;
static uint8_t fresh;           /* they do not show yet */

void movers_start(void)
{
    sp_spr_transparency_set(CLEAR);
    sp_spr_layers_set(RSLS_SPRITES_VISIBLE | RSLS_LAYER_PRIORITY_SLU | SPRITE_0_ON_TOP);
    show_none();
}

static void slots_clear(void)
{
    uint8_t n;

    for (n = 0; n != SLOTS; ++n) {
        slot_key[n] = FREE_KEY;
        slot_time[n] = 0;
    }
    slot_next = 0;
    now = 2;
}

/* --- which things are movers -----------------------------------------------*/

uint8_t is_mover(const thing_t *t)
{
    return looks[t->id].mover;
}

/* The whole of a look in bytes, with the places from the last pass to this one.
 * 64 is added, so that nothing is below 0. */
static void bounds_set(look_t *l)
{
    int16_t a = l->x, b = l->from_x;

    if (b < a) {
        l->left = (uint8_t)((b + 128) >> 1);
        l->right = (uint8_t)((a + l->w + 129) >> 1);
    } else {
        l->left = (uint8_t)((a + 128) >> 1);
        l->right = (uint8_t)((b + l->w + 129) >> 1);
    }
    a = l->y;
    b = l->from_y;
    if (a < -64)
        a = -64;
    if (b < -64)
        b = -64;
    if (b < a) {
        l->up = (uint8_t)(b + 64);
        l->down = (uint8_t)(a + 64) + l->rows;
    } else {
        l->up = (uint8_t)(a + 64);
        l->down = (uint8_t)(b + 64) + l->rows;
    }
    if (l->down < l->up)
        l->down = 255;
}

static uint8_t look_same(const thing_t *t, const look_t *l)
{
    return t->u == l->u && t->v == l->v && t->z == l->z && t->pic == l->code && t->flags == l->flags;
}

static void look_take(const thing_t *t, look_t *l)
{
    l->u = t->u;
    l->v = t->v;
    l->z = t->z;
    l->code = t->pic;
    l->flags = t->flags;
    blit_thing(t);
    l->x = blit.x;
    l->y = blit.y;
    l->pic = (uint8_t)blit.pic;
    l->top = blit.top;
    l->rows = blit.rows;
    l->mirror = blit.mirror;
    l->w = pics[l->pic].w;
}

void movers_reset(void)
{
    uint8_t n;
    thing_t *t;
    look_t *l;

    for (n = 0; n != THINGS; ++n)
        looks[n].alive = looks[n].mover = looks[n].seen = 0;
    seen_now = 0;
    for (n = 0; n != LISTS; ++n)
        for (t = first[n]; t; t = t->next) {
            l = &looks[t->id];
            look_take(t, l);
            l->from_x = l->x;
            l->from_y = l->y;
            bounds_set(l);
            l->alive = 1;
            l->rest = 0;
            l->own = 0;
            l->slot[0] = l->slot[1] = l->slot[2] = l->slot[3] = NO_SLOT;
        }
    looks[0].mover = looks[1].mover = 1;
    slots_clear();
    areas_n = fresh = 0;
    line_n = 0;
}

static void area_add(const look_t *l)
{
    area_t *a;
    int16_t x0 = l->from_x, x1 = x0 + l->w, y0 = l->from_y, y1 = y0 + l->rows;

    if (x0 < 0)
        x0 = 0;
    if (x1 > 256)
        x1 = 256;
    if (y0 < 0)
        y0 = 0;
    if (y1 > 192)
        y1 = 192;
    if (x0 >= x1 || y0 >= y1)
        return;
    if (areas_n == PATCHES) {
        all_again = 1;
        return;
    }
    a = &areas[areas_n++];
    a->x0 = x0;
    a->x1 = x1;
    a->y0 = (uint8_t)y0;
    a->y1 = (uint8_t)y1;
}

/* The painted things that the scan has gone by, from the nearest: the bounds of
 * each, then its number. */
static uint8_t still[THINGS * 5];
static uint8_t still_n;

static uint8_t find_left, find_right, find_up, find_down;
static uint8_t *find_to;

/* Writes the numbers of the painted things that meet find_* to find_to, COVERS
 * at most. Returns how many. */
static uint8_t covers_find(void) __naked __preserves_regs(iyl,iyh)
{
/* for (n = 0, p = still, i = still_n; i; --i, p += 5)
 *     if (p[0] < find_right && find_left < p[1] && p[2] < find_down && find_up < p[3]) {
 *         *find_to++ = p[4];
 *         if (++n == COVERS)
 *             break;
 *     }
 * return n; */
__asm
    ld a,(_still_n)
    or a
    ld l,a
    ret z
    ld b,a
    ld c,0
    ld hl,(_find_left)          ; left and right
    ex de,hl                    ; e left, d right
    ld hl,_still
covers_1:
    ld a,(hl)
    inc hl
    cp d
    jr nc,covers_4
    ld a,e
    cp (hl)
    jr nc,covers_4
    inc hl
    ld a,(_find_down)
    dec a
    cp (hl)
    jr c,covers_3
    inc hl
    ld a,(_find_up)
    cp (hl)
    jr nc,covers_2
    inc hl
    ld a,(hl)
    inc hl
    push hl
    ld hl,(_find_to)
    ld (hl),a
    inc hl
    ld (_find_to),hl
    pop hl
    inc c
    ld a,c
    cp 10                       ; COVERS
    jr z,covers_5
    djnz covers_1
    jr covers_5
covers_2:
    add hl,2
    djnz covers_1
    jr covers_5
covers_3:
    add hl,3
    djnz covers_1
    jr covers_5
covers_4:
    add hl,4
    djnz covers_1
covers_5:
    ld l,c
    ret
__endasm;
}

void movers_pass(void)
{
    static const uint8_t order[LISTS] = { 4, 0, 3, 2, 1 };
    static look_t old;
    static uint8_t was_blink;
    uint8_t n, *s = still, blinks = blink != was_blink;
    thing_t *t;
    look_t *l;

    was_blink = blink;
    areas_n = all_again = 0;
    ++seen_now;
    line_n = still_n = 0;
    for (n = 0; n != LISTS; ++n)
        for (t = last[order[n]]; t; t = t->prev) {
            l = &looks[t->id];
            l->seen = seen_now;
            if (l->alive && look_same(t, l) && !(blinks && t->id < 2)) {
                if (l->mover) {
                    if (l->from_x != l->x || l->from_y != l->y) {
                        l->from_x = l->x;
                        l->from_y = l->y;
                        bounds_set(l);
                    }
                    if (t->id > 1 && ++l->rest == REST) {
                        l->mover = 0;
                        area_add(l);
                    }
                }
            } else {
                old.x = l->x;
                old.y = l->y;
                old.w = l->w;
                old.rows = l->rows;
                look_take(t, l);
                l->rest = 0;
                if (!l->alive) {
                    l->alive = l->mover = 1;
                    l->own = 0;
                    old.x = l->x;
                    old.y = l->y;
                    l->slot[0] = l->slot[1] = l->slot[2] = l->slot[3] = NO_SLOT;
                } else if (!l->mover) {
                    l->mover = 1;
                    l->own = 0;
                    /* The new picture can be smaller. */
                    old.from_x = old.x;
                    old.from_y = old.y;
                    area_add(&old);
                }
                l->from_x = old.x;
                l->from_y = old.y;
                bounds_set(l);
            }
            /* The list goes from the nearest: what is painted in front of a
             * mover is in still[] now. */
            if (!l->mover) {
                *s++ = l->left;
                *s++ = l->right;
                *s++ = l->up;
                *s++ = l->down;
                *s++ = t->id;
                ++still_n;
                continue;
            }
            line[line_n++] = l;
            find_left = l->left;
            find_right = l->right;
            find_up = l->up;
            find_down = l->down;
            find_to = l->cover;
            l->covers = covers_find();
        }
    for (n = 0, l = looks; n != THINGS; ++n, ++l)
        if (l->alive && l->seen != seen_now) {
            l->alive = 0;
            if (!l->mover)
                area_add(l);
            l->mover = 0;
        }
    if (all_again) {
        areas_n = 1;
        areas[0] = whole;
    }
    for (n = 0; n != areas_n; ++n)
        room_paint(&areas[n]);
    fresh = 1;
}

/* A part of the hidden screen that must show with the next picture. */
void movers_patch(const area_t *a)
{
    if (areas_n == PATCHES) {
        areas[0] = whole;
        areas_n = 1;
        return;
    }
    areas[areas_n++] = *a;
}

/* --- patterns --------------------------------------------------------------*/

static const uint8_t *copy_from;
static uint8_t *copy_to;
static uint8_t copy_n, copy_rows;
static int16_t copy_step;

/* Opaque pixels of copy_from make copy_to clear. Rows are 32 apart in copy_to.
 * The loop for a row is written out, for 32 pixels at most. */
static void cut_rows(void) __naked __preserves_regs(iyl,iyh)
{
/* for (; copy_rows; --copy_rows) {
 *     for (n = 0; n != copy_n; ++n)
 *         if (copy_from[n] != CLEAR)
 *             copy_to[n] = CLEAR;
 *     copy_from += copy_step;
 *     copy_to += 32;
 * } */
__asm
    ; 7 bytes for each pixel: jump over those that the row does not have
    ld a,(_copy_n)
    ld l,a
    ld h,0
    ld d,h
    ld e,l
    add hl,hl
    add hl,hl
    add hl,hl
    or a
    sbc hl,de
    ex de,hl
    ld hl,cut_rows_end
    or a
    sbc hl,de
    ld (cut_rows_go+1),hl
    ld de,(_copy_from)
    ld hl,(_copy_to)
    ld a,(_copy_rows)
    ld b,a
    ld c,227
cut_rows_row:
    push hl
    push de
cut_rows_go:
    jp 0
REPT 32
    ld a,(de)
    inc de
    cp c
    defb 0x28,1         ; jr z, over the next byte
    ld (hl),c
    inc l
ENDR
cut_rows_end:
    pop hl
    ld de,(_copy_step)
    add hl,de
    ex de,hl
    pop hl
    add hl,32
    dec b
    jp nz,cut_rows_row
    ret
__endasm;
}

static void cut_rows_mirror(void) __naked __preserves_regs(iyl,iyh)
{
/* As cut_rows, with copy_from[-n]. */
__asm
    ; 7 bytes for each pixel: jump over those that the row does not have
    ld a,(_copy_n)
    ld l,a
    ld h,0
    ld d,h
    ld e,l
    add hl,hl
    add hl,hl
    add hl,hl
    or a
    sbc hl,de
    ex de,hl
    ld hl,cut_mirror_end
    or a
    sbc hl,de
    ld (cut_mirror_go+1),hl
    ld de,(_copy_from)
    ld hl,(_copy_to)
    ld a,(_copy_rows)
    ld b,a
    ld c,227
cut_mirror_row:
    push hl
    push de
cut_mirror_go:
    jp 0
REPT 32
    ld a,(de)
    dec de
    cp c
    defb 0x28,1         ; jr z, over the next byte
    ld (hl),c
    inc l
ENDR
cut_mirror_end:
    pop hl
    ld de,(_copy_step)
    add hl,de
    ex de,hl
    pop hl
    add hl,32
    dec b
    jp nz,cut_mirror_row
    ret
__endasm;
}

/* copy_rows rows of copy_n pixels to rows that are 32 apart. */
static void put_rows(void) __naked __preserves_regs(iyl,iyh)
{
/* for (; copy_rows; --copy_rows) {
 *     memcpy(copy_to, copy_from, copy_n);
 *     copy_from += copy_step;
 *     copy_to += 32;
 * } */
__asm
    ld hl,(_copy_from)
    ld de,(_copy_to)
put_rows_1:
    ld a,(_copy_n)
    ld c,a
    ld b,0
    push hl
    push de
    ldir
    pop hl
    add hl,32
    ex de,hl
    pop hl
    ld bc,(_copy_step)
    add hl,bc
    ld a,(_copy_rows)
    dec a
    ld (_copy_rows),a
    jr nz,put_rows_1
    ret
__endasm;
}

/* The same from right to left: copy_from is the last pixel of the row. The cell
 * is clear, so the clear pixels need no copy. */
static void put_rows_mirror(void) __naked __preserves_regs(iyl,iyh)
{
/* for (; copy_rows; --copy_rows) {
 *     for (n = 0; n != copy_n; ++n)
 *         if (copy_from[-n] != CLEAR)
 *             copy_to[n] = copy_from[-n];
 *     copy_from += copy_step;
 *     copy_to += 32;
 * } */
__asm
    ld hl,(_copy_from)
    ld de,(_copy_to)
put_mirror_1:
    ld a,(_copy_n)
    ld c,a
    ld b,0
    push hl
    push de
    ld a,227
    lddrx
    pop hl
    add hl,32
    ex de,hl
    pop hl
    ld bc,(_copy_step)
    add hl,bc
    ld a,(_copy_rows)
    dec a
    ld (_copy_rows),a
    jr nz,put_mirror_1
    ret
__endasm;
}

/* The picture of a look in the cell, from its left top corner. */
static void cell_fill(const look_t *l)
{
    const where_t *p = &pics[l->pic];

    sp_dma_fill(CELL, 1024, CLEAR);
    ZXN_WRITE_MMU0(p->page);
    copy_from = p->at + (uint16_t)l->top * p->w;
    copy_to = CELL;
    copy_n = p->w;
    copy_rows = l->rows;
    copy_step = p->w;
    if (l->mirror) {
        copy_from += p->w - 1;
        put_rows_mirror();
    } else {
        put_rows();
    }
}

/* Cuts a painted thing out of the cell, which is at x, y. */
static void cell_cut(const look_t *o, int16_t x, int16_t y, const look_t *l)
{
    const where_t *p = &pics[o->pic];
    int16_t x0 = o->x > x ? o->x : x, x1 = o->x + p->w, y0 = o->y > y ? o->y : y, y1 = o->y + o->rows;

    if (x1 > x + l->w)
        x1 = x + l->w;
    if (y1 > y + l->rows)
        y1 = y + l->rows;
    if (x0 >= x1 || y0 >= y1)
        return;
    ZXN_WRITE_MMU0(p->page);
    copy_n = (uint8_t)(x1 - x0);
    copy_rows = (uint8_t)(y1 - y0);
    copy_step = p->w;
    copy_to = CELL + ((uint16_t)(uint8_t)(y0 - y) << 5) + (uint8_t)(x0 - x);
    copy_from = p->at + (uint16_t)(uint8_t)(o->top + (uint8_t)(y0 - o->y)) * p->w;
    if (o->mirror) {
        copy_from += p->w - 1 - (uint8_t)(x0 - o->x);
        cut_rows_mirror();
    } else {
        copy_from += (uint8_t)(x0 - o->x);
        cut_rows();
    }
}

/* 16 rows of 16 pixels, 32 apart, to the pattern port. */
static void tile_send(const uint8_t *from) __naked __z88dk_fastcall __preserves_regs(iyl,iyh)
{
/* for (row = 0; row != 16; ++row, from += 32)
 *     for (n = 0; n != 16; ++n)
 *         z80_outp(0x5B, from[n]); */
    (void)from;
__asm
    ld c,0x5B
    ld a,16
tile_send_1:
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    outinb
    add hl,16
    dec a
    jr nz,tile_send_1
    ret
__endasm;
}

/* A pattern that no picture uses which shows or waits. */
static uint8_t slot_new(uint16_t key)
{
    uint8_t n, tries, wait;

    for (;;) {
        wait = queued;
        for (tries = SLOTS; tries; --tries) {
            n = slot_next;
            slot_next = (slot_next + 1) & (SLOTS - 1);
            if ((uint8_t)(now - slot_time[n]) > wait + 1) {
                slot_key[n] = key;
                slot_time[n] = now;
                return n;
            }
        }
        if (!wait)
            break;
        while (queued == wait)
            ;
    }
    ++slots_short;
    return NO_SLOT;
}

/* The interrupt also writes to port 0x303B, which has the place in the pattern. */
static void slot_send(uint8_t slot, uint8_t tile)
{
    const uint8_t *from = CELL + ((tile & 2) << 8) + ((tile & 1) << 4);

    intrinsic_di();
    z80_outp(0x303B, slot);
    tile_send(from);
    intrinsic_ei();
}

static uint8_t tiles_of(const look_t *l)
{
    return l->rows > 16 ? 4 : 2;
}

/* The whole picture: its patterns can serve other movers, and are not mirrored. */
static void slots_shared(look_t *l)
{
    uint16_t key = ((uint16_t)l->pic << 3) | (l->top ? 4 : 0);
    uint8_t n, i, filled = 0, mirror, count = tiles_of(l);

    for (n = 0; n != count; ++n) {
        i = l->slot[n];
        if (l->own || i == NO_SLOT || slot_key[i] != key + n) {
            for (i = 0; i != SLOTS && slot_key[i] != key + n; ++i)
                ;
            if (i == SLOTS) {
                i = slot_new(key + n);
                if (i != NO_SLOT) {
                    if (!filled) {
                        filled = 1;
                        mirror = l->mirror;
                        l->mirror = 0;
                        cell_fill(l);
                        l->mirror = mirror;
                    }
                    slot_send(i, n);
                }
            }
            l->slot[n] = i;
        }
        if (i != NO_SLOT)
            slot_time[i] = now;
    }
    l->own = 0;
}

static void slots_cut(look_t *l, int16_t x, int16_t y)
{
    uint8_t n, i, count = tiles_of(l);

    if (!l->own || l->cut_x != x || l->cut_y != y || l->own_pic != l->pic || l->own_top != l->top ||
        l->own_mirror != l->mirror || fresh) {
        cell_fill(l);
        for (n = 0; n != l->covers; ++n)
            cell_cut(&looks[l->cover[n]], x, y, l);
        for (n = 0; n != count; ++n) {
            i = slot_new(FREE_KEY);
            if (i != NO_SLOT)
                slot_send(i, n);
            l->slot[n] = i;
        }
        l->own = 1;
        l->cut_x = x;
        l->cut_y = y;
        l->own_pic = l->pic;
        l->own_top = l->top;
        l->own_mirror = l->mirror;
        return;
    }
    for (n = 0; n != count; ++n)
        if (l->slot[n] != NO_SLOT)
            slot_time[l->slot[n]] = now;
}

/* --- a picture -------------------------------------------------------------*/

/* How much of 0 to WAY pixels is done at this moment of the pass. */
#define WAY     16
static uint8_t done[WAY + 1];

static void done_set(uint8_t part)
{
    uint8_t n, sum = 0, whole = 0;

    for (n = 0; n != WAY + 1; ++n) {
        done[n] = whole;
        sum += part;
        if (sum >= PASS) {
            sum -= PASS;
            ++whole;
        }
    }
}

static int16_t between(int16_t from, int16_t to)
{
    int16_t d = to - from;

    if (!d || d > WAY || d < -WAY)
        return to;
    return d > 0 ? from + done[(uint8_t)d] : from - done[(uint8_t)-d];
}

/* The time is one byte: keeps old patterns from looking new when it goes round. */
static void slots_age(void)
{
    uint8_t n;

    for (n = 0; n != SLOTS; ++n)
        if ((uint8_t)(now - slot_time[n]) > 128)
            slot_time[n] = now - 128;
}

/* Makes the sprites for a moment of the pass, for the next free frame. */
void movers_frame(uint8_t part)
{
    uint8_t n, i, tile, count, hit, flags, attrs_n = 0, *a = QUEUE_AT(queue_in);
    picture_t *q = &queue[queue_in];
    patch_t *patch;
    int16_t x, y, sx, sy;
    look_t *l;
    const look_t *o;

    done_set(part);
    ++now;
    if (!(now & 63))
        slots_age();
    ZXN_WRITE_MMU1(PAGE_QUEUE);
    for (n = 0; n != line_n; ++n) {
        l = line[n];
        x = between(l->from_x, l->x);
        y = between(l->from_y, l->y);
        hit = 0;
        for (i = 0; i != l->covers && !hit; ++i) {
            o = &looks[l->cover[i]];
            hit = o->x < x + l->w && o->x + o->w > x && o->y < y + l->rows && o->y + o->rows > y;
        }
        if (hit)
            slots_cut(l, x, y);
        else
            slots_shared(l);
        flags = !hit && l->mirror ? SP_SPR_XMIRROR : 0;
        count = tiles_of(l);
        for (tile = 0; tile != count && attrs_n != SP_SPR_SLOTS; ++tile) {
            i = l->slot[tile];
            if (i == NO_SLOT)
                continue;
            if (flags)
                sx = x + l->w + 16 - ((tile & 1) << 4);
            else
                sx = x + 32 + ((tile & 1) << 4);
            sy = y + 32 + ((tile & 2) << 3);
            if (sx < 0 || sx > 300 || sy < 0 || sy > 250)
                continue;
            *a++ = (uint8_t)sx;
            *a++ = (uint8_t)sy;
            *a++ = flags | (uint8_t)(sx >> 8);
            *a++ = 0x80 | i;
            ++attrs_n;
        }
    }
    q->sprites = attrs_n;
    q->patches = 0;
    if (fresh) {
        fresh = 0;
        patch = q->patch;
        for (n = 0; n != areas_n; ++n, ++patch) {
            patch->x = (uint8_t)areas[n].x0;
            patch->y = areas[n].y0;
            patch->w = (uint8_t)(areas[n].x1 - areas[n].x0);
            patch->rows = areas[n].y1 - areas[n].y0;
        }
        q->patches = areas_n;
    }
    if (++queue_in == QUEUE)
        queue_in = 0;
    intrinsic_di();
    ++queued;
    intrinsic_ei();
}
