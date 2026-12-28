/* The rules for main memory. Bank rules: call these with sp_far16. */
#ifndef BANK_H
#define BANK_H

void *rules_start(void);        /* once */
void *begin_new(void);
void *begin_saved(void);
void *rules_room(void);         /* room_start */
void *rules_pass(void);         /* pass_run */
void *rules_won(void);          /* game_won */

#endif
