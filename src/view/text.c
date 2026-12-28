/* Text, from the strings and with the letters of the original.
 *
 * 0x7187 has the strings. In them, 0x20 and more is a letter, 0x80 and more
 * another string, and less than 0x20 a command. */
#include <stdint.h>

#include "inside.h"

uint8_t text_x, text_y;

static uint8_t tall;
static uint8_t colour;          /* 0 to 3 */
static uint8_t inks[4];         /* the first index of a ramp for each */
static uint8_t want;            /* what the next code is, 0 for nothing */

#define WANT_COLOUR     1
#define WANT_X          2
#define WANT_Y          3

static uint8_t ramp_of(uint8_t attr)
{
    static const uint8_t ramps[8] = {
        RAMP_WHITE, RAMP_BLUE, RAMP_RED, RAMP_MAGENTA, RAMP_GREEN, RAMP_CYAN, RAMP_YELLOW, RAMP_WHITE
    };

    return ramps[attr & 7];
}

/* The original has 11 rows of colours: 8 for the rooms and 3 for pages. */
void colours_set(uint8_t scheme)
{
    const uint8_t *p = ORIG(0x6738) + scheme * 6;
    uint8_t n;

    inks[0] = ramp_of(p[0]);
    for (n = 1; n != 4; ++n)
        inks[n] = ramp_of(p[2 + n]);
}

/* The colour of what the player does not have. */
uint8_t ink_missing(void)
{
    return inks[1];
}

void print_at(uint8_t column, uint8_t row)
{
    text_x = (column << 2) + 0x40;
    text_y = row << 3;
}

static void letter(uint8_t code)
{
    uint8_t n = code - 0x20, row, col, v, w, ink = inks[colour], x = (text_x - 0x40) << 1, y = text_y;
    const uint8_t *s;
    uint8_t *to;

    if (n >= 8)
        n -= 7;
    if (n >= 19 - 7 && code >= 0x20 + 26)
        n -= 7;
    ZXN_WRITE_MMU0(pics[PIC_FONT_CHARS].page);
    s = pics[PIC_FONT_CHARS].at + ((uint16_t)n << 6);
    for (row = 0; row != 8; ++row) {
        v = ink + row;
        for (w = tall ? 2 : 1; w; --w) {
            to = back_at(x, y++);
            for (col = 0; col != 8; ++col)
                to[col] = s[col] != 227 ? v : 0;
        }
        s += 8;
    }
    text_x += 4;
}

static void string(uint8_t n)
{
    const uint8_t *s = ORIG(0x7188);

    for (; n; --n)
        while (*s++ != 0xFF)
            ;
    while (*s != 0xFF)
        print(*s++);
}

void print(uint8_t code)
{
    switch (want) {
    case WANT_COLOUR:
        colour = code & 3;
        want = 0;
        return;
    case WANT_X:
        text_x = (code << 2) + 0x40;
        want = WANT_Y;
        return;
    case WANT_Y:
        text_y = code << 3;
        want = 0;
        return;
    }
    if (code & 0x80) {
        string(code & 0x7F);
        return;
    }
    if (code >= 0x20) {
        letter(code);
        return;
    }
    switch (code) {
    case 0:
        screen_clear();
        break;
    case 1:
        text_y += tall ? 16 : 8;
        text_x = 0x40;
        break;
    case 2:
        while (text_x < 0xC0)
            letter(' ');
        break;
    case 3:
        tall = 0;
        break;
    case 4:
        tall = 1;
        break;
    case 5:
        want = WANT_COLOUR;
        break;
    default:
        want = WANT_X;
        break;
    }
}

/* Two digits, with a space for a 0 at the left. */
void print_2(uint8_t n)
{
    print(n >> 4 ? '0' + (n >> 4) : ' ');
    print('0' + (n & 15));
}

void print_4(uint16_t n)
{
    print_2(n >> 8);
    print('0' + ((uint8_t)n >> 4));
    print('0' + ((uint8_t)n & 15));
}

/* --- the panel -------------------------------------------------------------*/

#define X_OF(x)     ((int16_t)((x) - 0x40) * 2)
#define Y_OF(y)     ((uint8_t)((y) - 0x48))
#define BAG_Y       136

void panel_put(uint8_t what)
{
    static const area_t bag_area = { 0, 24, BAG_Y, BAG_Y + 24 };
    const uint8_t *p;
    uint8_t n;

    if (what & PANEL_COUNTS)
        for (n = 0; n != 4; ++n) {
            print(0xC7 + n);
            print_2(counts[n]);
        }
    if (what & PANEL_POWERS)
        for (n = 0, p = ORIG(0x7EA5); n != 4; ++n, p += 3) {
            clip.x0 = X_OF(p[1]);
            clip.x1 = clip.x0 + 24;
            clip.y0 = Y_OF(p[2]);
            clip.y1 = clip.y0 + 24;
            blit_clear();
            picture_put(p[0], X_OF(p[1]), Y_OF(p[2]), powers >> n & 1 ? 0 : inks[1]);
        }
    if (what & PANEL_BAG) {
        clip = bag_area;
        blit_clear();
        if (carried)
            picture_put(carried->pic & 0x7F, 0, BAG_Y, 0);
    }
}
