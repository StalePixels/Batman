/* What the files of the rules share. The rules never draw. */
#ifndef RULES_H
#define RULES_H

#include "game/state.h"

/* Results of the tests for what is above or below a thing. */
#define FREE    0           /* nothing in the way */
#define NEAR    1           /* one pixel away */
#define AT      2           /* it touches */

#define NO_DIR  0xFF

/* --- things.c: lists and collisions ----------------------------------------*/

extern uint8_t list_now;
void list_clear(void);
void list_insert(thing_t *t, uint8_t list);
void list_place(thing_t *t);            /* in list 0, 3 or 4, by where it is */
void list_remove(thing_t *t);
void list_again(thing_t *t);            /* after a move */

uint8_t thing_below(thing_t *t, uint8_t floor);
uint8_t thing_above(thing_t *t);
thing_t *to_carry(thing_t *t);
/* Tries to go one step in a direction. Returns 1 when it is blocked, and
 * leaves the direction that is possible in way. */
uint8_t blocked(thing_t *t, uint8_t dir);
extern uint8_t way;
void thing_step(thing_t *t, uint8_t dir);

extern thing_t *beside;                 /* what thing_below found one pixel lower */

/* --- acts.c: what each kind of thing does ----------------------------------*/

extern uint8_t pass_bit;                /* changes from 0 to 0x80 and back */
void things_run(void);
uint8_t animate(thing_t *t);
void thing_take_away(thing_t *t);
uint8_t keys_dir(uint8_t keys);

/* --- room.c ----------------------------------------------------------------*/

void room_build(void);
void model_reset(void);
/* Puts a thing at a place of the map: 0 to 7 across, 0 to 7 up. */
void place_set(thing_t *t, uint8_t u, uint8_t v, uint8_t z, const uint8_t *from);
/* Makes the thing that items.c describes in the room that is being built. */
void item_make(uint8_t u, uint8_t v, uint8_t z, uint8_t pic, uint8_t flags, uint8_t act);
void pieces_make(void);

/* --- hero.c ----------------------------------------------------------------*/

void hero_enter(void);
void hero_reset(void);
uint8_t hero_run(void);
#define STAY        0
#define NEW_ROOM    1
#define GAME_OVER   2
void hero_dies(void);
void want_noise(uint8_t n);
extern uint8_t nudge;

/* --- items.c ---------------------------------------------------------------*/

void items_reset(void);
void items_place(uint16_t id);
void item_take(uint8_t pic);
uint8_t count_down(uint8_t n);
void game_new(void);
void game_resume(void);

/* --- chance.c --------------------------------------------------------------*/

uint8_t chance(void);

/* When the program starts. rules_first is in pass.c and calls the others. */
void rules_first(void);
void chance_first(void);
void acts_first(void);
void hero_first(void);

#endif
