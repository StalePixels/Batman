/* Runs the rules on this computer: keys from a file, the state to stdout. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rules/rules.h"
#include "game/tunes.h"
uint8_t room_there(uint16_t id);
uint8_t orig_mem[65536];
void tune(uint8_t n) { (void)n; }
uint8_t tune_busy(void) { return 0; }
void panel_changed(uint8_t w) { (void)w; }
void craft_show(void) {}
void late_show(void) {}
static int id(thing_t *t) { return t ? (int)(t - things) : 0; }
static void dump(int pass)
{
    int l; thing_t *t;
    printf("%d %04x %02x%02x%02x%02x %02x%02x%02x%02x %d", pass, room, powers, parts, leaving, dying,
           counts[0], counts[1], counts[2], counts[3], hero_list);
    for (l = 0; l != 5; ++l) {
        printf(" /");
        for (t = first[l]; t; t = t->next) {
            printf(" %d:%02x%02x%02x%02x%02x%02x%02x", id(t), t->flags, t->u, t->v, t->z, t->pic, t->kind, t->act);
            if (!(t->kind & K_SECOND))
                printf("%02x%02x%02x%02x%02x", t->moved, t->pushed, t->anim, t->dir, t->param);
        }
    }
    printf("\n");
}
/* host IMAGE CASES [chain]: with chain, the program does not start again
 * between the cases, as in test/next/. A case is a line "room u v z powers seed passes", all but
 * the last two in hexadecimal. The first line of its output is "case N". */
int main(int c, char **v)
{
    FILE *mem = fopen(v[1], "rb"), *cases = fopen(v[2], "r");
    unsigned rm, u, vv, z, pw, seed, k = 0xFF;
    int n, passes, number = 0;
    uint8_t r;

    if (c < 3 || !mem || !cases || fread(orig_mem, 1, 65536, mem) != 65536)
        return 1;
    memcpy(hero_frames, orig_mem + 0x8F3C, 26);
    while (fscanf(cases, "%x %x %x %x %x %u %d", &rm, &u, &vv, &z, &pw, &seed, &passes) == 7) {
        printf("case %d\n", number++);
        if (c == 3 || number == 1) {
            rules_first();
            game_begin(0);
            if (c != 3)
                room_start();
        }
        if (c != 3) {
            dying = 1;
            pass_run();
        }
        room = rm;
        leaving = 5;
        start_u = u, start_v = vv, start_z = z;
        powers = pw;
        counts[COUNT_LIVES] = 0x99;
        room_start();
        dump(0);
        for (n = 1; n <= passes; ++n) {
            if (n % 8 == 1)
                seed = seed * 1103515245u + 12345u;
            k = seed >> 16;
            key_dirs = 0xE0 | (k & 0x1F);
            key_carry = (k >> 8 & 7) == 0 ? 0xFF : 0;
            r = pass_run();
            if (r == GAME_OVER)
                break;
            if (r == NEW_ROOM) {
                if (!room_there(room)) {
                    printf("no room\n");    /* the case started him below a floor */
                    break;
                }
                room_start();
            }
            dump(n);
        }
    }
    return 0;
}
