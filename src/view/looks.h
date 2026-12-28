/* The table of movers.c, in main memory because the bank has no room for it. */
#ifndef LOOKS_H
#define LOOKS_H

#include <stdint.h>
#include "game/state.h"

#define COVERS      10          /* painted things in front of one mover */

typedef struct {
    int16_t x, y;               /* where it is after the pass */
    int16_t from_x, from_y;     /* where it was before it */
    int16_t cut_x, cut_y;       /* where its own patterns fit */
    uint8_t pic, top, rows, mirror;
    uint8_t alive, seen, mover, rest;
    uint8_t w;
    uint8_t own;                /* its patterns are cut for it */
    uint8_t own_pic, own_top, own_mirror;
    uint8_t slot[4];
    uint8_t u, v, z, code, flags;   /* the thing as it was seen last */
    uint8_t left, right, up, down;  /* all places of the pass, in units of 2 pixels and of 1 */
    uint8_t covers;
    uint8_t cover[COVERS];
} look_t;

extern look_t looks[THINGS];

#endif
