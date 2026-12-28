#include "rules.h"
#include "bank.h"
#include "view/view.h"

void *rules_start(void)
{
    rules_first();
    return 0;
}

void *begin_new(void)
{
    for (; chance_calls; --chance_calls)
        chance();
    game_begin(0);
    return 0;
}

void *begin_saved(void)
{
    game_begin(1);
    return 0;
}

void *rules_room(void)
{
    room_start();
    return 0;
}

void *rules_pass(void)
{
    return (void *)(uint16_t)pass_run();
}

void *rules_won(void)
{
    return (void *)(uint16_t)game_won();
}
