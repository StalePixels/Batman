/* The special things: where they are, what they give, and the saved games. */
#include "rules.h"
#include "game/tunes.h"

#define ITEMS       41
#define ROOM_START  0xE500      /* where the Batcraft is built */

/* As in the original from 0x78C1: the room, low byte first, the place, the
 * picture and what it gives. Bit 0 of the first byte: taken. */
typedef struct {
    uint8_t lo, hi, u, v, z, pic, gives;
} item_t;

/* gives: 0 to 3 a power, 5 to 8 a count, 10 and more a part of the Batcraft */
#define GIVES_SAVE      4
#define GIVES_COUNT     5
#define GIVES_NOTHING   9
#define GIVES_PART      10

static item_t items[ITEMS];

/* --- numbers of two decimal digits -----------------------------------------*/

static uint8_t dec_add(uint8_t a, uint8_t b)
{
    uint8_t lo = (a & 15) + (b & 15), hi = (a >> 4) + (b >> 4);

    if (lo > 9)
        lo -= 10, ++hi;
    return hi > 9 ? 0x99 : hi << 4 | lo;
}

static uint8_t dec_less(uint8_t a)
{
    return a & 15 ? a - 1 : a - 7;
}

/* Counts it down. Returns 0 when it was at 0. */
uint8_t count_down(uint8_t n)
{
    if (!counts[n])
        return 0;
    counts[n] = dec_less(counts[n]);
    panel_changed(PANEL_COUNTS);
    return 1;
}

/* --- in the rooms ----------------------------------------------------------*/

void items_place(uint16_t id)
{
    item_t *i;

    for (i = items; i != items + ITEMS; ++i)
        if (i->lo == (uint8_t)id && i->hi == id >> 8)
            item_make(i->u, i->v, i->z, i->pic, F_TAKE | F_DEADLY, 1);
    if (id == ROOM_START)
        pieces_make();
}

static void save(void)
{
    uint8_t *s = saved[saves];

    s[0] = (room & 0xF0) | powers;
    s[1] = room >> 8;
    s[2] = counts[COUNT_LIVES];
    s[3] = parts;
    ++saves;
}

void item_take(uint8_t pic)
{
    item_t *i;
    uint8_t n;

    for (i = items; i->lo != (uint8_t)room || i->hi != room >> 8 || i->pic != pic; )
        if (++i == items + ITEMS)
            return;
    i->lo |= 1;
    n = i->gives;
    if (n < GIVES_SAVE) {
        powers |= 1 << n;
        panel_changed(PANEL_POWERS);
    } else if (n == GIVES_SAVE) {
        save();
    } else if (n < GIVES_NOTHING) {
        n -= GIVES_COUNT;
        counts[n] = dec_add(counts[n], *ORIG(0x7B8F + n + n + n));
        items_taken = dec_add(items_taken, 1);
        panel_changed(PANEL_COUNTS);
    } else if (n == GIVES_NOTHING) {
        counts[COUNT_SHIELD] = counts[COUNT_SPEED] = counts[COUNT_JUMPS] = 0;
        panel_changed(PANEL_COUNTS);
    } else {
        parts |= 1 << (n - GIVES_PART);
        craft_show();
    }
}

/* --- a new game, or a saved one --------------------------------------------*/

static void all_reset(void)
{
    uint8_t n;

    for (n = 0; n != sizeof(visited); ++n)
        visited[n] = 0;
    for (n = 0; n != 4; ++n)
        counts[n] = 0;
    powers = 0;
    counts[COUNT_LIVES] = 8;
}

void items_reset(void)
{
    const uint8_t *from = ORIG(0x78C1);
    uint8_t *to = (uint8_t *)items;
    uint16_t n = sizeof(items);

    do
        *to++ = *from++;
    while (--n);
}

void game_new(void)
{
    uint8_t n;
    item_t *i;

    parts = 0;
    leaving = 0;
    saves = 0;
    room = 0x8A40;
    all_reset();
    lives_lost = items_taken = 0;
    for (i = items; i != items + ITEMS; ++i)
        i->lo &= ~1;
    n = chance() & 1 ? 6 : 9;       /* one of two gives a life, the other takes all */
    items[27].gives = n;
    items[34].gives = n ^ 15;
}

/* From the last thing that saved it. */
void game_resume(void)
{
    static const uint8_t origin[3] = { 0, 0, 0 };
    thing_t t;
    uint8_t *s, n;
    item_t *i;

    n = counts[COUNT_LIVES];
    for (n = 0; n != 4; ++n)
        counts[n] = 0;
    s = saved[--saves];
    powers = s[0] & 0x0F;
    room = (uint16_t)s[1] << 8 | (s[0] & 0xF0);
    counts[COUNT_LIVES] = s[2];
    parts = s[3];
    for (i = items; i != items + ITEMS; ++i)
        if (i->lo == ((s[0] & 0xF0) | 1) && i->hi == s[1] && i->pic == 0x35) {
            place_set(&t, i->u, i->v, i->z, origin);
            start_u = t.u;
            start_v = t.v;
            start_z = t.z;
            leaving = 5;
            break;
        }
    for (n = 0; n != 4; ++n)
        items[n].lo = (items[n].lo & 0xFE) | (powers >> n & 1);
    for (n = 0; n != 7; ++n)
        items[n + 4].lo = (items[n + 4].lo & 0xFE) | (parts >> n & 1);
}
