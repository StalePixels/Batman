/* Drawing a room: the walls, the floor, and the things that stand still. */
#ifndef PAINT_H
#define PAINT_H

#include "game/state.h"

/* A part of the play area in pixels. x1 and y1 are the first ones after it. */
typedef struct {
    int16_t x0, x1;
    uint8_t y0, y1;
} area_t;

/* Draws the background and all things that are not movers, in one area. */
void room_paint(const area_t *a);

/* --- what the machine gives -------------------------------------------------*/

extern area_t clip;

/* A picture, cut at clip. top and rows: the part of it. shift: rows from cut
 * on lose pixels at the left half of the picture, as doors do. */
typedef struct {
    uint16_t pic;
    int16_t x, y;
    uint8_t top, rows;
    uint8_t mirror;
    uint8_t cut;            /* 0xFF for none */
} blit_t;

extern blit_t blit;

void blit_run(void);
void blit_clear(void);      /* clip in colour 0 */

/* Is this thing a hardware sprite? */
uint8_t is_mover(const thing_t *t);

/* Fills blit for a thing. */
void blit_thing(const thing_t *t);

#endif
