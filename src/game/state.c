/* The state of the game, in main memory. */
#include "game/state.h"

thing_t things[THINGS];
thing_t *things_end;
thing_t *first[LISTS];
thing_t *last[LISTS];

bounds_t bounds[3];
uint16_t room;
uint8_t room_shape, room_colour, room_wall, room_floor;
uint8_t room_open, room_doors, room_above;
uint8_t door_z[4], door_raise;
uint8_t corner_x, corner_y;
column_t columns[32];
uint8_t visited[20];

uint8_t powers, counts[4], parts, lives_lost, items_taken;
uint8_t saves, saved[SAVES + 1][4];
uint8_t start_u, start_v, start_z;
uint8_t hero_list, leaving, dying, noise, blink;
thing_t *carried;
uint8_t key_dirs, key_carry;
uint8_t hero_frames[26];

void project(const thing_t *t, view_t *w)
{
    uint8_t x = t->u - t->v + 0x80, y = (t->z << 1) - t->v - t->u + 0x7F;
    uint8_t p = t->pic & 0x7F;

    if (p < 0x10) {
        w->x1 = x + (t->flags & F_DEADLY ? 8 : 4);
        w->x0 = w->x1 - 12;
        w->y1 = y + ((uint8_t)(t->flags - 0x10) < 0x20 ? 8 : 4);
        w->y0 = w->y1 - 56;
    } else if (p < 0x30) {
        w->x1 = x + 6;
        w->x0 = x - 6;
        w->y1 = t->kind & K_SECOND ? y : y + 4;
        w->y0 = w->y1 - 16;
    } else if (p < 0x50) {
        w->x1 = x + 6;
        w->x0 = x - 6;
        w->y1 = y + 6;
        w->y0 = w->y1 - 24;
    } else {
        w->x1 = x + 8;
        w->x0 = x - 8;
        w->y1 = y + 8;
        w->y0 = w->y1 - 28;
    }
}
