/* The palettes of the rooms, in RAM from the start. */
#include <stdint.h>
#include <arch/zxn.h>

#include "inside.h"

#define COMMON  160             /* indexes 0 to 159 */
#define SCENE   80              /* the 80 after them */

/* 2 bytes for each colour, as in the hardware registers. */
#define SAVED(n)    ((uint8_t *)0x2000 + (n) * SCENE * 2)
#define SAVED_COMMON SAVED(8)

/* Takes colours from the hardware palette. */
static void save(uint8_t *p, uint8_t first, uint8_t count)
{
    for (; count; --count) {
        ZXN_WRITE_REG(REG_PALETTE_INDEX, first++);
        *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_8);
        *p++ = ZXN_READ_REG(REG_PALETTE_VALUE_16);
    }
}

/* Reads all colours from the card to RAM, through the second palette of Layer
 * 2. The loading screen shows with the first one. */
void *colours_start(void)
{
    uint8_t n;

    for (n = 0; n != 9; ++n) {
        load_palette(n == 8 ? SET_COMMON : SET_SCENE0 + n, RPC_SELECT_LAYER_2_PALETTE_1);
        ZXN_NEXTREG(REG_PALETTE_CONTROL, RPC_SELECT_LAYER_2_PALETTE_1);
        ZXN_WRITE_MMU1(PAGE_PALETTES);
        if (n == 8)
            save(SAVED_COMMON, 0, COMMON);
        else
            save(SAVED(n), COMMON, SCENE);
        ZXN_WRITE_MMU1(0xFF);
    }
    return 0;
}

/* Colours from RAM to Layer 2 and to the sprites. from 0: black. */
static void put(const uint8_t *from, uint8_t first, uint16_t bytes)
{
    uint8_t which;
    uint16_t n;
    const uint8_t *p;

    ZXN_WRITE_MMU1(PAGE_PALETTES);
    for (which = 0; which != 2; ++which) {
        ZXN_WRITE_REG(REG_PALETTE_CONTROL, which ? RPC_SELECT_SPRITES_PALETTE_0 : RPC_SELECT_LAYER_2_PALETTE_0);
        ZXN_WRITE_REG(REG_PALETTE_INDEX, first);
        p = from;
        for (n = bytes; n; --n)
            ZXN_WRITE_REG(REG_PALETTE_VALUE_16, p ? *p++ : 0);
    }
}

void palette_common(void)
{
    put(SAVED_COMMON, 0, COMMON * 2);
}

void palette_room(uint8_t colour)
{
    put(colour == 8 ? 0 : SAVED(colour), COMMON, SCENE * 2);
}
