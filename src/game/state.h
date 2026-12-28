/* The state of the game, in main memory: the rules change it, the drawing and
 * the tests read it. docs/map.md explains each thing. */
#ifndef STATE_H
#define STATE_H

#include <stdint.h>

/* The original's memory from 0x4000 to 0x7FFF is at its own addresses while
 * the rules or the menus run. A test on another computer gives orig_mem. */
#ifdef HOST
extern uint8_t orig_mem[];
#define ORIG(a) (orig_mem + (a))
#else
#define ORIG(a) ((const uint8_t *)(a))
#endif
#define ORIG_WORD(a) (ORIG(a)[0] | (uint16_t)ORIG(a)[1] << 8)

/* --- things ----------------------------------------------------------------*/

/* flags */
#define F_WIDE      0x01    /* with F_SLAB: the long side is along v */
#define F_SLAB      0x02
#define F_CORNER    0x04    /* extents go one way from the place, and 18 high */
#define F_DOUBLE    0x08    /* two pictures high: a second thing follows */
#define F_MIRROR    0x10
#define F_DEADLY    0x20
#define F_TAKE      0x40    /* with F_DEADLY: an item. Alone: can be carried */
#define F_GHOST     0x80    /* no collisions */

/* kind */
#define K_HERO      0x01
#define K_SECOND    0x02    /* the lower thing of two */
#define K_SOFT      0x04    /* harmless from the side */

typedef struct thing {
    struct thing *next;     /* drawn after this one */
    struct thing *prev;
    uint8_t flags;
    uint8_t u, v, z;        /* z grows downwards, 0xC0 is the floor */
    uint8_t pic;            /* bit 7: mirrored */
    uint8_t kind;
    uint8_t act;            /* number of its routine; bit 7 is the pass */
    uint8_t moved;          /* a clear bit: it went that way in its last pass */
    uint8_t pushed;         /* a clear bit: something pushes it that way */
    struct thing *on;       /* what it stands on */
    uint8_t anim;           /* animation in bits 7 to 3, frame in 2 to 0 */
    uint8_t dir;
    uint8_t param;
    uint8_t id;             /* its place in things[] */
} thing_t;

#define THINGS      72
#define hero        (things[0])
#define hero2       (things[1])     /* the second picture when the hero dies */

/* Lists in the order of drawing. 0 the room, 1 and 2 the rooms that show
 * through its open sides, 3 in front of the doors, 4 behind the walls. */
#define LISTS       5

extern thing_t things[THINGS];
extern thing_t *things_end;         /* the first free thing */
extern thing_t *first[LISTS];
extern thing_t *last[LISTS];

/* Where the picture of a thing is. x counts 2 pixels and starts at 0x40, y one
 * pixel and starts at 0x48. x1 and y1 are the first ones after it. */
typedef struct {
    uint8_t x0, x1, y0, y1;
} view_t;

void project(const thing_t *t, view_t *w);

/* --- the room ---------------------------------------------------------------*/

typedef struct {
    uint8_t min_u, min_v, max_u, max_v;
} bounds_t;

typedef struct {
    uint8_t y;              /* of the bottom of the wall, 0 for none */
    uint8_t panel;          /* number in the wall style, bit 2 the other side, bit 7 mirrored */
} column_t;

extern uint16_t room;               /* number of the room */
extern bounds_t bounds[3];          /* the room, then the two seen behind */
extern uint8_t room_shape;          /* of the room itself */
extern uint8_t room_colour, room_wall, room_floor;
extern uint8_t room_open;           /* bit 0 to 3: that side is open */
extern uint8_t room_doors;          /* bit 0 to 3: that side has a door */
extern uint8_t room_above;          /* there is a room above that has a floor */
extern uint8_t door_z[4];
extern uint8_t door_raise;          /* how far the doors are above the floor */
extern column_t columns[32];
extern uint8_t corner_x, corner_y;

/* --- the player -------------------------------------------------------------*/

extern uint8_t powers;              /* bit 0 steer in the air, 1 fall slowly, 2 jump, 3 carry */
extern uint8_t counts[4];           /* COUNT_*, two decimal digits */
#define COUNT_SPEED     0
#define COUNT_LIVES     1
#define COUNT_JUMPS     2
#define COUNT_SHIELD    3
extern uint8_t lives_lost, items_taken;     /* decimal */
extern uint8_t visited[20];         /* a bit for each room, in the order of the file */
extern uint8_t blink;               /* the hero's eyes are shut */
extern uint8_t hero_frames[26];     /* 0x8F3C to 0x8F55 of the original */
extern uint8_t start_u, start_v, start_z;   /* where a saved game goes on */
#define SAVES   5
extern uint8_t saves;               /* saved games, and what each has */
extern uint8_t saved[SAVES + 1][4];
extern uint8_t parts;               /* of the Batcraft, a bit for each of 7 */
extern uint8_t hero_list;           /* the list that the hero is in */
extern uint8_t leaving;             /* 1 to 4 a side, 5 start, 6 down, 7 up */
extern uint8_t dying;
extern uint8_t noise;               /* the sound that the hero wants */
extern thing_t *carried;

/* What the keys say. */
extern uint8_t key_dirs;           /* a clear bit is a key: 0 jump, 1 to 4 the ways */
extern uint8_t key_carry;

/* --- what the rules ask for ------------------------------------------------*/

void tune(uint8_t n);               /* starts a sound, by its number in tunes.h */
uint8_t tune_busy(void);            /* the effect channel has a sound */
void panel_changed(uint8_t what);   /* PANEL_* bits */
void craft_show(void);              /* the page with the parts of the Batcraft */
void late_show(void);                /* the page of the one more chance */

/* --- rules/pass.c ----------------------------------------------------------*/

void room_start(void);              /* builds `room` and puts the hero in it */
uint8_t pass_run(void);             /* one pass: 1 for a new room, 2 for the end */
uint8_t game_won(void);
void game_begin(uint8_t again);     /* a new game, or the saved one */

#define PANEL_COUNTS    1
#define PANEL_POWERS    2
#define PANEL_BAG       4

#endif
