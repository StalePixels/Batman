/* One pass of the game, and what comes between rooms. */
#include "rules.h"
#include "game/tunes.h"

void rules_first(void)
{
    chance_first();
    model_reset();
    acts_first();
    hero_first();
}

void game_begin(uint8_t again)
{
    if (again) {
        game_resume();
    } else {
        items_reset();
        game_new();
    }
}

void room_start(void)
{
    pass_bit = 0;
    hero_reset();
    room_build();
    hero_enter();
    panel_changed(PANEL_COUNTS | PANEL_POWERS | PANEL_BAG);
}

uint8_t pass_run(void)
{
    things_run();
    return hero_run();
}

/* The Batcraft is whole, and he is at the controls. */
uint8_t game_won(void)
{
    return parts == 0x7F && room == 0xE500 && hero.flags == F_DOUBLE && hero.u == 0x14 &&
           hero.v == 0x28 && hero.z == 0xB4 && hero.pic == 0x10;
}
