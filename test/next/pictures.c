/* Draws rooms on this computer in the game's colours, everything painted:
 * pictures IMAGE PICTURES CASES > FILE. After the last pass of each case it
 * writes the colour of the room, 1 when the hero dies, comes or leaves, and 256 x 192 indexes. PICTURES has all
 * pictures of gfx/pictures.json, one after the other. */
#include <stdio.h>
#include <string.h>
#include "rules/rules.h"
#include "paint/paint.h"
#include "disk/pics.h"

uint8_t orig_mem[65536];
static uint8_t shot[192][256], pixels[400000];
static struct { int at, w, h; } pics[PIC_COUNT];

void tune(uint8_t n) { (void)n; }
uint8_t tune_busy(void) { return 0; }
void panel_changed(uint8_t w) { (void)w; }
void craft_show(void) {}
void late_show(void) {}
uint8_t is_mover(const thing_t *t) { (void)t; return 0; }

void blit_clear(void)
{
    int y;
    for (y = clip.y0; y < clip.y1; ++y)
        memset(shot[y] + clip.x0, 0, clip.x1 - clip.x0);
}

void blit_run(void)
{
    int w = pics[blit.pic].w, x, y, sx, sy, p;
    for (y = 0; y != blit.rows; ++y)
        for (x = 0; x != w; ++x) {
            sx = blit.mirror ? w - 1 - x : x;
            sy = blit.top + y;
            if (blit.y + y < clip.y0 || blit.y + y >= clip.y1 || blit.x + x < clip.x0 || blit.x + x >= clip.x1)
                continue;
            if (sy >= blit.cut && sx < 8 && sx >= 8 - 2 * (sy - blit.cut + 1))
                continue;
            p = pixels[pics[blit.pic].at + sy * w + sx];
            if (p != 227)
                shot[blit.y + y][blit.x + x] = p;
        }
}

int main(int c, char **v)
{
    FILE *mem = fopen(v[1], "rb"), *art = fopen(v[2], "rb"), *cases = fopen(v[3], "r");
    unsigned rm, u, vv, z, pw, seed, k = 0;
    int n, passes, at = 0, fresh = 1, skip = 0, colour = 0;
    static const area_t whole = { 0, 256, 0, 192 };

    if (c != 4 || !mem || !art || !cases || fread(orig_mem, 1, 65536, mem) != 65536)
        return 1;
    for (n = 0; n != PIC_LOADING_SCREEN; ++n) {
        int w = fgetc(art), h = fgetc(art) | fgetc(art) << 8;
        pics[n].at = at, pics[n].w = w, pics[n].h = h;
        if (fread(pixels + at, 1, w * h, art) != (size_t)(w * h))
            return 1;
        at += w * h;
    }
    memcpy(hero_frames, orig_mem + 0x8F3C, 26);
    rules_first();
    game_begin(0);
    room_start();
    while (fscanf(cases, "%x %x %x %x %x %u %d", &rm, &u, &vv, &z, &pw, &seed, &passes) == 7) {
        dying = 1;
        pass_run();
        room = rm;
        leaving = 5;
        start_u = u, start_v = vv, start_z = z;
        powers = pw;
        counts[COUNT_LIVES] = 0x99;
        room_start();
        for (n = 1; n <= passes + 1; ++n) {
            if (n == passes + 1) {
                room_paint(&whole);
                skip = dying || fresh;
                colour = room_colour;
            }
            if (n % 8 == 1)
                seed = seed * 1103515245u + 12345u;
            k = seed >> 16;
            key_dirs = 0xE0 | (k & 0x1F);
            key_carry = (k >> 8 & 7) == 0 ? 0xFF : 0;
            fresh = pass_run() == NEW_ROOM;
            if (n == passes + 1) {
                putchar(colour);
                putchar(skip || fresh);
                fwrite(shot, 1, sizeof shot, stdout);
            }
            if (fresh)
                room_start();
        }
    }
    return 0;
}
