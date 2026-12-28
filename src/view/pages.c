/* The menus, and the pages between games. */
#include <stdint.h>
#include <string.h>

#include "inside.h"
#include "game/tunes.h"
#include "game/show.h"
#include "sprite/sprite.h"


#define PAGE_COLOURS    10
#define END_COLOURS     9

/* --- keys ------------------------------------------------------------------*/

static void no_key(void)
{
    while (key_down() != KEY_NONE)
        ;
    frame_wait();
}

/* Shows the hidden screen. The beam must not be in the middle of it. */
static void show(void)
{
    frame_wait();
    screen_show();
}

static void rows_show(uint8_t y0, uint8_t y1)
{
    area_t a;

    a.x0 = 0;
    a.x1 = 256;
    a.y0 = y0;
    a.y1 = y1;
    area_show(&a);
}

/* --- the hero beside the text ----------------------------------------------*/

#define HERO_FRAMES     8

static uint8_t hero_count, hero_shut, hero_frame;

static void hero_put(uint8_t pic, uint8_t x, uint8_t y)
{
    area_t a;

    a.x0 = x;
    a.x1 = x + 24;
    a.y0 = y;
    a.y1 = y + 32;
    clip = a;
    blit_clear();
    picture_put(pic, x, y, 0);
    area_show(&a);
}

/* One frame of a page. He blinks in the menu and walks on the other pages. */
static void page_frame(uint8_t walks)
{
    frame_wait();
    chance_calls += 7;
    if (hero_count && --hero_count)
        return;
    hero_count = HERO_FRAMES;
    if (walks) {
        hero_put(hero_frames[1 + (hero_frame & 3)], 112, 136);      /* as he walks in the rooms */
        ++hero_frame;
    } else {
        blink = hero_shut;
        hero_put(0x17, 118, 24);
        blink = 0;
        hero_shut ^= 1;
    }
}

/* --- a list to choose from -------------------------------------------------*/

typedef struct {
    uint8_t now, count, x, y, first;    /* y: bit 7 when the chosen line is not tall */
} list_t;

static void list_set(list_t *l, uint8_t now, uint8_t count, uint8_t x, uint8_t y, uint8_t first)
{
    l->now = now;
    l->count = count;
    l->x = x;
    l->y = y;
    l->first = first;
}

static void list_put(const list_t *l)
{
    uint8_t n, y = l->y & 0x7F, tall = !(l->y & 0x80);

    for (n = 0; n != l->count; ++n) {
        print_at(l->x, y);
        print(n == l->now && tall ? 4 : 3);
        print(n == l->now ? 0x9E : 0x9F);
        print(l->first + n);
        ++y;
        if (n == l->now && tall)
            ++y;
        print_at(l->x, y++);
        print(3);
        if (tall)
            print(2);
    }
}

/* ENTER takes the line, and any other key goes to the next one. Returns 0 when
 * SHIFT ended it and `leaves` is set. */
static uint8_t list_run(list_t *l, uint8_t leaves, uint8_t hero_there)
{
    uint8_t k, held;

    for (;;) {
        list_put(l);
        show();
        held = 12;
        do {
            if (hero_there)
                page_frame(0);
            else
                frame_wait();
            k = key_down();
            if (held)
                --held;
        } while (k == KEY_NONE);
        if (k == KEY_ENTER) {
            no_key();
            return 1;
        }
        if (leaves && k == KEY_SHIFT) {
            no_key();
            return 0;
        }
        tune(TUNE_CURSOR);
        if (++l->now == l->count)
            l->now = 0;
        list_put(l);
        show();
        /* A key that stays down goes on after a while. */
        while (key_down() == k && held--)
            frame_wait();
    }
}

/* --- the controls ----------------------------------------------------------*/

#define CONTROLS_Y  6

static void control_line(uint8_t n)
{
    print_at(11, CONTROLS_Y + n + n);
    print(2);
    print_at(11, CONTROLS_Y + n + n);
}

static void key_print(uint8_t key)
{
    print(0x82);
    print(ORIG(0x67ED)[key]);
}

static void control_print(uint8_t n)
{
    uint8_t row, bit;

    for (row = 0; row != 9; ++row)
        for (bit = 0; bit != 5; ++bit)
            if (!(keymap[row][n] >> bit & 1))
                key_print(row * 5 + bit);
}

static void control_ask(uint8_t n)
{
    uint8_t rows[9], k, row, any = 0;

    memset(rows, 0xFF, sizeof(rows));
    do {
        show();
        do
            k = key_down();
        while (k == KEY_NONE);
        if (k == KEY_ENTER && any)
            break;
        any = 1;
        row = k / 5;
        if (rows[row] >> (k - row * 5) & 1) {
            rows[row] &= ~(1 << (k - row * 5));
            key_print(k);
            show();
        }
        no_key();
    } while (k != KEY_ENTER && text_x <= 0xC0 - 0x14);
    for (row = 0; row != 9; ++row)
        keymap[row][n] = rows[row];
    no_key();
}

static void controls_page(void)
{
    list_t l;
    uint8_t n;

    list_set(&l, 0, 7, 0, 0x80 | CONTROLS_Y, 0x97);
    print(0x94);
    list_put(&l);
    for (n = 0; n != CONTROLS; ++n) {
        control_line(n);
        control_print(n);
    }
    while (list_run(&l, 1, 0)) {
        print(0x96);
        print(l.first + l.now);
        print(2);
        control_line(l.now);
        control_ask(l.now);
        print(0x95);
    }
}

/* --- the pages before a game -----------------------------------------------*/

#define LOADING_FRAMES  200

void *menu_first(void)
{
    list_t l;
    uint8_t n;

    /* The page is ready behind the loading screen, which a tape shows for
     * minutes. */
    list_set(&l, 1, 3, 4, 10, 0xB4);
    colours_set(PAGE_COLOURS);
    print(0xB2);
    list_put(&l);
    for (n = LOADING_FRAMES; n && key_down() == KEY_NONE; --n)
        frame_wait();
    frame_wait();
    screen_blank();
    palette_common();
    show();
    no_key();
    list_run(&l, 0, 0);
    /* The Next has one kind of joystick port. */
    joystick = l.now;
    return 0;
}

void *menu_run(void)
{
    list_t menu;
    list_t sound;
    list_t steadiness;
    list_t again;

    list_set(&menu, 0, 4, 5, 0x89, 0x8C);
    list_set(&sound, 2 - sound_level, 3, 7, 8, 0x91);
    list_set(&steadiness, steady, 2, 5, 9, 0xC5);
    list_set(&again, 0, 2, 9, 9, 0xCC);
    colours_set(PAGE_COLOURS);
    for (;;) {
        print(0xCE);
        menu.now = 0;
        hero_count = 0;
        list_run(&menu, 0, 1);
        if (!menu.now)
            break;
        if (menu.now == 1) {
            controls_page();
        } else if (menu.now == 2) {
            print(0xC2);
            list_run(&sound, 0, 0);
            sound_level = 2 - sound.now;
        } else {
            print(0xC4);
            list_run(&steadiness, 0, 0);
            steady = steadiness.now;
        }
    }
    if (!saves)
        return 0;
    print(0xCB);
    again.now = 0;
    list_run(&again, 0, 0);
    return (void *)(uint16_t)!again.now;
}

/* --- the pages after a game ------------------------------------------------*/

static uint16_t dec_add(uint16_t a, uint16_t b)
{
    uint16_t r = 0;
    uint8_t n, d, over = 0;

    for (n = 0; n != 16; n += 4) {
        d = (a >> n & 15) + (b >> n & 15) + over;
        over = d > 9;
        if (over)
            d -= 10;
        r |= (uint16_t)d << n;
    }
    return r;
}

static uint16_t bits_count(const uint8_t *p, uint8_t n)
{
    uint16_t sum = 0;
    uint8_t v;

    for (; n; --n)
        for (v = *p++; v; v >>= 1)
            if (v & 1)
                sum = dec_add(sum, 1);
    return sum;
}

static uint16_t score(void)
{
    uint16_t sum = end_won ? 0x0900 : 0, rooms = bits_count(visited, sizeof(visited)), n, things;

    for (n = 16; n; --n)
        sum = dec_add(sum, rooms);
    things = dec_add(bits_count(&powers, 1), bits_count(&parts, 1));
    for (n = 100; n; --n) {
        sum = dec_add(sum, things);
        sum = dec_add(sum, things);
        sum = dec_add(sum, things);
        sum = dec_add(sum, things);
        sum = dec_add(sum, items_taken);
    }
    return sum;
}

/* At least so many frames, and until the tune ends. */
static void page_hold(uint16_t n)
{
    hero_count = 0;
    while (n || tune_busy()) {
        page_frame(1);
        if (n)
            --n;
    }
}

#define HOLD_FRAMES     210

void *page_over(void)
{
    show_none();
    screen_clear();
    tune(TUNE_THEME);
    colours_set(PAGE_COLOURS);
    print(0xCF);
    print_2(bits_count(&parts, 1));
    print(0xD0);
    print_4(bits_count(visited, sizeof(visited)));
    print(0xD9);
    print_2(lives_lost);
    print(0xDA);
    print_4(score());
    show();
    page_hold(HOLD_FRAMES);
    while (key_down() != KEY_ENTER)
        page_frame(1);
    no_key();
    return 0;
}

static void piece_put(uint8_t pic, uint8_t x, uint8_t y)
{
    picture_put(pic, (int16_t)(x - 0x40) * 2, y - 0x48, 0);
}

void *page_won(void)
{
    show_none();
    colours_set(END_COLOURS);
    print(0xDC);
    piece_put(0x1F, 0x9C, 0xE8);
    piece_put(0x2B, 0x54, 0xB8);
    piece_put(0x9A, 0x9C, 0xB8);
    piece_put(0xAA, 0x54, 0xE8);
    show();
    tune(TUNE_THEME);
    page_hold(HOLD_FRAMES);
    return 0;
}

void *page_late(void)
{
    show_none();
    tune(TUNE_THEME);
    colours_set(PAGE_COLOURS);
    print(0xD8);
    piece_put(0x24, 0x78, 0x88);
    show();
    page_hold(HOLD_FRAMES);
    return 0;
}

#define CRAFT_FRAMES    240

/* The parts of the Batcraft, those that are missing in one colour. */
void *page_craft(void)
{
    const uint8_t *p = ORIG(0x7E63);
    uint8_t n;

    show_none();
    screen_clear();
    colours_set(END_COLOURS);
    tune(TUNE_THEME);
    for (n = 0; n != 7; ++n, p += 3)
        picture_put(p[0], (int16_t)(p[1] - 0x40) * 2, p[2] - 0x48, parts >> n & 1 ? 0 : ink_missing());
    show();
    for (n = CRAFT_FRAMES; n || tune_busy(); ) {
        frame_wait();
        if (n)
            --n;
    }
    return 0;
}

#define PAUSE_ROWS  64

void *page_pause(void)
{
    static const area_t whole = { 0, 256, 0, 192 };
    uint8_t k;

    show_all();
    tune(TUNE_OFF);
    no_key();
    print(0xBE);
    sp_spr_clip_set(0, 255, PAUSE_ROWS, 191);       /* the text is over the hero */
    rows_show(0, PAUSE_ROWS);
    do
        k = key_down();
    while (k == KEY_NONE);
    no_key();
    sp_spr_clip_set(0, 255, 0, 191);
    if (k == KEY_SHIFT)
        return (void *)1;
    room_paint(&whole);
    panel_put(PANEL_COUNTS | PANEL_POWERS | PANEL_BAG);
    show();
    return 0;
}
