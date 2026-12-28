/* Says which pictures make up some rooms: rooms IMAGE ROOM ... > FILE. A line
 * is "room NUMBER COLOUR" or "PICTURE x y top rows mirror cut slope". It is
 * built from the rules and the drawing of the game, for this computer.
 *
 * A wall's foot goes up to the corner, one row for two pixels, and the floor of
 * a column begins at the lowest row of that foot. The lines with slope 1 (or 2,
 * on the right wall) are the 8 rows of floor over it, under the foot. paint.c
 * draws them itself, but not when it is built with MONO, as here. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "disk/pics.h"
#include "rules/rules.h"
#include "paint/paint.h"

uint8_t orig_mem[65536];

void tune(uint8_t n) { (void)n; }
uint8_t tune_busy(void) { return 0; }
void panel_changed(uint8_t w) { (void)w; }
void craft_show(void) {}
void late_show(void) {}
uint8_t is_mover(const thing_t *t) { (void)t; return 0; }
void blit_clear(void) {}

static int column;

static void line(int y, int top, int rows, int slope)
{
    printf("%u %d %d %d %d %d %u %d\n", blit.pic, blit.x, y, top, rows, blit.mirror != 0, blit.cut, slope);
}

void blit_run(void)
{
    if (blit.pic >= PIC_FLOOR_F0 && blit.pic < PIC_FLOOR_F7 && blit.rows > 4 && blit.x != column) {
        column = blit.x;
        line(blit.y - 8, blit.top ^ 8, 8, blit.top ? 2 : 1);
    }
    line(blit.y, blit.top, blit.rows, 0);
}

int main(int c, char **v)
{
    static const area_t whole = { 0, 256, 0, 192 };
    FILE *mem = c > 2 ? fopen(v[1], "rb") : 0;
    int n;

    if (!mem || fread(orig_mem, 1, 65536, mem) != 65536)
        return 1;
    memcpy(hero_frames, orig_mem + 0x8F3C, sizeof hero_frames);
    for (n = 2; n != c; ++n) {
        rules_first();
        game_begin(0);
        room = strtol(v[n], 0, 16);
        leaving = 5;
        start_u = start_v = 0x2C;
        start_z = 0xC0;
        room_start();
        printf("room %04x %u\n", room, room_colour);
        column = -999;
        room_paint(&whole);
    }
    return 0;
}
