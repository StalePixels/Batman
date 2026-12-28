/* The random numbers of the original. */
#include "rules.h"

static uint16_t chance_lo, chance_hi;

void chance_first(void)
{
    chance_lo = 0x6F4A;
    chance_hi = 0x216E;
}

uint8_t chance(void)
{
    uint8_t h = chance_lo >> 8, top = h >> 7;
    uint16_t x, y;

    /* x: bits 6 to 13 of the high word below, bits 8 to 14 of the low above */
    x = (uint8_t)(chance_hi >> 6) | (uint16_t)(uint8_t)(h << 1 | (chance_hi >> 14 & 1)) << 8;
    y = (uint8_t)(h << 1 | top) | (uint16_t)(uint8_t)((uint8_t)chance_hi << 1 | top) << 8;
    x += chance_lo;
    y += chance_hi + (x < chance_lo);
    chance_lo = x;
    chance_hi = y & 0x7FFF;
    if (!(y & 0x8000) && !++chance_lo)
        ++chance_hi;
    return (uint8_t)chance_lo;
}
