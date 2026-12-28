/* Draws rooms on this computer in black and white: paint IMAGE CASES > FILE,
 * 6144 bytes for each room, 8 pixels a byte, rows from the top. */
#include <stdio.h>
#include <string.h>
#include "rules/rules.h"
#include "paint/paint.h"
#include "disk/pics.h"

uint8_t orig_mem[65536];
static uint8_t shot[192][256];

void tune(uint8_t n) { (void)n; }
uint8_t tune_busy(void) { return 0; }
void panel_changed(uint8_t w) { (void)w; }
void craft_show(void) {}
void late_show(void) {}
uint8_t is_mover(const thing_t *t) { return t->kind & K_HERO; }

void blit_clear(void)
{
    int y, x;
    for (y = clip.y0; y < clip.y1; ++y)
        for (x = clip.x0; x < clip.x1; ++x)
            shot[y][x] = 0;
}

/* The pictures from the original's bytes. 2: transparent. */
static int pixel(int pic, int x, int y)
{
    int a, w, gap = 0, bit, i, m;
    if (pic == PIC_THING_BLINK) pic = PIC_THING_P10 + 7;
    if (pic >= PIC_THING_P10 && pic < PIC_THING_P30) i = pic - PIC_THING_P10, a = 0xC530 + i * 192, w = 3, gap = 96;
    else if (pic >= PIC_THING_P30 && pic < PIC_THING_P50) i = pic - PIC_THING_P30, a = 0xDAF0 + i * 144, w = 3, gap = 72;
    else if (pic >= PIC_THING_P50 && pic < PIC_THING_P50 + 16) i = pic - PIC_THING_P50, a = 0xEC60 + i * 224, w = 4, gap = 112;
    else if (pic >= PIC_DOOR_P00 && pic < PIC_DOOR_P00 + 14) i = pic - PIC_DOOR_P00, a = 0xB2D0 + i * 336, w = 3, gap = 168;
    else if (pic >= PIC_WALL_W00 && pic < PIC_WALL_W00 + 24) a = 0xA850 + (pic - PIC_WALL_W00) * 112, w = 2;
    else if (pic == PIC_WALL_POST_TOP) a = 0xFD48, w = 2;
    else if (pic == PIC_WALL_POST_MID) a = 0xFD6C, w = 2;
    else if (pic == PIC_WALL_POST_LOW) a = 0xFD84, w = 2;
    else if (pic >= PIC_FLOOR_F0 && pic < PIC_FLOOR_F0 + 8) a = 0xFA60 + (pic - PIC_FLOOR_F0) * 48, w = 2;
    else {
        a = pic == PIC_FLOOR_EDGE_LEFT ? 0x8982 : pic == PIC_FLOOR_EDGE_RIGHT ? 0x8998 : 0x89AE, w = 2;
        if (y < 4 && ((pic == PIC_FLOOR_EDGE_LEFT && x >= 8) || (pic == PIC_FLOOR_EDGE_RIGHT && x < 8)))
            return 2;
    }
    a += y * w + x / 8;
    bit = 7 - x % 8;
    m = gap ? orig_mem[a + gap] >> bit & 1 : 0;
    if (orig_mem[a] >> bit & 1)
        return 1;
    return m ? 2 : 0;
}

void blit_run(void)
{
    int w = blit.pic >= PIC_WALL_W00 ? 16 : blit.pic >= PIC_THING_P50 && blit.pic < PIC_THING_P50 + 16 ? 32 : 24;
    int x, y, sx, sy, p;
    for (y = 0; y != blit.rows; ++y)
        for (x = 0; x != w; ++x) {
            sx = blit.mirror ? w - 1 - x : x;
            sy = blit.top + y;
            if (blit.y + y < clip.y0 || blit.y + y >= clip.y1 || blit.x + x < clip.x0 || blit.x + x >= clip.x1)
                continue;
            if (sy >= blit.cut && sx < 8 && sx >= 8 - 2 * (sy - blit.cut + 1))
                continue;
            p = pixel(blit.pic, sx, sy);
            if (p != 2)
                shot[blit.y + y][blit.x + x] = p;
        }
}

int main(int c, char **v)
{
    FILE *mem = fopen(v[1], "rb"), *cases = fopen(v[2], "r");
    unsigned rm, u, vv, z, pw, seed;
    int passes, x, y;
    static const area_t whole = { 0, 256, 0, 192 };

    if (c != 3 || !mem || !cases || fread(orig_mem, 1, 65536, mem) != 65536)
        return 1;
    while (fscanf(cases, "%x %x %x %x %x %u %d", &rm, &u, &vv, &z, &pw, &seed, &passes) == 7) {
        rules_first();
        game_begin(0);
        room = rm;
        leaving = 5;
        start_u = u, start_v = vv, start_z = z;
        room_start();
        memset(shot, 0, sizeof shot);
        room_paint(&whole);
        for (y = 0; y != 192; ++y)
            for (x = 0; x != 256; x += 8) {
                int b, n = 0;
                for (b = 0; b != 8; ++b)
                    n = n << 1 | shot[y][x + b];
                putchar(n);
            }
    }
    return 0;
}
