/* The room and its passes. */
#include <stdint.h>
#include <arch/zxn.h>

#include "inside.h"
#include "game/show.h"

static const area_t whole = { 0, 256, 0, 192 };

void *view_start(void)
{
    pics_find();
    movers_start();
    screen_clear();
    return 0;
}

void *room_show(void)
{
    show_none();
    movers_reset();
    room_paint(&whole);
    colours_set(room_colour);
    panel_put(PANEL_COUNTS | PANEL_POWERS | PANEL_BAG);
    panel_wants = 0;
    frame_wait();
    palette_room(room_colour);
    screen_show();
    return 0;
}

/* When the hero dies, the room changes its colours with each pass, and is
 * black when he is gone. */
static void dying_show(void)
{
    if (dying)
        palette_room(dying == 1 ? 8 : dying & 7);
}

/* What changed in the panel goes with the first picture of the pass. */
static void panel_show(void)
{
    static const area_t parts[3] = {
        { 0, 136, 168, 192 }, { 160, 256, 136, 192 }, { 0, 24, 136, 160 }
    };
    uint8_t n;

    panel_put(panel_wants);
    for (n = 0; n != 3; ++n)
        if (panel_wants >> n & 1)
            movers_patch(&parts[n]);
    panel_wants = 0;
}

void *pass_show(void)
{
    static uint8_t due;         /* on the clock: the end of the pass */
    uint8_t part, n = 0;

    movers_pass();
    if (panel_wants)
        panel_show();
    /* A pass starts when the last one ends. After a long stop it starts now. */
    due += PASS;
    if ((uint8_t)(due - clock) > PASS + WAITING * STEP)
        due = clock + PASS;
    do {
        while (queued == WAITING)
            ;
        /* The first picture of the pass shows now, and none of the last pass. */
        if (n == WAITING)
            dying_show();
        part = PASS - (uint8_t)(due - clock - (queued + 1) * frame_parts);
        if (part > PASS)
            part = PASS;
        movers_frame(part);
        ++n;
    } while (part < PASS);
    if (n <= WAITING)
        dying_show();
    return 0;
}
