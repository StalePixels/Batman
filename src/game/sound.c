/* The sounds of the 128K version, on the AY, from the original's own data.
 *
 * A tune is a row of notes. The three bytes before it are what to add to each
 * note, the channels' tone and noise, and the volume. Its first byte is the
 * place in the row. A note has its length in bits 2 to 0. FF FF ends a tune,
 * and FF with another byte starts it again. */
#include <stdint.h>
#include <z80.h>
#include <intrinsic.h>

#include "game/state.h"
#include "game/machine.h"
#include "game/tunes.h"

#define TUNES       0xC000          /* the original's address of tune_bytes */
#define SILENCE     (tune_bytes + 3)
#define MIXER       tune_tables[21]     /* 0xC1DF */
#define ENVELOPE    (tune_tables + 22)
#define LENGTHS     (tune_tables + 30)
#define PERIODS     (tune_tables + 38)

uint8_t sound_level = 2;
uint8_t tune_bytes[0x12D];
uint8_t tune_tables[31 + 128];

typedef struct {
    uint8_t wait, shape, volume, note;
    uint8_t *tune;
} channel_t;

static channel_t channels[3];

static void ay(uint8_t reg, uint8_t value)
{
    z80_outp(0xFFFD, reg);
    z80_outp(0xBFFD, value);
}

static void fade(channel_t *c, uint8_t n)
{
    if (!c->volume)
        return;
    if (--c->volume)
        --c->volume;
    ay(8 + n, c->volume);
}

static void shape(channel_t *c, uint8_t n)
{
    if (c->shape >= 8)
        return;
    c->volume = ENVELOPE[c->shape] + c->tune[-1];
    ay(8 + n, c->volume);
}

static void channel_step(channel_t *c, uint8_t n)
{
    uint8_t *p, a, mask;

    if (c->wait) {
        --c->wait;
        if (!c->note) {
            fade(c, n);
        } else {
            ++c->shape;
            shape(c, n);
        }
        return;
    }
    p = c->tune;
    for (;;) {
        a = p[++*p];
        if (a != 0xFF)
            break;
        if (p[*p + 1] == 0xFF) {
            c->tune = SILENCE;
            *c->tune = 0;
            fade(c, n);
            return;
        }
        *p = 0;
    }
    c->wait = LENGTHS[a & 7];
    a >>= 3;
    c->note = a;
    if (!a) {
        fade(c, n);
        return;
    }
    a = (uint8_t)(a + p[-3]) << 1;
    ay(n + n, PERIODS[a]);
    ay(n + n + 1, PERIODS[a + 1]);
    c->shape = 0;
    mask = 9 << n;
    a = p[-2] << n;
    MIXER = (a & mask) | (MIXER & ~mask);
    ay(7, MIXER);
    shape(c, n);
}

void sound_step(void)
{
    channel_step(&channels[0], 0);
    channel_step(&channels[1], 1);
    channel_step(&channels[2], 2);
}

static void start(uint8_t n, uint16_t at)
{
    channel_t *c = &channels[n];
    uint8_t *p = tune_bytes + (at - TUNES);

    if (c->tune == p)
        return;
    intrinsic_di();
    *p = 0;
    c->tune = p;
    c->wait = 0;
    intrinsic_ei();
}

void sound_start(void)
{
    uint8_t n;

    for (n = 0; n != 3; ++n)
        channels[n].tune = SILENCE;
}

uint8_t tune_busy(void)
{
    return channels[1].tune != SILENCE;
}

/* The numbers are addresses of the original's tunes. */
void tune(uint8_t n)
{
    if (n == TUNE_OFF) {
        intrinsic_di();
        sound_start();
        intrinsic_ei();
        return;
    }
    if (n == TUNE_NONE) {
        start(0, 0xC003);
        start(2, 0xC003);
        return;
    }
    if (!sound_level)
        return;
    switch (n) {
    case TUNE_WALK:
    case TUNE_RISE:
    case TUNE_FALL:
        if (sound_level == 2)
            start(0, n == TUNE_RISE ? 0xC029 : n == TUNE_FALL ? 0xC01D : counts[COUNT_SPEED] ? 0xC013 : 0xC009);
        break;
    case TUNE_SWITCH: start(2, 0xC048); break;
    case TUNE_CURSOR:
    case TUNE_ROOF: start(2, 0xC041); break;
    case TUNE_LAND: start(2, 0xC04F); break;
    case TUNE_JUMP:
    case TUNE_BAG: start(2, 0xC056); break;
    case TUNE_CRUMBLE:
    case TUNE_BUMP:
        if (!tune_busy())
            start(1, n == TUNE_CRUMBLE ? 0xC033 : 0xC03A);
        break;
    case TUNE_DIE:
        start(0, 0xC084);
        start(1, 0xC091);
        start(2, 0xC09E);
        break;
    case TUNE_TAKE:
        start(0, 0xC05D);
        start(1, 0xC06A);
        start(2, 0xC077);
        break;
    case TUNE_THEME:
        start(0, 0xC0AB);
        start(1, 0xC0DE);
        start(2, 0xC0FD);
        break;
    }
}
