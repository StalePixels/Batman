/* The controls: seven of them, each with any number of keys. */
#include <stdint.h>
#include <string.h>
#include <z80.h>

#include "game/state.h"
#include "game/machine.h"

uint8_t keymap[9][CONTROLS];        /* a clear bit in a row is a key of that row */
uint8_t joystick, steady = 1;
uint8_t pause_key;

static uint8_t one_way = 0xEF;      /* the last single way, as key_dirs */

void keys_start(void)
{
    memcpy(keymap, ORIG(0x681A), sizeof(keymap));
}

/* A half row of keys, or the joystick: fire, up, down, right, left. A clear bit
 * is a key that is down. */
static uint8_t row_read(uint8_t row)
{
    uint8_t n, r;

    if (row < 8)
        return z80_inp((uint16_t)(uint8_t)~(1 << row) << 8 | 0xFE) | 0xE0;
    if (!joystick)
        return 0xFF;
    n = z80_inp(0x1F);
    r = 0xFF;
    if (n & 0x10)
        r &= ~0x01;
    if (n & 0x08)
        r &= ~0x02;
    if (n & 0x04)
        r &= ~0x04;
    if (n & 0x01)
        r &= ~0x08;
    if (n & 0x02)
        r &= ~0x10;
    return r;
}

void keys_read(void)
{
    uint8_t row, n, keys, down = 0, bit;
    const uint8_t *m = keymap[0];

    for (row = 0; row != 9; ++row) {
        keys = row_read(row);
        bit = 0x40;
        for (n = 0; n != CONTROLS; ++n) {
            if ((keys | *m++ | 0xE0) != 0xFF)
                down |= bit;
            bit >>= 1;
        }
    }
    key_carry = down & 2 ? 0xFF : 0;
    pause_key = down & 1;

    /* From left, right, down, up, jump to the bits of key_dirs. */
    n = (~(down >> 2) & 0x1F) | 0xE0;
    keys = ORIG(0x7D2E)[n >> 1 & 15];
    if (keys != 0xFF) {
        if (!(keys & 1)) {
            one_way = n;
        } else if (steady) {
            /* Of two keys, the way that he goes already. */
            bit = (one_way & 0xFE) | (n & 1);
            n = (bit | n) == bit ? bit : bit ^ 0xFE;
        } else {
            /* The new way. */
            n ^= ~one_way & 0xFE;
        }
    }
    key_dirs = n;
}

uint8_t key_down(void)
{
    uint8_t row, bit, keys;

    for (row = 0; row != 9; ++row) {
        keys = ~row_read(row);
        for (bit = 0; keys; ++bit, keys >>= 1)
            if (keys & 1)
                return row * 5 + bit;
    }
    return KEY_NONE;
}
