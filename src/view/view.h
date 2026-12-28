/* What the player sees. Bank view: call these with sp_far16. */
#ifndef VIEW_H
#define VIEW_H

#include <stdint.h>
#include "game/state.h"

/* Once, after the pictures are loaded: first the colours, from the card. */
void *colours_start(void);
void *view_start(void);

/* The pages before a game: the controller, the menu, an old game or a new one.
 * Returns 1 for the old game. */
void *menu_first(void);
void *menu_run(void);

/* The whole room, after room_start. */
void *room_show(void);

/* After a pass: what moved, and then its pictures until the next pass is due. */
void *pass_show(void);

/* Pages. page_over returns after a key. */
void *page_over(void);
void *page_won(void);
void *page_late(void);
void *page_craft(void);

/* The game waits. Returns 1 when the player ends it. */
void *page_pause(void);

/* PANEL_* bits that changed since the last pass. */
extern uint8_t panel_wants;
extern uint8_t craft_wants, late_wants;
/* The menus take random numbers while they wait, so each game is another one:
 * how many the rules must take before a game. */
extern uint16_t chance_calls;
extern uint8_t end_won;         /* the last game was completed */

#endif
