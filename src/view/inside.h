/* What the files of bank view share. */
#ifndef INSIDE_H
#define INSIDE_H

#include <stdint.h>
#include <arch/zxn.h>
#include "paint/paint.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/ramps.h"
#include "disk/pics.h"
#include "spooge.h"
#include "view.h"

/* --- blit.c: pictures to the hidden screen ---------------------------------*/

typedef struct {
    uint8_t page, w, h;
    const uint8_t *at;          /* at 0x0000, with the page in MMU0 */
} where_t;

extern where_t pics[PIC_COUNT];

void pics_find(void);
void screen_clear(void);     /* the hidden screen */
void screen_blank(void);     /* the visible one */
/* Copies a part of the hidden screen to what the player sees. */
void area_show(const area_t *a);
void screen_show(void);
/* A thing's picture in the hidden screen, cut at nothing, in its own colours or
 * in a ramp: what the player does not have. */
void picture_put(uint8_t code, int16_t x, uint8_t y, uint8_t ramp);
/* An address in the hidden screen, with its page in MMU1. */
uint8_t *back_at(uint8_t x, uint8_t y);

/* --- text.c -----------------------------------------------------------------*/

void colours_set(uint8_t scheme);       /* of the text */
uint8_t ink_missing(void);
void print(uint8_t code);               /* a character or a string of the original */
void print_at(uint8_t column, uint8_t row);
void print_2(uint8_t n);                /* two digits */
void print_4(uint16_t n);
extern uint8_t text_x, text_y;          /* x counts 2 pixels from 0x40 */
void panel_put(uint8_t what);           /* PANEL_* bits, in the hidden screen */

/* --- movers.c ---------------------------------------------------------------*/

void movers_start(void);
void movers_reset(void);                /* after room_start, before the painting */
void movers_pass(void);
void movers_patch(const area_t *a);     /* after movers_pass */
void movers_frame(uint8_t part);        /* 0 to PASS: how far the pass is */

/* --- colours.c --------------------------------------------------------------*/

void palette_common(void);              /* after the loading screen */
void palette_room(uint8_t colour);      /* 0 to 7, or 8 for black */

#endif
