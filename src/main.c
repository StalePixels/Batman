/* The start-up, then the game. */
#include <stdint.h>
#include <arch/zxn.h>
#include <intrinsic.h>

#include "mem/mem.h"
#include "irq/irq.h"
#include "spooge.h"
#include "game/state.h"
#include "game/machine.h"
#include "game/pages.h"
#include "game/show.h"
#include "game/tunes.h"
#include "view/view.h"
#include "rules/bank.h"

uint8_t panel_wants, craft_wants, late_wants, end_won;
uint16_t chance_calls;

/* Room for the table of 32 bytes, which starts at a multiple of 32. */
static uint8_t vectors[63];

#define RULES(f)    ((uint8_t)(uint16_t)sp_far16(f, SP_BANK16(BANK_RULES)))
#define VIEW(f)     ((uint8_t)(uint16_t)sp_far16(f, SP_BANK16(BANK_VIEW)))

void panel_changed(uint8_t what)
{
    panel_wants |= what;
}

void craft_show(void)
{
    craft_wants = 1;
}

void late_show(void)
{
    late_wants = 1;
}

/* Copies bytes of the original from above 0x8000, as the loader leaves them. */
static void orig_get(uint8_t *to, uint16_t from, uint16_t n)
{
    uint16_t at = from - 0x4000;

    for (; n; --n, ++at)
        *to++ = sp_peek(at & 0x1FFF, PAGE_ORIG + (uint8_t)(at >> 13));
}

static void game_run(void)
{
    uint8_t r;

    for (;;) {
        RULES(rules_room);
        VIEW(room_show);
        do {
            keys_read();
            if (pause_key && VIEW(page_pause))
                return;
            r = RULES(rules_pass);
            if (craft_wants) {
                craft_wants = 0;
                VIEW(page_craft);
                VIEW(room_show);
            }
            if (late_wants) {
                late_wants = 0;
                VIEW(page_late);
            }
            if (r == 2)
                return;
            if (r)
                break;
            VIEW(pass_show);
        } while (!RULES(rules_won));
        if (!r) {
            VIEW(page_won);
            end_won = 1;
            return;
        }
    }
}

int main(void)
{
    intrinsic_di();
    ZXN_NEXTREG(REG_TURBO_MODE, 0x03);      /* 28 MHz */
    sp_far8(boot_run, SPO_PAGE_BOOT);
    load_group(GROUP_ALL);
    VIEW(colours_start);

    /* No more from the card: the low half of the memory is the game's. */
    orig_get(tune_bytes, 0x9FF0, sizeof(tune_bytes));
    orig_get(tune_tables, 0x9FF0 + 0x1CA, sizeof(tune_tables));
    orig_get(hero_frames, 0x8F3C, sizeof(hero_frames));
    ZXN_WRITE_MMU2(PAGE_ORIG);
    ZXN_WRITE_MMU3(PAGE_ORIG + 1);
    keys_start();
    sound_start();
    RULES(rules_start);
    VIEW(view_start);
    frame_parts = sp_video_is_60hz() ? 5 : 6;
    sp_irq_im2_on((void *)(((uint16_t)vectors + 31) & 0xFFE0), sp_video_is_60hz() ? frame_60 : frame_50);

    VIEW(menu_first);
    for (;;) {
        end_won = 0;
        if (VIEW(menu_run))
            RULES(begin_saved);
        else
            RULES(begin_new);
        game_run();
        tune(TUNE_OFF);
        VIEW(page_over);
    }
}
